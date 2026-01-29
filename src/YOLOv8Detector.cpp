#include "YOLOv8Detector.h"
#include "utils.h"
#include <iostream>
#include <algorithm>
#include <map>

YOLOv8Detector::YOLOv8Detector(const std::string& model_path, 
                               float conf_threshold,
                               float nms_threshold,
                               int input_size)
    : env_(ORT_LOGGING_LEVEL_WARNING, "YOLOv8"),
      session_(nullptr),
      input_size_(input_size),
      conf_threshold_(conf_threshold),
      nms_threshold_(nms_threshold),
      basketball_class_id_(32) {  // COCO basketball class
    
    // Configure session options
    session_options_.SetIntraOpNumThreads(1);
    session_options_.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    
    // Uncomment for GPU support (requires CUDA)
    // OrtCUDAProviderOptions cuda_options;
    // session_options_.AppendExecutionProvider_CUDA(cuda_options);
    
    // Create session
    std::wstring model_path_w(model_path.begin(), model_path.end());
    session_ = new Ort::Session(env_, model_path_w.c_str(), session_options_);
    
    // Get input/output names
    size_t num_input_nodes = session_->GetInputCount();
    size_t num_output_nodes = session_->GetOutputCount();
    
    for (size_t i = 0; i < num_input_nodes; i++) {
        auto input_name = session_->GetInputNameAllocated(i, allocator_);
        input_names_allocated_.push_back(std::move(input_name));
        input_names_.push_back(input_names_allocated_.back().get());
    }
    
    for (size_t i = 0; i < num_output_nodes; i++) {
        auto output_name = session_->GetOutputNameAllocated(i, allocator_);
        output_names_allocated_.push_back(std::move(output_name));
        output_names_.push_back(output_names_allocated_.back().get());
    }
    
    // Get input shape
    auto type_info = session_->GetInputTypeInfo(0);
    auto tensor_info = type_info.GetTensorTypeAndShapeInfo();
    input_shape_ = tensor_info.GetShape();
    
    std::cout << "YOLOv8 Model loaded successfully" << std::endl;
    std::cout << "Input shape: [" << input_shape_[0] << ", " 
              << input_shape_[1] << ", " << input_shape_[2] << ", " 
              << input_shape_[3] << "]" << std::endl;
}

YOLOv8Detector::~YOLOv8Detector() {
    if (session_) {
        delete session_;
    }
}

std::vector<Detection> YOLOv8Detector::detect(const cv::Mat& image) {
    // Preprocess
    std::vector<float> input_tensor;
    preprocess(image, input_tensor);
    
    // Create input tensor
    std::vector<int64_t> input_shape = {1, 3, input_size_, input_size_};
    auto memory_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    Ort::Value input_tensor_ort = Ort::Value::CreateTensor<float>(
        memory_info, input_tensor.data(), input_tensor.size(),
        input_shape.data(), input_shape.size()
    );
    
    // Run inference
    auto output_tensors = session_->Run(
        Ort::RunOptions{nullptr},
        input_names_.data(), &input_tensor_ort, 1,
        output_names_.data(), 1
    );
    
    // Get output data
    float* output_data = output_tensors[0].GetTensorMutableData<float>();
    auto output_shape = output_tensors[0].GetTensorTypeAndShapeInfo().GetShape();
    

    
    size_t output_size = 1;
    for (auto dim : output_shape) {
        output_size *= dim;
    }
    
    std::vector<float> output_vector(output_data, output_data + output_size);
    
    // Postprocess
    return postprocess(output_vector, image.size());
}

void YOLOv8Detector::preprocess(const cv::Mat& image, std::vector<float>& input_tensor) {
    // Resize with letterbox
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(input_size_, input_size_));
    
    // Convert BGR to RGB
    cv::Mat rgb;
    cv::cvtColor(resized, rgb, cv::COLOR_BGR2RGB);
    
    // Normalize to [0, 1] and convert to CHW format
    input_tensor.resize(3 * input_size_ * input_size_);
    
    for (int c = 0; c < 3; ++c) {
        for (int h = 0; h < input_size_; ++h) {
            for (int w = 0; w < input_size_; ++w) {
                input_tensor[c * input_size_ * input_size_ + h * input_size_ + w] = 
                    rgb.at<cv::Vec3b>(h, w)[c] / 255.0f;
            }
        }
    }
}

