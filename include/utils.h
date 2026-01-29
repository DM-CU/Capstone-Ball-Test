#pragma once

#include <opencv2/opencv.hpp>
#include <vector>

namespace utils {

// NMS (Non-Maximum Suppression)
std::vector<int> nms(const std::vector<cv::Rect>& boxes,
                     const std::vector<float>& scores,
                     float nms_threshold);

// Calculate IoU
float calculate_iou(const cv::Rect& box1, const cv::Rect& box2);

// Scale bounding box from resized image to original image
cv::Rect scale_bbox(const cv::Rect& bbox, 
                    const cv::Size& original_size, 
                    const cv::Size& resized_size);

// Draw tracking results
void draw_tracks(cv::Mat& frame, 
                const std::vector<cv::Rect>& bboxes,
                const std::vector<int>& track_ids,
                const std::vector<float>& scores);

} // namespace utils
