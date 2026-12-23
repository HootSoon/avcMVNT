#include "types/types.hh"
#include "communication/tests/microControllerCom.h"
#include "utility/controller/controller.hh"
#include "utility/cameras/cameras.hh"
#include "objectDetection/OnnxAI.hh"
#include "utility/lidar/lidar.hh"
#include "encoded/driveOdometry.hh"
#include "localization/particleFilter.hh"
#include "slam/slamManager.hh"

#include <algorithm>
#include <vector>
#include <chrono>     // Encoder timing and sensor timeouts
#include <string>     // Buffer serial data and convert motor commands to text
#include <sstream>    // Validate a complete encoder line
#include <poll.h>     // Detect a disconnected joystick without reading its events
#include <iostream>   // std::cout and std::cerr for debug messages
#include <unistd.h>   // usleep for the delay between motor commands
#include <thread>     // std::thread keeps driving independent of camera FPS
#include <atomic>     // Share running and objects between the two loops
#include <csignal>    // Stop on Ctrl+C
#include <exception>  // Handle camera and serial errors
#include <cstdlib>    // std::abs for the joystick deadband

/*
12/23/2026 - HR

This tests the lidar with the encoders, AI detection, Localization , and slam all simultaniously.
There is alot going on so its mainyl a test of if everything is capable of working together and outputting values.
Accuracy is to be tested on other tests.

*/

// Test manual driving, LiDAR mapping and AI detection together.

controller controller("/dev/input/js0");
microcontroller stm32("/dev/ttyACM0", 115200);
cv_Webcam cam(0);
lidar ld("/dev/ttyACM1");

driveOdometry driveOdom;
VoxelGrid map(100, 100, 50, 0.1);
particleFilter pf(100, 0, 0, 0);
slamManager slam(&pf, &driveOdom, &map, &ld);

OnnxAI ai("../../objectDetection/openCV/models/yolov26n.onnx",
          "../../objectDetection/openCV/models/names.txt");

std::atomic<bool> running(true);
std::atomic<int> objects(0);


int motorSpeed(int stick){
    int maxSpeed = 100;
    if(std::abs(stick) < 3000) return 0;
    return stick * maxSpeed / 32767;
}


// Probe the LiDAR directly before SLAM takes over the serial reader.
// The SDK can block during a serial timeout, so this is a soft time limit.
bool checkLidar(){
    std::cout << "[LiDAR] Opening /dev/ttyACM1 before SLAM starts" << std::endl;

    if(!ld.initalize()){
        std::cerr << "[LiDAR] Initialization failed" << std::endl;
        return false;
    }

    std::vector<LiDARPoint> scan;
    double stamp = 0.0;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(4);

    std::cout << "[LiDAR] Port open. Checking for a point cloud..." << std::endl;

    while(running && std::chrono::steady_clock::now() < deadline){
        if(ld.getLatestScan(scan, stamp)){
            std::cout << "[LiDAR] Direct scan OK, points = " << scan.size() << std::endl;
            return true;
        }
    }

    std::cerr << "[LiDAR] No direct scan yet. Continuing with normal SLAM checks."
              << std::endl;
    return running.load();
}


// Show a short sample without dumping binary data to the terminal.
std::string preview(std::string data){
    data.resize(std::min(data.size(), std::size_t(60)));
    for(char& c : data){
        if(c < 32 || c > 126) c = '.';
    }
    return data;
}


void printDebug(Packet counts, int speedL, int speedR, double distance,
                const std::shared_ptr<const MapSnapshot>& current){

    std::cout << "Controller : " << speedL << " , " << speedR
              << " | Counts : " << counts.leftCount << " , " << counts.rightCount
              << " | Encoder distance (m) : " << distance
              << " | AI : " << objects.load();

    if(current){
        double heading = current->pose.theta * 180.0 / 3.14159265;
        std::cout << " | X : " << current->pose.x
                  << " | Y : " << current->pose.y
                  << " | Heading (deg) : " << heading
                  << " | Points : " << current->scan.size();
    }else{
        std::cout << " | No SLAM snapshot yet";
    }

    std::cout << std::endl;
}


