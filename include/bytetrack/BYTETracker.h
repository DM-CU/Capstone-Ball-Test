#pragma once

#include "STrack.h"

struct BYTETrackerConfig {
    float track_thresh = 0.5f;
    float high_thresh = 0.6f;
    float match_thresh = 0.8f;
    int frame_rate = 30;
    int track_buffer = 30;
};

class BYTETracker {
public:
    BYTETracker(const BYTETrackerConfig& config = BYTETrackerConfig());
    ~BYTETracker();
    
    std::vector<STrack> update(const std::vector<ByteTrackDetection>& detections);

private:
    std::vector<STrack*> joint_stracks(std::vector<STrack*>& tlista, std::vector<STrack>& tlistb);
    std::vector<STrack> joint_stracks(std::vector<STrack>& tlista, std::vector<STrack>& tlistb);
    std::vector<STrack> sub_stracks(std::vector<STrack>& tlista, std::vector<STrack>& tlistb);
    
    #include <map>
    void remove_duplicate_stracks(std::vector<STrack>& resa, std::vector<STrack>& resb, std::vector<STrack>& stracksa, std::vector<STrack>& stracksb);
    
    void linear_assignment(std::vector<std::vector<float>>& cost_matrix, int cost_matrix_size, int cost_matrix_size_size, float thresh,
        std::vector<std::vector<int>>& matches, std::vector<int>& unmatched_a, std::vector<int>& unmatched_b);
    std::vector<std::vector<float>> iou_distance(std::vector<STrack*>& atracks, std::vector<STrack>& btracks, int& dist_size, int& dist_size_size);
    std::vector<std::vector<float>> iou_distance(std::vector<STrack>& atracks, std::vector<STrack>& btracks);
    std::vector<std::vector<float>> ious(std::vector<std::vector<float>>& atlbrs, std::vector<std::vector<float>>& btlbrs);

private:
    BYTETrackerConfig config_;
    KalmanFilter kalman_filter_;
    
    std::vector<STrack> tracked_stracks_;
    std::vector<STrack> lost_stracks_;
    std::vector<STrack> removed_stracks_;
    
    int frame_id_;
    int max_time_lost_;
};
