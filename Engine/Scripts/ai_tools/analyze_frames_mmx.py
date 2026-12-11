#!/usr/bin/env python3
"""
analyze_frames_mmx.py - Analyze HLVM render frame dumps using mmx CLI vision

Uses the mmx CLI tool to analyze images with MiniMax VLM.
Requires: mmx CLI installed and authenticated.

Usage:
    python analyze_frames_mmx.py --dir /path/to/frame/dumps
    python analyze_frames_mmx.py --dir /path/to/dumps --output analysis.json
    python analyze_frames_mmx.py --dir /path/to/dumps --prompt "Describe artifacts"
"""

import argparse
import glob
import json
import os
import subprocess
import sys
from pathlib import Path


def find_images(directory: str, pattern: str) -> list:
    """Find and return sorted list of image files matching pattern in directory."""
    search_path = Path(directory) / pattern
    files = sorted(glob.glob(str(search_path)))

    if not files:
        search_path_cwd = Path.cwd() / directory / pattern
        files = sorted(glob.glob(str(search_path_cwd)))

    return files


def analyze_single_image(image_path: str, prompt: str) -> dict:
    """Call mmx vision describe on a single image."""
    cmd = [
        "mmx", "vision", "describe",
        "--image", image_path,
        "--output", "json",
        "--quiet"
    ]

    if prompt:
        cmd.extend(["--prompt", prompt])

    try:
        result = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            timeout=120
        )

        if result.returncode != 0:
            return {
                "image": str(image_path),
                "error": result.stderr or "Command failed",
                "success": False
            }

        try:
            data = json.loads(result.stdout)
            return {
                "image": str(image_path),
                "description": data.get("content", ""),
                "success": True
            }
        except json.JSONDecodeError:
            return {
                "image": str(image_path),
                "error": f"Failed to parse JSON: {result.stdout}",
                "success": False
            }

    except subprocess.TimeoutExpired:
        return {
            "image": str(image_path),
            "error": "Timeout",
            "success": False
        }
    except Exception as e:
        return {
            "image": str(image_path),
            "error": str(e),
            "success": False
        }


def main():
    parser = argparse.ArgumentParser(
        description="Analyze HLVM render frame dumps using mmx CLI vision"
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
        "--prompt", "-p",
        default="Describe this render frame for debugging. Note any visual artifacts, lighting issues, or rendering anomalies.",
        help="Prompt to send to the vision model"
    )
    parser.add_argument(
        "--output", "-o",
        help="Optional JSON output file path"
    )

    args = parser.parse_args()

    images = find_images(args.dir, args.glob)

    if not images:
        print(f"Error: No images found in '{args.dir}' matching '{args.glob}'", file=sys.stderr)
        sys.exit(1)

    print(f"Found {len(images)} images to analyze...", file=sys.stderr)

    results = []
    for img_path in images:
        print(f"  Analyzing: {Path(img_path).name}...", file=sys.stderr, end=" ")
        result = analyze_single_image(img_path, args.prompt)
        results.append(result)
        if result["success"]:
            print("OK", file=sys.stderr)
        else:
            print(f"FAILED: {result.get('error', 'unknown')}", file=sys.stderr)

    successful = [r for r in results if r["success"]]
    failed = [r for r in results if not r["success"]]

    print(f"\nAnalyzed {len(successful)}/{len(results)} images successfully", file=sys.stderr)

    if failed:
        print(f"Failed images:", file=sys.stderr)
        for r in failed:
            print(f"  {r['image']}: {r['error']}", file=sys.stderr)

    output = {
        "summary": f"Analyzed {len(successful)} render frames",
        "results": results
    }

    print("\n" + "=" * 60)
    print("ANALYSIS RESULTS")
    print("=" * 60)
    for r in results:
        if r["success"]:
            print(f"\n[{Path(r['image']).name}]")
            print(r["description"])
    print("=" * 60)

    if args.output:
        with open(args.output, "w") as f:
            json.dump(output, f, indent=2)
        print(f"\nAnalysis saved to: {args.output}", file=sys.stderr)

    return 0 if not failed else 1


if __name__ == "__main__":
    sys.exit(main())
