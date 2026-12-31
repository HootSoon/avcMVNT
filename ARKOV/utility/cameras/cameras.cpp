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
    dev = list[cam_ID]; 
    
    
    cfg.enable_device(dev.get_info(RS2_CAMERA_INFO_SERIAL_NUMBER));

    // These values can be changed , but rlly dont need to be, this is the resolution and framerate.
    // Can add more streams if needed
    cfg.enable_stream(RS2_STREAM_COLOR, 640, 480, RS2_FORMAT_BGR8, 30);
    cfg.enable_stream(RS2_STREAM_DEPTH, 640, 480, RS2_FORMAT_Z16, 30);

    /* Stream channels
    RS2_STREAM_COLOR
    RS2_STREAM_DEPTH
    RS2_STREAM_INFARED
    RS2_STREAM_ACCEL
    RS2_STREAM_GYRO
    */

    /* Data types
    RS2_FORMAT_BGR8
    RS2_FORMAT_RGB8
    RS2_FORMAT_Z16
    RS2_FORMAT_Y8
    RS2_FORMAT_MOTION_XYZ32F
    */

}

bool intelCam::startup(){
    if(running){ return true; }

    // Start pipeline
    p.start(cfg);

    running = true;
    return true;

}

bool intelCam::update_frame(cv::Mat& frame){

    if (!running)
        return false;

    try{
        // Get new camera frames
        rs2::frameset newFrames = p.wait_for_frames();

        // Align depth frame with color frame
        newFrames = align.process(newFrames);

        rs2::video_frame color = newFrames.get_color_frame();
        rs2::depth_frame depth = newFrames.get_depth_frame();

        if (!color || !depth)
            return false;

        // Convert color frame to OpenCV Mat
        frame = cv::Mat(
            color.get_height(),
            color.get_width(),
            CV_8UC3,
            (void*)color.get_data(),
            color.get_stride_in_bytes()
        ).clone();

        // Save corresponding depth and color frames
        frames = newFrames;

        return true;
    }
    catch (const rs2::error& e){
        std::cerr << "[ERROR] " << e.what() << std::endl;
        return false;
    }
}

void intelCam::display_frame(const cv::Mat& frame) {
    if (!frame.empty()) {
        cv::imshow("Camera Feed", frame);
        cv::waitKey(1); 
    }
}



float intelCam::get_distance(int x, int y){

    if (!running || !frames)
        return 0.0f;

    rs2::depth_frame depth = frames.get_depth_frame();

    if (!depth)
        return 0.0f;

    if (x < 0 || x >= depth.get_width() || y < 0 || y >= depth.get_height())
        return 0.0f;

    // Returns depth in meters
    return depth.get_distance(x, y);
}


void intelCam::cleanup() {

    if (running){
        try{
            p.stop();
        }
        catch (const rs2::error& e){
            std::cerr << "[ERROR] " << e.what() << std::endl;
        }

        running = false;
        frames = rs2::frameset();
    }
}


//-----------------------------------------------------------------