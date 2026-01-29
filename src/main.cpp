#include "YOLOv8Detector.h"
#include "BYTETracker.h"
#include "utils.h"
#include <iostream>
#include <opencv2/opencv.hpp>

int main(int argc, char** argv) {
    try {
    if (argc < 3) {
        std::cout << "Usage: " << argv[0] << " <model_path> <video_path>" << std::endl;
        std::cout << "Example: " << argv[0] << " yolov8n.onnx basketball.mp4" << std::endl;
        return -1;
    }

    std::string model_path = argv[1];
    std::string video_path = argv[2];

    // Initialize detector
    std::cout << "Loading YOLOv8 model..." << std::endl;
    YOLOv8Detector detector(model_path, 0.3f, 0.5f, 640);  // Lower confidence for basketballs

    // Initialize tracker
    std::cout << "Initializing ByteTrack..." << std::endl;
    BYTETrackerConfig tracker_config;
    tracker_config.track_thresh = 0.3f;  // Match detection threshold
    tracker_config.high_thresh = 0.4f;
    tracker_config.match_thresh = 0.8f;
    tracker_config.frame_rate = 30;
    tracker_config.track_buffer = 30;
    BYTETracker tracker(tracker_config);

    // Open video
    cv::VideoCapture cap(video_path);
    if (!cap.isOpened()) {
        std::cerr << "Error: Could not open video file: " << video_path << std::endl;
        return -1;
    }

    // Get video properties
    int frame_width = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    int frame_height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
    double fps = cap.get(cv::CAP_PROP_FPS);
    int total_frames = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_COUNT));

    std::cout << "Video info: " << frame_width << "x" << frame_height 
              << " @ " << fps << " FPS, Total frames: " << total_frames << std::endl;

    // Video writing disabled due to OpenCV build limitations
    // The tracking will display in real-time in a window
    std::cout << "⚠ Video writing disabled (OpenCV limitation). Live display only." << std::endl;
    std::cout << "Press ESC in the video window to stop." << std::endl;

    // Test window creation
    std::cout << "Creating display window..." << std::endl;
    try {
        cv::namedWindow("Basketball Tracker", cv::WINDOW_NORMAL);
        cv::resizeWindow("Basketball Tracker", 1280, 720);
        std::cout << "Window created successfully." << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error creating window: " << e.what() << std::endl;
        return -1;
    }

    cv::Mat frame;
    int frame_count = 0;
    double total_time = 0.0;

    std::cout << "\nProcessing video..." << std::endl;

    while (cap.read(frame)) {
        frame_count++;
        
        auto start = cv::getTickCount();

        // Run detection
        std::vector<::Detection> detections = detector.detect(frame);

        // Convert to ByteTrack format
        std::vector<ByteTrackDetection> byte_detections;
        for (const auto& det : detections) {
            ByteTrackDetection bt_det;
            bt_det.tlwh = cv::Rect_<float>(
                det.bbox.x, 
                det.bbox.y, 
                det.bbox.width, 
                det.bbox.height
            );
            bt_det.score = det.confidence;
            byte_detections.push_back(bt_det);
        }

        // Run tracking
        std::vector<STrack> tracks = tracker.update(byte_detections);

        // Prepare visualization data
        std::vector<cv::Rect> track_boxes;
        std::vector<int> track_ids;
        std::vector<float> track_scores;

        for (const auto& track : tracks) {
            cv::Rect box(
                static_cast<int>(track._tlwh(0)),
                static_cast<int>(track._tlwh(1)),
                static_cast<int>(track._tlwh(2)),
                static_cast<int>(track._tlwh(3))
            );
            track_boxes.push_back(box);
            track_ids.push_back(track.track_id);
            track_scores.push_back(track.score);
        }

        // Draw tracking results
        utils::draw_tracks(frame, track_boxes, track_ids, track_scores);
        
        // Also draw raw detections in green for visibility
        for (const auto& det : detections) {
            cv::rectangle(frame, det.bbox, cv::Scalar(0, 255, 0), 3);
            std::string label = "BALL " + std::to_string(static_cast<int>(det.confidence * 100)) + "%";
            cv::putText(frame, label, cv::Point(det.bbox.x, det.bbox.y - 10),
                       cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(0, 255, 0), 2);
        }

        auto end = cv::getTickCount();
        double elapsed = (end - start) / cv::getTickFrequency();
        total_time += elapsed;

        // Display FPS and frame info
        double current_fps = 1.0 / elapsed;
        std::string fps_text = "FPS: " + std::to_string(static_cast<int>(current_fps));
        std::string frame_text = "Frame: " + std::to_string(frame_count) + "/" + std::to_string(total_frames);
        std::string tracks_text = "Tracks: " + std::to_string(tracks.size());
        
        cv::putText(frame, fps_text, cv::Point(10, 30), 
                   cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2);
        cv::putText(frame, frame_text, cv::Point(10, 70), 
                   cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2);
        cv::putText(frame, tracks_text, cv::Point(10, 110), 
                   cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2);

        // Display frame (video writing disabled)
        try {
            cv::imshow("Basketball Tracker", frame);
            int key = cv::waitKey(30);  // Wait 30ms for smoother display
            if (key == 27) {  // ESC key
                std::cout << "ESC pressed, stopping..." << std::endl;
                break;
            }
        } catch (const std::exception& e) {
            std::cerr << "Error displaying frame: " << e.what() << std::endl;
            break;
        }

        // Progress update
        if (frame_count % 30 == 0) {
            std::cout << "Processed " << frame_count << "/" << total_frames 
                     << " frames (" << static_cast<int>(100.0 * frame_count / total_frames) 
                     << "%) - Avg FPS: " << frame_count / total_time << std::endl;
        }
    }

    cap.release();
    cv::destroyAllWindows();

    std::cout << "\nProcessing complete!" << std::endl;
    std::cout << "Total frames: " << frame_count << std::endl;
    std::cout << "Average FPS: " << frame_count / total_time << std::endl;
    std::cout << "Note: Video output was not saved (live display only)" << std::endl;

    return 0;
    } catch (const cv::Exception& e) {
        std::cerr << "OpenCV exception: " << e.what() << std::endl;
        return -1;
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return -1;
    } catch (...) {
        std::cerr << "Unknown exception occurred" << std::endl;
        return -1;
    }
}