#ifndef ONNXAI_HH
#define ONNXAI_HH

#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <fstream>
#include <iostream>
#include <vector>
#include <string>

struct detections
{
    /* data */
    std::vector<cv::Rect> boxes;
    std::vector<float> confidence_scores;
    std::vector<int> class_ids;
};


class OnnxAI{
    public:
    explicit OnnxAI(std::string AI_model, std::string AI_names);
    int InitalizeAI();
    
    detections ParseImage(cv::Mat& image);
    void AnnotateImage(cv::Mat& image, detections& detect);
    std::vector<int> kept_boxes;

    private:
    std::string model_path;
    std::string names_path;
    std::vector<std::string> class_names;

    cv::dnn::Net model;
    double start_time = 0.0;

    inline static const cv::Size model_size{640, 640};
    static constexpr float minimum_score = 0.5f;
    static constexpr float nms_threshold = 0.45f;
    
    detections ParseDetection(cv::Mat& detection, cv::Mat& image);

};




#endif