"""
Export YOLOv8 model to ONNX format for C++ inference.

Requirements:
    pip install ultralytics onnx

Usage:
    python export_yolo.py
    python export_yolo.py --model yolov8s.pt --imgsz 640
"""

import argparse
from ultralytics import YOLO


def export_yolo_to_onnx(model_path='yolov8n.pt', imgsz=640):
    """
    Export YOLOv8 model to ONNX format.
    
    Args:
        model_path: Path to YOLOv8 .pt model file
        imgsz: Input image size (default: 640)
    """
    print(f"Loading YOLOv8 model: {model_path}")
    model = YOLO(model_path)
    
    print(f"Exporting to ONNX format (image size: {imgsz})...")
    model.export(
        format='onnx',
        imgsz=imgsz,
        simplify=True,          # Simplify ONNX model
        dynamic=False,          # Static input shape for better performance
        opset=12,              # ONNX opset version
    )
    
    output_name = model_path.replace('.pt', '.onnx')
    print(f"✓ Export successful: {output_name}")
    print(f"\nModel info:")
    print(f"  - Input shape: [1, 3, {imgsz}, {imgsz}]")
    print(f"  - Output shape: [1, 84, 8400] (YOLOv8 format)")
    print(f"  - Classes: 80 (COCO dataset)")
    print(f"  - Basketball class ID: 32")
    print(f"\nUsage in C++:")
    print(f"  ./basketball_tracker {output_name} video.mp4")


def main():
    parser = argparse.ArgumentParser(description='Export YOLOv8 to ONNX')
    parser.add_argument(
        '--model',
        type=str,
        default='yolov8n.pt',
        help='YOLOv8 model path (yolov8n.pt, yolov8s.pt, yolov8m.pt, etc.)'
    )
    parser.add_argument(
        '--imgsz',
        type=int,
        default=640,
        help='Input image size (default: 640)'
    )
    
    args = parser.parse_args()
    
    try:
        export_yolo_to_onnx(args.model, args.imgsz)
    except Exception as e:
        print(f"Error: {e}")
        print("\nMake sure you have ultralytics installed:")
        print("  pip install ultralytics")


if __name__ == '__main__':
    main()
