#include "types/types.hh"
#include "communication/tests/microControllerCom.h"
#include "utility/controller/controller.hh"
#include "utility/lidar/lidar.hh"
#include "encoded/driveOdometry.hh"
#include "localization/particleFilter.hh"
#include "slam/slamManager.hh"

#include <chrono>
#include <cmath>
#include <csignal>
#include <deque>
#include <iomanip>
#include <iostream>
#include <poll.h>
#include <sstream>
#include <string>
#include <unistd.h>

/*
12/23-2026 - HR

This is a modified version of lidar_ai_drive_controller_encoder.cpp that compares the encoder-only odometry with the 
LiDAR particle filter during manual driving. This allows us to compare the accuracy of the encoder only or with the
particle filter to make sure its not just making things worse. But we can tweak the particle filter significantly to 
have more control or less and should be able to make it more accurate than pure encoder. Ideally its better.
*/

// Compare encoder-only odometry with the LiDAR particle filter during manual driving.
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

controller gamepad("/dev/input/js0");
microcontroller stm32("/dev/ttyACM0", 115200);
lidar ld("/dev/ttyACM1");

driveOdometry driveOdom;
VoxelGrid map(100, 100, 50, 0.1);
particleFilter pf(100, 0, 0, 0);
slamManager slam(&pf, &driveOdom, &map, &ld);

volatile std::sig_atomic_t running = 1;

struct EncoderPose{
    double x = 0, y = 0, theta = 0;
    Clock::time_point time{};
};


int motorSpeed(int stick){
    if(std::abs(stick) < 3000) return 0;
    return stick * 100 / 32767;
}


// Keep the latest complete pair of cumulative counts, including "E 123 : -456".
bool readEncoders(std::string& buffer, Packet& counts){
    auto bytes = stm32.serialCom.available();
    if(bytes) buffer += stm32.serialCom.read(bytes);

    bool updated = false;
    std::size_t end;

    while((end = buffer.find('\n')) != std::string::npos){
        std::istringstream line(buffer.substr(0, end));
        buffer.erase(0, end + 1);

        line >> std::ws;
        int first = line.peek();
        if(first == 'E' || first == '<' || first == '[') line.get();

        Packet next{};
        char colon, extra;
        if(!(line >> next.leftCount >> colon >> next.rightCount)) continue;
        if(colon != ':') continue;
        if(first == '<' && line.get() != '>') continue;
        if(first == '[' && line.get() != ']') continue;
        if(line >> extra) continue;

        counts = next;
        updated = true;
    }

    if(buffer.size() > 256) buffer.clear();
    return updated;
}


double degrees(double radians){
    return std::atan2(std::sin(radians), std::cos(radians)) * 180.0 / 3.141592653589793;
}


void printRow(const char* name, double x, double y, double theta){
    std::cout << std::left << std::setw(18) << name << std::right
              << std::fixed << std::setprecision(3)
              << std::setw(10) << x << std::setw(10) << y
              << std::setprecision(2) << std::setw(14) << degrees(theta) << '\n';
}


void printComparison(const EncoderPose& encoder, const Particle& filtered){
    double dx = filtered.x - encoder.x;
    double dy = filtered.y - encoder.y;

    std::cout << "Estimate               X (m)     Y (m)   Heading (deg)\n";
    printRow("Encoder only", encoder.x, encoder.y, encoder.theta);
    printRow("Particle filter", filtered.x, filtered.y, filtered.theta);
    printRow("Filter - encoder", dx, dy, filtered.theta - encoder.theta);

    std::cout << "Position gap = " << std::hypot(dx, dy) * 100.0 << " cm\n";
}


void drive(){
    EncoderPose encoder;
    std::deque<EncoderPose> history;
    std::string buffer;
    Packet counts{};
    pollfd pad{gamepad.fd, 0, 0};
    bool ready = false;
    auto nextPrint = Clock::now();

    while(running){
        if(poll(&pad, 1, 0) < 0 || pad.revents != 0){
            std::cerr << "Controller disconnected or poll failed\n";
            break;
        }

        if(readEncoders(buffer, counts)){
            auto now = Clock::now();

            // The first packet establishes a count baseline and has zero motion.
            float dt = history.empty() ? 0.05f :
                std::chrono::duration<float>(now - encoder.time).count();

            if(dt > 0){
                // One call feeds SLAM and supplies the same deltas to our baseline.
                auto d = driveOdom.calcDistanceTraveled(
                    -counts.leftCount,
                    counts.rightCount,
                    dt
                );

                double mid = encoder.theta + d.deltaAngle / 2.0;
                encoder.x += d.deltaDist * std::cos(mid);
                encoder.y += d.deltaDist * std::sin(mid);
                encoder.theta += d.deltaAngle;
                encoder.time = driveOdom.lastUpdate;

                history.push_back(encoder);
                while(encoder.time - history.front().time > 1s) history.pop_front();
            }
        }

        auto current = slam.getMap();
        auto now = Clock::now();
        bool encoderOK = !history.empty() && now - encoder.time < 250ms;
        bool slamOK = current && now - current->received < 500ms;

        auto sticks = gamepad.stickValues.getAll();
        int left = motorSpeed(sticks[3]);
        int right = motorSpeed(sticks[1]);

        // Require fresh sensors and centered sticks at startup and after a dropout.
        if(!encoderOK || !slamOK) ready = false;
        else if(left == 0 && right == 0) ready = true;

        if(!ready || !running) left = right = 0;

        stm32.send_Message(
            "L:" + std::to_string(right) +
            " R:" + std::to_string(-left),
            "NON"
        );

        if(now >= nextPrint){
            nextPrint = now + 500ms;
            std::cout << '\n';

            if(!encoderOK) std::cout << "Stopped - waiting for fresh encoder data\n";
            else if(!slamOK) std::cout << "Stopped - waiting for a fresh SLAM map\n";
            else{
                if(!ready) std::cout << "Stopped - center both sticks\n";

                // Match host timestamps so newer wheel motion does not inflate the gap.
                auto sample = history.rbegin();
                while(sample != history.rend() && sample->time > current->received) ++sample;

                if(sample == history.rend() || current->received - sample->time > 250ms)
                    std::cout << "Waiting for a matching encoder sample\n";
                else
                    printComparison(*sample, current->pose);
            }
            std::cout.flush();
        }

        usleep(20000);
    }
}


int main(){
    std::signal(SIGINT, [](int){ running = 0; });
    int status = 0;

    try{
        stm32.send_Message("L:0 R:0", "NON");
        if(!gamepad.open() || !gamepad.startPolling()){
            std::cerr << "Controller startup failed\n";
            return 1;
        }

        if(slam.startPolling()){
            stm32.serialCom.flushInput();
            std::cout << "Center both sticks. Ctrl+C to stop.\n";
            drive();
        }else{
            std::cerr << "SLAM startup failed\n";
            status = 1;
        }
    }
    catch(const std::exception& e){
        std::cerr << e.what() << '\n';
        status = 1;
    }

    try{
        stm32.send_Message("L:0 R:0", "NON");
    }
    catch(const std::exception& e){
        std::cerr << "Stop failed - " << e.what() << '\n';
        status = 1;
    }

    slam.stopPolling();
    gamepad.stopPolling();
    return status;
}
