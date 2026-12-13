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




OnnxAI::detections OnnxAI::ParseDetection(cv::Mat& detection, cv::Mat& image){
    cv::Mat detectionFormatted = detection.reshape(1, detection.size[1]);

    detections objDetects;

    // Format [1, candidates, 6]
    // 6 = x1, y1, x2, y2, confidence, class_id
    if (detectionFormatted.cols == 6)
    {
        for (int i = 0; i < detectionFormatted.rows; i++)
        {
            float score = detectionFormatted.at<float>(i, 4);
            int class_id = (int)detectionFormatted.at<float>(i, 5);

            if (score < minimum_score)
                continue;

            int left = cvRound(detectionFormatted.at<float>(i, 0) *
                                image.cols / model_size.width);
            int top = cvRound(detectionFormatted.at<float>(i, 1) *
                                image.rows / model_size.height);
            int right = cvRound(detectionFormatted.at<float>(i, 2) *
                                image.cols / model_size.width);
            int bottom = cvRound(detectionFormatted.at<float>(i, 3) *
                                    image.rows / model_size.height);

            objDetects.boxes.push_back(cv::Rect(left, top, right - left, bottom - top));
            objDetects.confidence_scores.push_back(score);
            objDetects.class_ids.push_back(class_id);
        }
    }
    return(objDetects);
} 


cv::Mat OnnxAI::AnnotateImage(cv::Mat& image, detections detect){
    std::vector<int> kept_boxes;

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

    return image;
}