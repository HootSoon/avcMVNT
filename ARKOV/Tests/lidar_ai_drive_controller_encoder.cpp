#include "types/types.hh"
#include "communication/tests/microControllerCom.h"
#include "utility/controller/controller.hh"
#include "utility/cameras/cameras.hh"
#include "objectDetection/OnnxAI.hh"
#include "utility/lidar/lidar.hh"
#include "encoded/driveOdometry.hh"
#include "localization/particleFilter.hh"
#include "slam/slamManager.hh"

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


void printDebug(Packet counts, int speedL, int speedR, double distance){
    auto current = slam.getMap();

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
        std::cout << " | Waiting for LiDAR";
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
    int printCount = 0;

    try{
        while(running){

            if(poll(&pad, 1, 0) < 0 || pad.revents != 0) break;

            // Read only the bytes already waiting on the serial port.
            auto bytes = stm32.serialCom.available();
            if(bytes) buffer += stm32.serialCom.read(bytes);


            // Get the latest complete encoder packet
            bool updated = false;
            size_t end;

            while((end = buffer.find('\n')) != std::string::npos){

                std::istringstream line(buffer.substr(0, end));
                buffer.erase(0, end + 1);

                // Remove encoder packet prefix
                int first = line.peek();

                if(first == '<' || first == '[' || first == 'E') line.get();


                Packet next{};
                char colon, extra;


                // Parse left and right encoder counts
                if(!(line >> next.leftCount >> colon >> next.rightCount)) continue;

                if(colon != ':') continue;

                if(first == '<' && line.get() != '>') continue;
                if(first == '[' && line.get() != ']') continue;

                if(line >> extra) continue;


                counts = next;
                updated = true;
            }

            if(buffer.size() > 256) buffer.clear();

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

            // Print about five times a second
            printCount++;
            if(printCount == 10){
                printDebug(counts, speedL, speedR, distance);
                printCount = 0;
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
    if(!slam.startPolling()) return 1;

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