void drive(){
    using Clock = std::chrono::steady_clock;
    auto lastEncoder = Clock::now();
    bool haveCounts = false;
    double distance = 0;
    std::string buffer;
    Packet counts{};
    pollfd pad{controller.fd, 0, 0};
    bool ready = false;
    auto nextPrint = Clock::now();
    size_t totalBytes = 0;
    size_t validPackets = 0;
    size_t rejected = 0;
    std::string lastLine;

    try{
        while(running){

            if(poll(&pad, 1, 0) < 0 || pad.revents != 0){
                std::cerr << "[Controller] Poll failed or disconnected" << std::endl;
                break;
            }

            // Read only the bytes already waiting on the serial port.
            auto bytes = stm32.serialCom.available();
            if(bytes){
                std::string received = stm32.serialCom.read(bytes);
                totalBytes += received.size();
                buffer += received;
            }


            // Get the latest complete encoder packet
            bool updated = false;
            size_t end;

            while((end = buffer.find('\n')) != std::string::npos){

                lastLine = buffer.substr(0, end);
                std::istringstream line(lastLine);
                buffer.erase(0, end + 1);

                // Remove encoder packet prefix
                int first = line.peek();

                if(first == '<' || first == '[' || first == 'E') line.get();


                Packet next{};
                char colon, extra;


                // Parse left and right encoder counts
                if(!(line >> next.leftCount >> colon >> next.rightCount) ||
                   colon != ':' ||
                   (first == '<' && line.get() != '>') ||
                   (first == '[' && line.get() != ']') ||
                   (line >> extra)){
                    rejected++;
                    continue;
                }

                validPackets++;
                counts = next;
                updated = true;
            }

            if(buffer.size() > 256){
                lastLine = buffer.substr(0, 60);
                rejected++;
                buffer.clear();
            }

            // Calculate encoder movement for odometry and SLAM
            auto now = Clock::now();
            if(updated){
                float dt = std::chrono::duration<float>(now - lastEncoder).count();
                if(dt > 0){
                    auto d = driveOdom.calcDistanceTraveled(counts.leftCount, counts.rightCount, dt);
                    if(haveCounts) distance += d.deltaDist;
                    lastEncoder = now;
                    haveCounts = true;
                }
            }

            // Manual drive
            auto sticks = controller.stickValues.getAll();
            int speedL = motorSpeed(sticks[3]);
            int speedR = motorSpeed(sticks[1]);

            // Center both sticks once at startup and after losing sensor data
            auto current = slam.getMap();
            bool lidarOK = current && now - current->received < std::chrono::milliseconds(500);
            bool encoderOK = haveCounts && now - lastEncoder < std::chrono::milliseconds(250);

            if(!lidarOK || !encoderOK) ready = false;
            else if(speedL == 0 && speedR == 0) ready = true;

            if(!ready || !running){
                speedL = 0;
                speedR = 0;
            }

            stm32.send_Message("L:" + std::to_string(speedL) +
                              " R:" + std::to_string(speedR), "NON");

            // Print twice a second, using the same snapshot as the drive checks.
            if(now >= nextPrint){
                nextPrint = now + std::chrono::milliseconds(500);

                std::cout << "\n[STM32] bytes=" << totalBytes
                          << " valid=" << validPackets << " rejected=" << rejected
                          << " pending=" << buffer.size()
                          << " sample=[" << preview(lastLine.empty() ? buffer : lastLine) << "]\n";

                std::cout << "[Encoder] OK=" << encoderOK << " age_ms=";
                if(haveCounts)
                    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(
                        now - lastEncoder).count();
                else std::cout << "never";

                std::cout << " | [SLAM] OK=" << lidarOK << " age_ms=";
                if(current)
                    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(
                        Clock::now() - current->received).count();
                else std::cout << "never";

                std::cout << "\n[Drive] raw sticks=" << sticks[3] << "," << sticks[1]
                          << " ready=" << ready << " | ";

                if(!haveCounts) std::cout << "Waiting for valid encoder packet";
                else if(!encoderOK) std::cout << "Stale encoder data";
                else if(!current) std::cout << "Waiting for first SLAM map";
                else if(!lidarOK) std::cout << "Stale SLAM map";
                else if(!ready) std::cout << "Center both sticks";
                else std::cout << "Manual drive enabled";

                std::cout << "\n";
                printDebug(counts, speedL, speedR, distance, current);
            }

            usleep(20000);
        }
    }
    catch(const std::exception& e){
        std::cerr << e.what() << std::endl;
    }

    running = false;
    try{
        stm32.send_Message("L:0 R:0", "NON");
    }
    catch(const std::exception& e){
        std::cerr << "Stop failed - " << e.what() << std::endl;
    }
}


int main(){
    cv::Mat frame;
    std::signal(SIGINT, [](int){ running = false; });

    // Initialize hardware and AI
    stm32.send_Message("L:0 R:0", "NON");
    if(ai.InitalizeAI() != 0) return 1;
    if(!controller.open()) return 1;
    if(!controller.startPolling()) return 1;
    std::cout << "[STM32] /dev/ttyACM0 at 115200. Keep sticks centered." << std::endl;

    try{
        if(!checkLidar()) {
            controller.stopPolling();
            return 1;
        }

        // Discard old telemetry accumulated during AI and LiDAR initialization.
        stm32.serialCom.flushInput();

        if(!slam.startPolling()){
            std::cerr << "[SLAM] Failed to start polling" << std::endl;
            controller.stopPolling();
            return 1;
        }
    }
    catch(const std::exception& e){
        std::cerr << "[Startup] " << e.what() << std::endl;
        controller.stopPolling();
        return 1;
    }

    std::thread driveThread(drive);

    try{
        while(running){
            // Get camera frame
            if(!cam.update_frame(frame) || frame.empty()) break;

            // AI detections
            detections detect = ai.ParseImage(frame);
            ai.AnnotateImage(frame, detect);
            objects = ai.kept_boxes.size();

            cv::imshow("Camera Feed", frame);
            int key = cv::waitKey(1);
            if(key == 'q' || key == 27) break;
        }
    }
    catch(const std::exception& e){
        std::cerr << e.what() << std::endl;
    }

    running = false;
    driveThread.join();
    slam.stopPolling();
    controller.stopPolling();
    return 0;
}

