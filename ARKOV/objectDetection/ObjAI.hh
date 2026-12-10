#ifndef OBJAI_HH
#define OBJAI_HH

#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <fstream>
#include <iostream>

struct detections
{
    /* data */
    vector<Rect> boxes;
    vector<float> confidence_scores;
    vector<int> class_ids;
};


class OnnxAI{
    public:
    explicit OnnxAI(int  AI_method, int AI_model);
    int InitalizeAI();
    
    detections ParseImage(cv::Mat& image);

    private:
    string model_path;
    string names_path;
    vector<string> class_names;

    cv::dnn::Net model;

    static constexpr Size model_size(640, 640);
    static constexpr float minimum_score = 0.5f;
    static constexpr float nms_threshold = 0.45f;

    void UpdateNames();
    void LoadONNXModel();
    
    detections ParseDetection(cv::Mat& detection);

}




#endif