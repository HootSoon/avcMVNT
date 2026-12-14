#include "OnnxAI.hh"
#include <algorithm>

OnnxAI::OnnxAI(std::string AI_model, std::string AI_names){
    model_path = AI_model;
    names_path = AI_names;
}


int OnnxAI::InitalizeAI(){
    std::ifstream names_file(names_path);

    if (!names_file.is_open())
    {
        std::cout << "Cannot open file: " << names_path << std::endl;
        return -1;
    }

    std::string line;
    while (std::getline(names_file, line))
    {
        if (!line.empty())
            class_names.push_back(line);
    }


    model = cv::dnn::readNetFromONNX(model_path);
    if (model.empty())
    {
        std::cout << "Cannot load ONNX model: " << model_path << std::endl;
        return -1;
    }
    return 0;
}


detections OnnxAI::ParseImage(cv::Mat& image){
    start_time = (double)cv::getTickCount();

    cv::Mat blob = cv::dnn::blobFromImage(
        image,
        1.0 / 255.0,
        model_size,
        cv::Scalar(),
        true,
        false
    );

    model.setInput(blob);
    cv::Mat output = model.forward();
    return (ParseDetection(output, image));
}




detections OnnxAI::ParseDetection(
    cv::Mat& detection, cv::Mat& image)
{
    detections objDetects;

    if (detection.dims != 3 ||
        detection.size[0] != 1 ||
        detection.size[1] != 4 + (int)class_names.size() ||
        detection.type() != CV_32F)
    {
        std::cerr << "Unexpected ONNX output format"
                  << std::endl;
        return objDetects;
    }

    cv::Mat candidates =
        detection.reshape(1, detection.size[1]).t();

    float scaleX = (float)image.cols / model_size.width;
    float scaleY = (float)image.rows / model_size.height;

    for (int i = 0; i < candidates.rows; i++)
    {
        const float* data = candidates.ptr<float>(i);

        float center_x = data[0];
        float center_y = data[1];
        float width = data[2];
        float height = data[3];

        float best_score = 0.0f;
        int class_id = -1;

        for (int c = 4; c < candidates.cols; c++)
        {
            if (data[c] > best_score)
            {
                best_score = data[c];
                class_id = c - 4;
            }
        }

        if (best_score < minimum_score)
            continue;

        int left = cvRound((center_x - width * 0.5f) * scaleX);
        int top = cvRound((center_y - height * 0.5f) * scaleY);

        int box_width = cvRound(width * scaleX);
        int box_height = cvRound(height * scaleY);

        cv::Rect box(left, top, box_width, box_height);

        box &= cv::Rect(0, 0, image.cols, image.rows);

        if (box.empty())
            continue;

        objDetects.boxes.push_back(box);
        objDetects.confidence_scores.push_back(best_score);
        objDetects.class_ids.push_back(class_id);
    }

    return objDetects;
}


void OnnxAI::AnnotateImage(cv::Mat& image, detections& detect){
    std::vector<int> kept_boxes;

    // Might be able to change to batched , and also then takes in the class Id's
    cv::dnn::NMSBoxes(
        detect.boxes,
        detect.confidence_scores,
        minimum_score,
        nms_threshold,
        kept_boxes
    );


    for (int index : kept_boxes)
    {
        cv::Rect box = detect.boxes[index];
        int class_id = detect.class_ids[index];

        if (class_id < 0 || class_id >= (int)class_names.size())
            continue;

        cv::rectangle(
            image,
            box,
            cv::Scalar(0, 0, 255),
            2
        );

        std::string label =
            class_names[class_id] + " " +
            std::to_string((int)(detect.confidence_scores[index] * 100)) + "%";

        int label_y = std::max(box.y - 10, 20);
        cv::putText(
            image,
            label,
            cv::Point(box.x, label_y),
            cv::FONT_HERSHEY_SIMPLEX,
            0.7,
            cv::Scalar(0, 0, 255),
            2
        );
    }

    double elapsed_seconds =
        ((double)cv::getTickCount() - start_time) / cv::getTickFrequency();
    int fps = elapsed_seconds > 0.0
        ? (int)(1.0 / elapsed_seconds)
        : 0;

    cv::putText(
        image,
        "FPS: " + std::to_string(fps),
        cv::Point(50, 50),
        cv::FONT_HERSHEY_SIMPLEX,
        1.0,
        cv::Scalar(0, 0, 255),
        2
    );
}