#pragma once

#include <opencv2/opencv.hpp>
#include <onnxruntime_cxx_api.h>
#include <vector>
#include <string>

struct Detection {
    cv::Rect bbox;
    float confidence;
    int class_id;
};

class YOLOv8Detector {
public:
    YOLOv8Detector(const std::string& model_path, 
                   float conf_threshold = 0.5f,
                   float nms_threshold = 0.4f,
                   int input_size = 640);
    ~YOLOv8Detector();

    std::vector<Detection> detect(const cv::Mat& image);

private:
    void preprocess(const cv::Mat& image, std::vector<float>& input_tensor);
    std::vector<Detection> postprocess(const std::vector<float>& output_data,
                                       const cv::Size& original_size);
    
    Ort::Env env_;
    Ort::Session* session_;
    Ort::SessionOptions session_options_;
    Ort::AllocatorWithDefaultOptions allocator_;
    
    std::vector<Ort::AllocatedStringPtr> input_names_allocated_;
    std::vector<Ort::AllocatedStringPtr> output_names_allocated_;
    std::vector<const char*> input_names_;
    std::vector<const char*> output_names_;
    std::vector<int64_t> input_shape_;
    
    int input_size_;
    float conf_threshold_;
    float nms_threshold_;
    int basketball_class_id_;  // Class ID for basketball (typically 32 in COCO)
};
