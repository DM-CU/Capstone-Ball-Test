#include "BYTETracker.h"
#include "lapjv.h"
#include "utils.h"
#include <algorithm>
#include <map>

BYTETracker::BYTETracker(const BYTETrackerConfig& config)
    : config_(config), frame_id_(0) {
    max_time_lost_ = config_.frame_rate / 30.0 * config_.track_buffer;
}

BYTETracker::~BYTETracker() {}

std::vector<STrack> BYTETracker::update(const std::vector<ByteTrackDetection>& detections) {
    frame_id_++;
    
    std::vector<STrack> activated_stracks;
    std::vector<STrack> refind_stracks;
    std::vector<STrack> lost_stracks;
    std::vector<STrack> removed_stracks;
    
    std::vector<STrack> detections_high;
    std::vector<STrack> detections_low;
    
    for (const auto& det : detections) {
        DETECTBOX tlwh;
        tlwh << det.tlwh.x, det.tlwh.y, det.tlwh.width, det.tlwh.height;
        
        if (det.score >= config_.track_thresh) {
            detections_high.push_back(STrack(tlwh, det.score));
        } else {
            detections_low.push_back(STrack(tlwh, det.score));
        }
    }
    
    std::vector<STrack> unconfirmed;
    std::vector<STrack> tracked_stracks;
    for (auto& track : tracked_stracks_) {
        if (!track.is_activated) {
            unconfirmed.push_back(track);
        } else {
            tracked_stracks.push_back(track);
        }
    }
    
    std::vector<STrack> strack_pool = joint_stracks(tracked_stracks, lost_stracks_);
    std::vector<STrack*> strack_pool_ptrs;
    for (auto& track : strack_pool) {
        strack_pool_ptrs.push_back(&track);
    }
    STrack::multi_predict(strack_pool_ptrs, kalman_filter_);
    
    std::vector<std::vector<float>> dists;
    int dist_size = 0, dist_size_size = 0;
    dists = iou_distance(strack_pool_ptrs, detections_high, dist_size, dist_size_size);
    
    std::vector<std::vector<int>> matches;
    std::vector<int> u_track, u_detection;
    linear_assignment(dists, dist_size, dist_size_size, config_.match_thresh, matches, u_track, u_detection);
    
    for (size_t i = 0; i < matches.size(); i++) {
        STrack* track = &strack_pool[matches[i][0]];
        STrack* det = &detections_high[matches[i][1]];
        if (track->state == TrackState::Tracked) {
            track->update(*det, frame_id_);
            activated_stracks.push_back(*track);
        } else {
            track->re_activate(*det, frame_id_, false);
            refind_stracks.push_back(*track);
        }
    }
    
    std::vector<STrack> r_tracked_stracks;
    for (size_t i = 0; i < u_track.size(); i++) {
        if (strack_pool[u_track[i]].state == TrackState::Tracked) {
            r_tracked_stracks.push_back(strack_pool[u_track[i]]);
        }
    }
    
    dists.clear();
    dists = iou_distance(r_tracked_stracks, detections_low);
    
    matches.clear();
    u_track.clear();
    u_detection.clear();
    linear_assignment(dists, r_tracked_stracks.size(), detections_low.size(), 0.5, matches, u_track, u_detection);
    
    for (size_t i = 0; i < matches.size(); i++) {
        STrack* track = &r_tracked_stracks[matches[i][0]];
        STrack* det = &detections_low[matches[i][1]];
        if (track->state == TrackState::Tracked) {
            track->update(*det, frame_id_);
            activated_stracks.push_back(*track);
        } else {
            track->re_activate(*det, frame_id_, false);
            refind_stracks.push_back(*track);
        }
    }
    
    for (size_t i = 0; i < u_track.size(); i++) {
        STrack* track = &r_tracked_stracks[u_track[i]];
        if (track->state != TrackState::Lost) {
            track->mark_lost();
            lost_stracks.push_back(*track);
        }
    }
    
    std::vector<STrack> detections_remain;
    for (size_t i = 0; i < u_detection.size(); i++) {
        detections_remain.push_back(detections_high[u_detection[i]]);
    }
    
    dists.clear();
    dists = iou_distance(unconfirmed, detections_remain);
    
    matches.clear();
    std::vector<int> u_unconfirmed;
    u_detection.clear();
    linear_assignment(dists, unconfirmed.size(), detections_remain.size(), 0.7, matches, u_unconfirmed, u_detection);
    
    for (size_t i = 0; i < matches.size(); i++) {
        unconfirmed[matches[i][0]].update(detections_remain[matches[i][1]], frame_id_);
        activated_stracks.push_back(unconfirmed[matches[i][0]]);
    }
    
    for (size_t i = 0; i < u_unconfirmed.size(); i++) {
        STrack* track = &unconfirmed[u_unconfirmed[i]];
        track->mark_removed();
        removed_stracks.push_back(*track);
    }
    
    for (size_t i = 0; i < u_detection.size(); i++) {
        STrack* track = &detections_remain[u_detection[i]];
        if (track->score < config_.high_thresh)
            continue;
        track->activate(kalman_filter_, frame_id_);
        activated_stracks.push_back(*track);
    }
    
    for (auto& track : lost_stracks_) {
        if (frame_id_ - track.end_frame() > max_time_lost_) {
            track.mark_removed();
            removed_stracks.push_back(track);
        }
    }
    
    tracked_stracks_.clear();
    tracked_stracks_ = joint_stracks(activated_stracks, refind_stracks);
    
    lost_stracks_ = sub_stracks(lost_stracks_, tracked_stracks_);
    for (auto& track : lost_stracks) {
        lost_stracks_.push_back(track);
    }
    
    lost_stracks_ = sub_stracks(lost_stracks_, removed_stracks_);
    for (auto& track : removed_stracks) {
        removed_stracks_.push_back(track);
    }
    
    remove_duplicate_stracks(tracked_stracks_, lost_stracks_, tracked_stracks_, lost_stracks_);
    
    std::vector<STrack> output_stracks;
    for (auto& track : tracked_stracks_) {
        if (track.is_activated) {
            output_stracks.push_back(track);
        }
    }
    
    return output_stracks;
}

