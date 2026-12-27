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
#include <array>

/*
The Purpose of this test it to get some basic center based driving going

12/14/2026 - HR
First created

Added basic arm control and grab functionality, but no claw control yet. 
12/26/2026 - AM

targetIndex
*/


microcontroller stm32("/dev/ttyACM0", 115200);
cv_Webcam cam(0); 
pidController leftPID(40.0, 1.0, 0.1);
pidController rightPID(40.0, 1.0, 0.1);
driveOdometry driveOdom;

OnnxAI ai("../../objectDetection/openCV/models/yolov26n.onnx", "../../objectDetection/openCV/models/names.txt");

roarm arm("/dev/ttyUSB0", 115200);
ik_solver armIK(&arm);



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
    std::array<int, 4> balls = {0, 2, 4, 6};;

    float minimumConfidence = 0.20f;
    float centerTolerance = 0.05f;
    float minVelocity = 0.10f;
    float maxVelocity = 0.40f;
    int maxCommand = 35;
    //------------------

    float centerX = frame.cols / 2.0f;
    float targetX = centerX;
    float error = 0.0f;

    bool ballFound = false;

    float closeAreaFraction = 0.25f; //  in person testing required
    auto previousTime = std::chrono::steady_clock::now();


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
            float greatestArea = 0.0f;
            
            // Find the target
            for(int i : ai.kept_boxes){
                int classID = detect.class_ids[i];
                bool isBall = false;

                for(int ballID : balls){
                    if(classID == ballID){
                        isBall = true;
                        break;
                    }
                }

                if(!isBall || detect.confidence_scores[i] < bestConfidence){
                    continue;
                }

                cv::Rect box = detect.boxes[i];
                float area = box.width * box.height;

                if(area > greatestArea){
                    targetIndex = i;
                    bestConfidence = detect.confidence_scores[i];
                    greatestArea = area;
                }
            }

            ballFound = false;

            cam.display_frame(frame);

            if(targetIndex != -1){

                cv::Rect box = detect.boxes[targetIndex];

                targetX = box.x + box.width / 2.0f;
                error = (targetX - centerX) / centerX;

                float frameArea = static_cast<float>(frame.cols * frame.rows);

                float ballArea = static_cast<float>(box.width * box.height) / frameArea;

                //Turn towards ball
                if(std::abs(error) > centerTolerance){

                    float velocity = std::clamp(
                        std::abs(error) * maxVelocity,
                        minVelocity,
                        maxVelocity
                    );

                    pidSetL = error > 0.0f ? velocity : -velocity;
                    pidSetR = -pidSetL;
                }
                //drive towards ball
                else if(ballArea < closeAreaFraction){
                    pidSetL = maxVelocity;
                    pidSetR = maxVelocity;
                }
                else{
                    pidSetL = 0.0f;
                    pidSetR = 0.0f;
                    ballFound = true;
                }
            }

            if(ballFound){
                //in person testing required
                armIK.move_to_xyz(0, 14, 0, 8, 50, 10);
                
                armIK.move_to_xyz(-85, 14, 0, -2, 20, 10);

                //need to grab here, no existing claw control yet

                armIK.move_to_xyz(-85, 14, 0, -2, 20, 10);

                ballfound = false;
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

