#include "STrack.h"

int STrack::count = 0;

STrack::STrack(const DETECTBOX& tlwh, float score) {
    _tlwh.resize(4);
    _tlwh = tlwh;

    is_activated = false;
    track_id = 0;
    state = TrackState::New;
    
    this->tlwh.resize(4);
    this->tlwh = tlwh;
    this->tlbr.resize(4);
    this->tlbr = tlwh_to_tlbr(tlwh);

    this->score = score;
    tracklet_len = 0;
}

STrack::~STrack() {}

void STrack::activate(KalmanFilter& kalman_filter, int frame_id) {
    this->track_id = this->next_id();

    DETECTBOX xyah = tlwh_to_xyah(_tlwh);
    KAL_DATA data = kalman_filter.initiate(xyah);
    this->mean = data.first;
    this->covariance = data.second;

    // Update tlwh and tlbr
    this->tlwh = _tlwh;
    this->tlbr = tlwh_to_tlbr(_tlwh);

    tracklet_len = 0;
    this->state = TrackState::Tracked;
    if (frame_id == 1) {
        this->is_activated = true;
    }
    this->frame_id = frame_id;
    this->start_frame = frame_id;
}

void STrack::re_activate(STrack& new_track, int frame_id, bool new_id) {
    this->_tlwh = new_track._tlwh;
    this->tlwh = _tlwh;
    this->tlbr = tlwh_to_tlbr(_tlwh);
    
    tracklet_len = 0;
    this->state = TrackState::Tracked;
    this->is_activated = true;
    this->frame_id = frame_id;
    this->score = new_track.score;
    if (new_id) {
        this->track_id = next_id();
    }
}

void STrack::update(STrack& new_track, int frame_id) {
    this->frame_id = frame_id;
    this->tracklet_len++;
    this->_tlwh = new_track._tlwh;
    this->tlwh = _tlwh;
    this->tlbr = tlwh_to_tlbr(_tlwh);
    
    this->state = TrackState::Tracked;
    this->is_activated = true;
    this->score = new_track.score;
}

DETECTBOX STrack::tlwh_to_xyah(const DETECTBOX& tlwh) {
    DETECTBOX xyah = tlwh;
    xyah(0) = tlwh(0) + tlwh(2) / 2;
    xyah(1) = tlwh(1) + tlwh(3) / 2;
    xyah(2) = tlwh(2) / tlwh(3);
    return xyah;
}

DETECTBOX STrack::to_xyah() {
    return tlwh_to_xyah(_tlwh);
}

DETECTBOX STrack::tlwh_to_tlbr(const DETECTBOX& tlwh) {
    DETECTBOX tlbr = tlwh;
    tlbr(2) += tlbr(0);
    tlbr(3) += tlbr(1);
    return tlbr;
}

void STrack::mark_lost() {
    state = TrackState::Lost;
}

void STrack::mark_removed() {
    state = TrackState::Removed;
}

int STrack::next_id() {
    count++;
    return count;
}

int STrack::end_frame() {
    return this->frame_id;
}

void STrack::multi_predict(std::vector<STrack*>& stracks, KalmanFilter& kalman_filter) {
    for (size_t i = 0; i < stracks.size(); i++) {
        if (stracks[i]->state != TrackState::Tracked) {
            stracks[i]->mean(7) = 0;
        }
        kalman_filter.predict(stracks[i]->mean, stracks[i]->covariance);
    }
}