void BYTETracker::linear_assignment(std::vector<std::vector<float>>& cost_matrix, 
                                    int cost_matrix_size, int cost_matrix_size_size, 
                                    float thresh,
                                    std::vector<std::vector<int>>& matches, 
                                    std::vector<int>& unmatched_a, 
                                    std::vector<int>& unmatched_b) {
    if (cost_matrix.size() == 0) {
        for (int i = 0; i < cost_matrix_size; i++) {
            unmatched_a.push_back(i);
        }
        for (int i = 0; i < cost_matrix_size_size; i++) {
            unmatched_b.push_back(i);
        }
        return;
    }
    
    std::vector<int> rowsol; std::vector<int> colsol;
    lapjv(cost_matrix, rowsol, colsol, true, thresh);
    
    for (size_t i = 0; i < rowsol.size(); i++) {
        if (rowsol[i] >= 0) {
            std::vector<int> match;
            match.push_back(i);
            match.push_back(rowsol[i]);
            matches.push_back(match);
        } else {
            unmatched_a.push_back(i);
        }
    }
    
    for (size_t i = 0; i < colsol.size(); i++) {
        if (colsol[i] < 0) {
            unmatched_b.push_back(i);
        }
    }
}

std::vector<std::vector<float>> BYTETracker::iou_distance(std::vector<STrack*>& atracks, 
                                                          std::vector<STrack>& btracks, 
                                                          int& dist_size, 
                                                          int& dist_size_size) {
    std::vector<std::vector<float>> cost_matrix;
    dist_size = atracks.size();
    dist_size_size = btracks.size();
    
    for (size_t i = 0; i < atracks.size(); i++) {
        std::vector<float> iou;
        for (size_t j = 0; j < btracks.size(); j++) {
            float iou_val = 1.0f - utils::calculate_iou(
                cv::Rect(atracks[i]->tlbr(0), atracks[i]->tlbr(1), 
                        atracks[i]->tlbr(2) - atracks[i]->tlbr(0), 
                        atracks[i]->tlbr(3) - atracks[i]->tlbr(1)),
                cv::Rect(btracks[j].tlbr(0), btracks[j].tlbr(1), 
                        btracks[j].tlbr(2) - btracks[j].tlbr(0), 
                        btracks[j].tlbr(3) - btracks[j].tlbr(1))
            );
            iou.push_back(iou_val);
        }
        cost_matrix.push_back(iou);
    }
    
    return cost_matrix;
}

