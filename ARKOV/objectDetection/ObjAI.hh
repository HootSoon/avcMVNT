#ifndef OBJAI_HH
#define OBJAI_HH

#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <fstream>
#include <iostream>

class AIHandler{
    public:
    explicit AIHandler(int  AI_method, int AI_model);
    

    private:
    string model_path;
    string names_path;
    vector<string> class_names;

    static constexpr Size model_size(640, 640);
    static constexpr float minimum_score = 0.5f;
    static constexpr float nms_threshold = 0.45f;

    void UpdateNames();
    void LoadONNXModel();

}




#endif