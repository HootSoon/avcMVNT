
#include "types/types.hh"
#include "communication/tests/microControllerCom.h"
#include "manipulation/roarm_ik.hh"
#include "utility/controller/controller.hh"
#include "utility/cameras/cameras.hh"
#include "objectDetection/OnnxAI.hh"
#include "pid/pidController.hh"
#include "encoded/driveOdometry.hh"
#include <unistd.h>
#include <iostream>
#include <chrono>
#include <algorithm>



/*
12/29/2026 - HR

This is a test script to run the ai model with the realsense camera feed for the newly created
intel cam class in cameras_HH. This is a modified version of the centering drive.
Should be super simple conversion from webcam to realsense cam because the interfacing was designed
to be pretty much the same, only change is addition of startup() to begin pipeline.
*/


microcontroller stm32("/dev/ttyACM0", 115200);
intelCam cam(0); 
pidController leftPID(40.0, 1.0, 0.1);
pidController rightPID(40.0, 1.0, 0.1);
driveOdometry driveOdom;

OnnxAI ai("../../objectDetection/openCV/models/yolov26n.onnx", "../../objectDetection/openCV/models/names.txt");




int main(){
    // Serial/Encoder Variables
    double timeDelay = 0.05;
    std::string received;
    Packet counts;
    //------------------


    // Cameras Variables
    bool read_Con;
    cv::Mat frame;
    //------------------

    OdometryDelta d;

    float speedL = 0.0f;
    float speedR = 0.0f;

    float pidSetL = 0;
    float pidSetR = 0;

    // Target Variables
    std::string target = "blue_ball";
    int targetID = 0;

    float minimumConfidence = 0.20f;
    float centerTolerance = 0.05f;
    float minVelocity = 0.10f;
    float maxVelocity = 0.40f;
    int maxCommand = 35;
    //------------------

    float centerX = frame.cols / 2.0f;
    float targetX = centerX;
    float error = 0.0f;

    auto previousTime = std::chrono::steady_clock::now();

    //Start intel pipeline
    cam.startup();

    try
    {
        if (ai.InitalizeAI() != 0)
        {
            std::cerr << "AI initialization failed" << std::endl;
            return 1;
        }
    }
    catch (const cv::Exception& e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    }


    while(true){


            // Get camera frame
    read_Con = cam.update_frame(frame);

    pidSetL = 0.0f;
    pidSetR = 0.0f;

        if(read_Con && !frame.empty()){

            centerX = frame.cols / 2.0f;

            // AI Detections
            detections detect = ai.ParseImage(frame);
            ai.AnnotateImage(frame, detect);

            int targetIndex = -1;
            float bestConfidence = minimumConfidence;

            // Find the target
            for(int i : ai.kept_boxes){

                if(detect.class_ids[i] == targetID &&
                detect.confidence_scores[i] >= bestConfidence){

                    targetIndex = i;
                    bestConfidence = detect.confidence_scores[i];
                }
            }

            cam.display_frame(frame);

            if(targetIndex != -1){

                cv::Rect box = detect.boxes[targetIndex];

                targetX = box.x + box.width / 2.0f;
                error = (targetX - centerX) / centerX;

                if(std::abs(error) > centerTolerance){

                    float velocity = std::clamp(
                        std::abs(error) * maxVelocity,
                        minVelocity,
                        maxVelocity
                    );

                    pidSetL = error > 0.0f ? velocity : -velocity;
                    pidSetR = -pidSetL;
                }
            }
        }



        // SET TARGET VELOCITY for pid algorithm
        leftPID.setPoint(pidSetL);
        rightPID.setPoint(pidSetR);

        // Get encoder serial packet & compute distances
        counts = stm32.parse_Serial(stm32.read_Serial(0));

        // Calculate actual elapsed time in seconds
        auto currentTime = std::chrono::steady_clock::now();

        timeDelay = std::chrono::duration<double>(currentTime - previousTime).count();
        previousTime = currentTime;

        d = driveOdom.calcDistanceTraveled(counts.leftCount, counts.rightCount, timeDelay);
        
        // Get speed commands from PID
        speedL = leftPID.calculate(static_cast<float>(d.leftVelocity),timeDelay);
        speedR = rightPID.calculate(static_cast<float>(d.rightVelocity),timeDelay);

        std::cout
            << "Hz: " << 1.0 / timeDelay
            << " | dt: " << timeDelay
            << " | Camera Error: " << error
            << " | Target: " << pidSetL << ", " << pidSetR
            << " | Measured: " << d.leftVelocity << ", " << d.rightVelocity
            << " | Command: " << speedL << ", " << speedR
            << std::endl;

        //stm32.send_Message("L:" + std::to_string(static_cast<int>(controller.values.getIndex(1)/32767.0f * -100)) + " R:" + std::to_string(static_cast<int>(controller.values.getIndex(3)/32767.0f * 100)),"NON");
        stm32.send_Message("L:" + std::to_string(static_cast<int>(speedL)) + " R:" + std::to_string(static_cast<int>(speedR)),"NON");
    }
  
}

