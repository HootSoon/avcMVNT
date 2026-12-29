#include "cameras.hh"
#include <iostream>



// CV Webcam Functionalities
cv_Webcam::cv_Webcam(int cam_ID) : cap(cam_ID) {
    if (!cap.isOpened()) {
        std::cerr << "[ERROR] No cam at ID: " << cam_ID << std::endl;
    }
}

bool cv_Webcam::update_frame(cv::Mat& frame) {
    if (!cap.isOpened()) {
        return false;
    }
    return cap.read(frame);
}

void cv_Webcam::display_frame(const cv::Mat& frame) {
    if (!frame.empty()) {
        cv::imshow("Camera Feed", frame);
        cv::waitKey(1); 
    }
}

void cv_Webcam::cleanup() {
    if (cap.isOpened()) {
        cap.release();
    }
    cv::destroyAllWindows();
}
//-----------------------------------------------------------------



// Good resource for implementing code: https://github.com/realsenseai/librealsense/wiki/API-How-To


// Realsense depth cam
intelCam::intelCam(int cam_ID) {
    rs2::context ctx;
    auto list = ctx.query_devices(); // Get a snapshot of currently connected devices
    if ( !(cam_ID >= 0 && cam_ID < list.size()) ) 
        throw std::runtime_error("No device detected. Is it plugged in?");
    dev = list.[cam_ID]; 

}

bool intelCam::startup(){

}


void intelCam::cleanup() {
    
}


//-----------------------------------------------------------------