#include "utils.h"
#include <algorithm>

namespace utils {

float calculate_iou(const cv::Rect& box1, const cv::Rect& box2) {
    int x1 = std::max(box1.x, box2.x);
    int y1 = std::max(box1.y, box2.y);
    int x2 = std::min(box1.x + box1.width, box2.x + box2.width);
    int y2 = std::min(box1.y + box1.height, box2.y + box2.height);
    
    int intersection_area = std::max(0, x2 - x1) * std::max(0, y2 - y1);
    int union_area = box1.area() + box2.area() - intersection_area;
    
    return union_area > 0 ? static_cast<float>(intersection_area) / union_area : 0.0f;
}

std::vector<int> nms(const std::vector<cv::Rect>& boxes,
                     const std::vector<float>& scores,
                     float nms_threshold) {
    std::vector<int> indices;
    std::vector<std::pair<float, int>> score_index_pairs;
    
    for (size_t i = 0; i < scores.size(); ++i) {
        score_index_pairs.push_back({scores[i], i});
    }
    
    std::sort(score_index_pairs.begin(), score_index_pairs.end(),
              [](const std::pair<float, int>& a, const std::pair<float, int>& b) {
                  return a.first > b.first;
              });
    
    std::vector<bool> suppressed(boxes.size(), false);
    
    for (size_t i = 0; i < score_index_pairs.size(); ++i) {
        int idx = score_index_pairs[i].second;
        
        if (suppressed[idx]) continue;
        
        indices.push_back(idx);
        
        for (size_t j = i + 1; j < score_index_pairs.size(); ++j) {
            int idx2 = score_index_pairs[j].second;
            
            if (suppressed[idx2]) continue;
            
            float iou = calculate_iou(boxes[idx], boxes[idx2]);
            if (iou > nms_threshold) {
                suppressed[idx2] = true;
            }
        }
    }
    
    return indices;
}

cv::Rect scale_bbox(const cv::Rect& bbox, 
                    const cv::Size& original_size, 
                    const cv::Size& resized_size) {
    float scale_x = static_cast<float>(original_size.width) / resized_size.width;
    float scale_y = static_cast<float>(original_size.height) / resized_size.height;
    
    return cv::Rect(
        static_cast<int>(bbox.x * scale_x),
        static_cast<int>(bbox.y * scale_y),
        static_cast<int>(bbox.width * scale_x),
        static_cast<int>(bbox.height * scale_y)
    );
}

void draw_tracks(cv::Mat& frame, 
                const std::vector<cv::Rect>& bboxes,
                const std::vector<int>& track_ids,
                const std::vector<float>& scores) {
    for (size_t i = 0; i < bboxes.size(); ++i) {
        const auto& bbox = bboxes[i];
        int track_id = track_ids[i];
        float score = scores[i];
        
        // Generate color based on track ID
        cv::Scalar color(
            (track_id * 50) % 255,
            (track_id * 100) % 255,
            (track_id * 150) % 255
        );
        
        // Draw bounding box
        cv::rectangle(frame, bbox, color, 2);
        
        // Draw label
        std::string label = "ID:" + std::to_string(track_id) + 
                           " " + std::to_string(static_cast<int>(score * 100)) + "%";
        
        int baseline;
        cv::Size text_size = cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX, 0.5, 1, &baseline);
        
        cv::Point text_origin(bbox.x, bbox.y - 5);
        cv::rectangle(frame, 
                     text_origin + cv::Point(0, baseline),
                     text_origin + cv::Point(text_size.width, -text_size.height),
                     color, cv::FILLED);
        
        cv::putText(frame, label, text_origin, 
                   cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 255, 255), 1);
        
        // Draw center point
        cv::Point center(bbox.x + bbox.width / 2, bbox.y + bbox.height / 2);
        cv::circle(frame, center, 3, color, -1);
    }
}

} // namespace utils
