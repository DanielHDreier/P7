#!/usr/bin/env bash
set -euo pipefail

if ! command -v ros2 >/dev/null 2>&1; then
    echo "ros2 was not found; source the ROS and workspace setup files first." >&2
    exit 1
fi

bag_root="${1:-$HOME/rosbags}"
timestamp="$(date +%Y%m%d_%H%M%S)"
bag_path="${bag_root%/}/drive_${timestamp}"

mkdir -p "$bag_root"
echo "Recording all ROS topics to: $bag_path"
echo "Press Ctrl-C to stop recording."
exec ros2 bag record -a -o "$bag_path"
