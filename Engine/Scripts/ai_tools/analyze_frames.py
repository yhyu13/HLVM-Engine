#!/usr/bin/env python3
"""
analyze_frames.py - Analyze HLVM render frame dumps using Anthropic Vision API

Reads PNG frame dumps from a directory and sends them to Anthropic's vision API
for AI-powered visual analysis. Useful for debugging render pipelines.

Usage:
    python analyze_frames.py --dir /path/to/frame/dumps
    python analyze_frames.py --dir /path/to/dumps --output analysis.json
    python analyze_frames.py --dir /path/to/dumps --max-images 5
"""

import argparse
import base64
import glob
import json
import os
import sys
from pathlib import Path

try:
    from dotenv import load_dotenv
except ImportError:
    load_dotenv = None

try:
    from PIL import Image
except ImportError:
    Image = None


ANTHROPIC_BASE_URL_DEFAULT = "https://api.minimaxi.com/anthropic"
MODEL_DEFAULT = "MiniMax-M2.7"
MAX_IMAGE_WIDTH = 1024


def load_env():
    """Load .env from script directory or current working directory."""
    if load_dotenv is None:
        print("Warning: python-dotenv not installed, .env file will not be loaded", file=sys.stderr)
        return

    script_dir = Path(__file__).parent.resolve()
    env_paths = [
        script_dir / ".env",
        script_dir.parent.parent / ".env",
        Path.cwd() / ".env",
    ]

    for env_path in env_paths:
        if env_path.exists():
            load_dotenv(env_path)
            break


def get_image_files(directory: str, pattern: str) -> list:
    """Find and return sorted list of image files matching pattern in directory."""
    search_path = Path(directory) / pattern
    files = sorted(glob.glob(str(search_path)))

    if not files:
        search_path_cwd = Path.cwd() / directory / pattern
        files = sorted(glob.glob(str(search_path_cwd)))

    return files


def resize_image_if_needed(image_path: str, max_width: int) -> bytes:
    """Resize image if it exceeds max_width, return bytes for base64 encoding."""
    if Image is None:
        with open(image_path, "rb") as f:
            return f.read()

    with Image.open(image_path) as img:
        if img.width <= max_width:
            img_byte_arr = BytesIO()
            img.save(img_byte_arr, format=img.format or "PNG")
            return img_byte_arr.getvalue()

        ratio = max_width / img.width
        new_height = int(img.height * ratio)
        img = img.resize((max_width, new_height), Image.LANCZOS)

        img_byte_arr = BytesIO()
        img.save(img_byte_arr, format=img.format or "PNG")
        return img_byte_arr.getvalue()


def encode_image_to_base64(image_bytes: bytes) -> str:
    """Encode image bytes to base64 string."""
    return base64.b64encode(image_bytes).decode("utf-8")


def build_content_blocks(image_paths: list) -> list:
    """Build Anthropic content blocks from image paths."""
    content_blocks = [
        {
            "type": "text",
            "text": "You are a render pipeline debugger. Describe all these frames in sequence. Note any visual artifacts, lighting issues, or rendering anomalies. Be specific about what each frame shows."
        }
    ]

    for img_path in image_paths:
        try:
            image_bytes = resize_image_if_needed(img_path, MAX_IMAGE_WIDTH)
            img_b64 = encode_image_to_base64(image_bytes)
            content_blocks.append({
                "type": "image",
                "source": {
                    "type": "base64",
                    "media_type": "image/png",
                    "data": img_b64
                }
            })
        except Exception as e:
            print(f"Warning: Failed to process image {img_path}: {e}", file=sys.stderr)
            continue

    return content_blocks


def analyze_frames(image_paths: list, model: str, api_key: str, base_url: str) -> dict:
    """Send images to Anthropic vision API and return analysis."""
    try:
        from anthropic import Anthropic
    except ImportError:
        print("Error: anthropic package not installed. Run: pip install anthropic", file=sys.stderr)
        sys.exit(1)

    client = Anthropic(base_url=base_url, api_key=api_key)
    content_blocks = build_content_blocks(image_paths)

    if len(content_blocks) <= 1:
        print("Error: No valid images to analyze", file=sys.stderr)
        sys.exit(1)

    response = client.messages.create(
        model=model,
        max_tokens=2048,
        messages=[{"role": "user", "content": content_blocks}]
    )

    text_blocks = [block.text for block in response.content if hasattr(block, 'text')]
    analysis_text = " ".join(text_blocks) if text_blocks else "No text response"

    return {
        "analysis": analysis_text,
        "frame_count": len(image_paths),
        "frames": [str(p) for p in image_paths],
        "model": model
    }


def main():
    parser = argparse.ArgumentParser(
        description="Analyze HLVM render frame dumps using Anthropic Vision API"
    )
    parser.add_argument(
        "--dir", "-d",
        required=True,
        help="Directory containing frame dump images"
    )
    parser.add_argument(
        "--glob", "-g",
        default="*_frame*.png",
        help="Glob pattern for finding images (default: *_frame*.png)"
    )
    parser.add_argument(
        "--model", "-m",
        default=MODEL_DEFAULT,
        help=f"Anthropic model to use (default: {MODEL_DEFAULT})"
    )
    parser.add_argument(
        "--max-images",
        type=int,
        default=10,
        help="Maximum number of images to send in one API call (default: 10)"
    )
    parser.add_argument(
        "--output", "-o",
        help="Optional JSON output file path"
    )

    args = parser.parse_args()

    load_env()

    api_key = os.getenv("ANTHROPIC_API_KEY")
    if not api_key:
        print("Error: ANTHROPIC_API_KEY not found in environment or .env file", file=sys.stderr)
        print("Please set ANTHROPIC_API_KEY in your .env file", file=sys.stderr)
        sys.exit(1)

    base_url = os.getenv("ANTHROPIC_BASE_URL", ANTHROPIC_BASE_URL_DEFAULT)

    image_paths = get_image_files(args.dir, args.glob)

    if not image_paths:
        print(f"Error: No images found in '{args.dir}' matching '{args.glob}'", file=sys.stderr)
        sys.exit(1)

    image_paths = image_paths[:args.max_images]

    print(f"Found {len(image_paths)} images to analyze...", file=sys.stderr)

    result = analyze_frames(image_paths, args.model, api_key, base_url)

    print("\n" + "=" * 60)
    print("ANALYSIS RESULT")
    print("=" * 60)
    print(result["analysis"])
    print("=" * 60)

    if args.output:
        with open(args.output, "w") as f:
            json.dump(result, f, indent=2)
        print(f"\nAnalysis saved to: {args.output}", file=sys.stderr)

    return 0


if __name__ == "__main__":
    from io import BytesIO
    sys.exit(main())
