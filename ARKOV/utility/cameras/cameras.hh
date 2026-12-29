#ifndef CAMERAS_HH
#define CAMERAS_HH


// OpenCV Camera
#include <opencv2/opencv.hpp>

// Realsense Depth Camera
#include <librealsense2/rs.hpp>


class cv_Webcam {
/*
    Regular webcam video handling through opencv cam wrapper
*/
public:
    explicit cv_Webcam(int cam_ID);
    ~cv_Webcam() { cleanup(); } 

    bool update_frame(cv::Mat& frame);
    void display_frame(const cv::Mat& frame);
    void cleanup();

private:
    cv::VideoCapture cap;
};


class intelCam{
/*
    Handles the camera interfacing with the realsense2 sdk for the intel
    depth sensing 400 series specifically the 435i cam.
*/
public:
    explicit intelCam(int cam_ID);
    ~intelCam() { cleanup(); } 

    bool startup();
    void cleanup();

private:
    // Pipeline for the realsense camera, gives high level APIs
    rs2::pipeline p;
    rs2::device dev; // Camera device

};

#endif // CAMERAS_HH