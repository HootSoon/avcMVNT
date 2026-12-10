#include "ObjAI.hh"

ObjAI::OnnxAI(){
    pass;
}


int ObjAI::InitalizeAI(){
    model = readNetFromONNX(model_path);
    if (model.empty())
    {
        cout << "Cannot load ONNX model: " << model_path << endl;
        return -1;
    }
    return 0;
}


ObjAI::detections ObjAI::ParseImage(cv::Mat& image){
    Mat blob = blobFromImage(
        image,
        1.0 / 255.0,
        model_size,
        Scalar(),
        true,
        false
    );

    net.setInput(blob);
    Mat output = net.forward();
    return (ParseDetection(output));
}


ObjAI::detections ObjAI::ParseDetection(cv::Mat& detection){
    Mat detectionFormatted = detection.reshape(1, detection.size[1]);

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

            objDetects.boxes.push_back(Rect(left, top, right - left, bottom - top));
            objDetects.confidence_scores.push_back(score);
            objDetects.class_ids.push_back(class_id);
        }
    }
    return(objDetects);
} 