std::vector<std::vector<float>> BYTETracker::iou_distance(std::vector<STrack>& atracks, 
                                                          std::vector<STrack>& btracks) {
    std::vector<std::vector<float>> cost_matrix;
    
    for (size_t i = 0; i < atracks.size(); i++) {
        std::vector<float> iou;
        for (size_t j = 0; j < btracks.size(); j++) {
            float iou_val = 1.0f - utils::calculate_iou(
                cv::Rect(atracks[i].tlbr(0), atracks[i].tlbr(1), 
                        atracks[i].tlbr(2) - atracks[i].tlbr(0), 
                        atracks[i].tlbr(3) - atracks[i].tlbr(1)),
                cv::Rect(btracks[j].tlbr(0), btracks[j].tlbr(1), 
                        btracks[j].tlbr(2) - btracks[j].tlbr(0), 
                        btracks[j].tlbr(3) - btracks[j].tlbr(1))
            );
            iou.push_back(iou_val);
        }
        cost_matrix.push_back(iou);
    }
    
    return cost_matrix;
}

std::vector<STrack*> BYTETracker::joint_stracks(std::vector<STrack*>& tlista, std::vector<STrack>& tlistb) {
    std::map<int, int> exists;
    std::vector<STrack*> res;
    for (size_t i = 0; i < tlista.size(); i++) {
        exists.insert(std::pair<int, int>(tlista[i]->track_id, 1));
        res.push_back(tlista[i]);
    }
    for (size_t i = 0; i < tlistb.size(); i++) {
        int tid = tlistb[i].track_id;
        if (!exists[tid] || exists.count(tid) == 0) {
            exists[tid] = 1;
            res.push_back(&tlistb[i]);
        }
    }
    return res;
}

std::vector<STrack> BYTETracker::joint_stracks(std::vector<STrack>& tlista, std::vector<STrack>& tlistb) {
    std::map<int, int> exists;
    std::vector<STrack> res;
    for (size_t i = 0; i < tlista.size(); i++) {
        exists.insert(std::pair<int, int>(tlista[i].track_id, 1));
        res.push_back(tlista[i]);
    }
    for (size_t i = 0; i < tlistb.size(); i++) {
        int tid = tlistb[i].track_id;
        if (!exists[tid] || exists.count(tid) == 0) {
            exists[tid] = 1;
            res.push_back(tlistb[i]);
        }
    }
    return res;
}

std::vector<STrack> BYTETracker::sub_stracks(std::vector<STrack>& tlista, std::vector<STrack>& tlistb) {
    std::map<int, STrack> stracks;
    for (size_t i = 0; i < tlista.size(); i++) {
        stracks.insert(std::pair<int, STrack>(tlista[i].track_id, tlista[i]));
    }
    for (size_t i = 0; i < tlistb.size(); i++) {
        int tid = tlistb[i].track_id;
        if (stracks.count(tid) != 0) {
            stracks.erase(tid);
        }
    }

    std::vector<STrack> res;
    std::map<int, STrack>::iterator it;
    for (it = stracks.begin(); it != stracks.end(); ++it) {
        res.push_back(it->second);
    }

    return res;
}

void BYTETracker::remove_duplicate_stracks(std::vector<STrack>& resa, std::vector<STrack>& resb,
                                          std::vector<STrack>& stracksa, std::vector<STrack>& stracksb) {
    std::vector<std::vector<float>> pdist = iou_distance(stracksa, stracksb);
    std::vector<std::pair<int, int>> pairs;
    
    for (size_t i = 0; i < pdist.size(); i++) {
        for (size_t j = 0; j < pdist[i].size(); j++) {
            if (pdist[i][j] < 0.15) {
                pairs.push_back(std::pair<int, int>(i, j));
            }
        }
    }

    std::vector<int> dupa, dupb;
    for (size_t i = 0; i < pairs.size(); i++) {
        int timep = stracksa[pairs[i].first].frame_id - stracksa[pairs[i].first].start_frame;
        int timeq = stracksb[pairs[i].second].frame_id - stracksb[pairs[i].second].start_frame;
        if (timep > timeq)
            dupb.push_back(pairs[i].second);
        else
            dupa.push_back(pairs[i].first);
    }

    for (size_t i = 0; i < stracksa.size(); i++) {
        if (std::find(dupa.begin(), dupa.end(), i) == dupa.end()) {
            resa.push_back(stracksa[i]);
        }
    }

    for (size_t i = 0; i < stracksb.size(); i++) {
        if (std::find(dupb.begin(), dupb.end(), i) == dupb.end()) {
            resb.push_back(stracksb[i]);
        }
    }
}
