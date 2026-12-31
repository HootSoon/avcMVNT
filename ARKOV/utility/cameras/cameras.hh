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
    bool update_frame(cv::Mat& frame);
    void display_frame(const cv::Mat& frame);

    float get_distance(int x, int y);

    void cleanup();

private:
    // Pipeline for the realsense camera, gives high level APIs
    rs2::pipeline p;
    rs2::device dev; // Camera device
    rs2::config cfg;

    // Align depth measurements with the color camera
    rs2::align align{RS2_STREAM_COLOR};

    // Most recent camera frames
    rs2::frameset frames;

    bool running = false;

};

#endif // CAMERAS_HH