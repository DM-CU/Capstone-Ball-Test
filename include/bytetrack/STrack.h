#pragma once

#include "dataType.h"
#include "KalmanFilter.h"

enum TrackState { New = 0, Tracked, Lost, Removed };

class STrack {
public:
    STrack(const DETECTBOX& tlwh, float score);
    ~STrack();

    static int next_id();
    static void multi_predict(std::vector<STrack*>& stracks, KalmanFilter& kalman_filter);
    
    DETECTBOX tlwh_to_xyah(const DETECTBOX& tlwh);
    DETECTBOX to_xyah();
    void mark_lost();
    void mark_removed();
    int end_frame();
    
    void activate(KalmanFilter& kalman_filter, int frame_id);
    void re_activate(STrack& new_track, int frame_id, bool new_id = false);
    void update(STrack& new_track, int frame_id);
    
    static DETECTBOX tlwh_to_tlbr(const DETECTBOX& tlwh);

public:
    bool is_activated;
    int track_id;
    int state;
    
    DETECTBOX _tlwh;
    DETECTBOX tlwh;
    DETECTBOX tlbr;
    int frame_id;
    int tracklet_len;
    int start_frame;
    
    KAL_MEAN mean;
    KAL_COVA covariance;
    float score;

private:
    static int count;
};
