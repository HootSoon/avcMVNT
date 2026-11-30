#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <fstream>
#include <iostream>

using namespace cv;
using namespace cv::dnn;
using namespace std;

int main()
{
    const string model_path = "models/yolov26n.onnx";
    const string names_path = "models/names.txt";

    vector<string> class_names;
    ifstream names_file(names_path);

    if (!names_file.is_open())
    {
        cout << "Cannot open file: " << names_path << endl;
        return -1;
    }

    string line;
    while (getline(names_file, line))
    {
        class_names.push_back(line);
    }

    Net net = readNetFromONNX(model_path);
    if (net.empty())
    {
        cout << "Cannot load ONNX model: " << model_path << endl;
        return -1;
    }

    VideoCapture camera(0);
    if (!camera.isOpened())
    {
        cout << "Cannot open the webcam" << endl;
        return -1;
    }

    const Size model_size(640, 640);
    const float minimum_score = 0.5f;
    const float nms_threshold = 0.45f;

    while (true)
    {
        Mat image;
        if (!camera.read(image))
        {
            cout << "Cannot read a webcam frame" << endl;
            break;
        }

        double start_time = (double)getTickCount();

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

        vector<Rect> boxes;
        vector<float> confidence_scores;
        vector<int> class_ids;

        if (output.dims == 3)
        {
            Mat detections = output.reshape(1, output.size[1]);

            // Format [1, candidates, 6]
            // 6 = x1, y1, x2, y2, confidence, class_id
            if (detections.cols == 6)
            {
                for (int i = 0; i < detections.rows; i++)
                {
                    float score = detections.at<float>(i, 4);
                    int class_id = (int)detections.at<float>(i, 5);

                    if (score < minimum_score)
                        continue;

                    int left = cvRound(detections.at<float>(i, 0) *
                                       image.cols / model_size.width);
                    int top = cvRound(detections.at<float>(i, 1) *
                                      image.rows / model_size.height);
                    int right = cvRound(detections.at<float>(i, 2) *
                                        image.cols / model_size.width);
                    int bottom = cvRound(detections.at<float>(i, 3) *
                                         image.rows / model_size.height);

                    boxes.push_back(Rect(left, top, right - left, bottom - top));
                    confidence_scores.push_back(score);
                    class_ids.push_back(class_id);
                }
            }
            else
            {
                // Raw format
                Mat candidates;
                if (detections.rows < detections.cols)
                    candidates = detections.t();
                else
                    candidates = detections;

                if (candidates.cols < 5)
                {
                    cout << "Unexpected ONNX output format" << endl;
                    continue;
                }

                for (int i = 0; i < candidates.rows; i++)
                {
                    float center_x = candidates.at<float>(i, 0);
                    float center_y = candidates.at<float>(i, 1);
                    float box_width = candidates.at<float>(i, 2);
                    float box_height = candidates.at<float>(i, 3);

                    float best_score = 0.0f;
                    int class_id = -1;
                    
                    //class scores
                    for (int c = 4; c < candidates.cols; c++)
                    {
                        float score = candidates.at<float>(i, c);
                        if (score > best_score)
                        {
                            best_score = score;
                            class_id = c - 4;
                        }
                    }

                    if (best_score < minimum_score)
                        continue;

                    int left = cvRound(
                        (center_x - box_width * 0.5f) *
                        image.cols / model_size.width
                    );
                    int top = cvRound(
                        (center_y - box_height * 0.5f) *
                        image.rows / model_size.height
                    );
                    int width = cvRound(
                        box_width * image.cols / model_size.width
                    );
                    int height = cvRound(
                        box_height * image.rows / model_size.height
                    );

                    boxes.push_back(Rect(left, top, width, height));
                    confidence_scores.push_back(best_score);
                    class_ids.push_back(class_id);
                }
            }
        }
        else
        {
            cout << "Unexpected ONNX output dimensions: "
                 << output.dims << endl;
            continue;
        }

        vector<int> kept_boxes;
        NMSBoxes(
            boxes,
            confidence_scores,
            minimum_score,
            nms_threshold,
            kept_boxes
        );

        for (int index : kept_boxes)
        {
            Rect box = boxes[index];
            int class_id = class_ids[index];

            if (class_id < 0 || class_id >= (int)class_names.size())
                continue;

            rectangle(
                image,
                box,
                Scalar(0, 0, 255),
                2
            );

            string label =
                class_names[class_id] + " " +
                to_string((int)(confidence_scores[index] * 100)) + "%";

            int label_y = max(box.y - 10, 20);
            putText(
                image,
                label,
                Point(box.x, label_y),
                FONT_HERSHEY_SIMPLEX,
                0.7,
                Scalar(0, 0, 255),
                2
            );
        }

        double elapsed_seconds =
            ((double)getTickCount() - start_time) / getTickFrequency();
        int fps = elapsed_seconds > 0.0
            ? (int)(1.0 / elapsed_seconds)
            : 0;

        putText(
            image,
            "FPS: " + to_string(fps),
            Point(50, 50),
            FONT_HERSHEY_SIMPLEX,
            1.0,
            Scalar(0, 0, 255),
            2
        );

        imshow("YOLO Object Detection", image);

        if (waitKey(10) == 'q')
            break;
    }

    camera.release();
    destroyAllWindows();
    return 0;
}