std::vector<Detection> YOLOv8Detector::postprocess(const std::vector<float>& output_data,
                                                    const cv::Size& original_size) {
    std::vector<Detection> detections;
    std::vector<cv::Rect> boxes;
    std::vector<float> confidences;
    std::vector<int> class_ids;
    
    static bool first_call = true;
    int total_objects = 0;
    int basketball_objects = 0;
    float max_conf_found = 0.0f;
    int max_conf_class = -1;
    std::map<int, int> class_counts;  // Track how many of each class
    
    // YOLOv8 output format: [1, 84, 8400]
    // Shape is [batch, 84 channels, 8400 detections]
    // Each of 84 channels contains 8400 values
    // Channels 0-3: x_center, y_center, width, height
    // Channels 4-83: class confidences for 80 classes
    int num_detections = 8400;
    int num_classes = 80;
    
    for (int i = 0; i < num_detections; ++i) {
        // Get box coordinates - data is in CHW format
        // Index: channel * width + detection_index
        float x_center = output_data[0 * num_detections + i];
        float y_center = output_data[1 * num_detections + i];
        float width = output_data[2 * num_detections + i];
        float height = output_data[3 * num_detections + i];
        
        // Find class with maximum confidence (basketball = class 32)
        float max_conf = 0.0f;
        int max_class = -1;
        
        for (int c = 0; c < num_classes; ++c) {
            float conf = output_data[(4 + c) * num_detections + i];
            // Apply sigmoid activation to convert logits to probabilities
            conf = 1.0f / (1.0f + std::exp(-conf));
            if (conf > max_conf) {
                max_conf = conf;
                max_class = c;
            }
        }
        
        // Track max confidence across all detections
        if (max_conf > max_conf_found) {
            max_conf_found = max_conf;
            max_conf_class = max_class;
        }
        
        // Count all objects above threshold for debugging
        if (max_conf >= conf_threshold_) {
            total_objects++;
            class_counts[max_class]++;
        }
        
        // Filter by basketball class and confidence threshold
        if (max_class == basketball_class_id_ && max_conf >= conf_threshold_) {
            basketball_objects++;
            if (first_call) {
                std::cout << "  Found basketball at: [" << x_center << "," << y_center 
                         << "] size: " << width << "x" << height << " conf: " << max_conf << std::endl;
            }
            // Convert to corner format and scale to original size
            float x1 = (x_center - width / 2.0f) * original_size.width / input_size_;
            float y1 = (y_center - height / 2.0f) * original_size.height / input_size_;
            float x2 = (x_center + width / 2.0f) * original_size.width / input_size_;
            float y2 = (y_center + height / 2.0f) * original_size.height / input_size_;
            
            boxes.push_back(cv::Rect(cv::Point(x1, y1), cv::Point(x2, y2)));
            confidences.push_back(max_conf);
            class_ids.push_back(max_class);
        }
    }
    
    if (first_call) {
        std::cout << "Detection summary:" << std::endl;
        std::cout << "  Total objects: " << total_objects << std::endl;
        std::cout << "  Basketballs (class 32): " << basketball_objects << std::endl;
        std::cout << "  Max confidence: " << max_conf_found << " (class " << max_conf_class << ")" << std::endl;
        std::cout << "  Top classes detected:" << std::endl;
        for (const auto& pair : class_counts) {
            if (pair.second > 10) {  // Only show classes with 10+ detections
                std::cout << "    Class " << pair.first << ": " << pair.second << " detections" << std::endl;
            }
        }
        first_call = false;
    }

    
    // Apply NMS
    std::vector<int> indices = utils::nms(boxes, confidences, nms_threshold_);
    
    for (int idx : indices) {
        Detection det;
        det.bbox = boxes[idx];
        det.confidence = confidences[idx];
        det.class_id = class_ids[idx];
        detections.push_back(det);
    }
    
    return detections;
}
