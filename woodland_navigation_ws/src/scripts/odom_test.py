#!/usr/bin/env python3
"""Measure how far the odometry thinks the robot moved, without Nav2.

Run sensors.launch.py (plus the base controller if you drive under power),
then start this script. Press Enter to start a run, move the robot a measured
distance, press Enter again and it prints:

  * /visual_odom          raw VO integration (before the ESKF)
  * increment integration sum of |v| * dt from /visual_odom/increment
  * /odometry/filtered    the ESKF output, which is what Nav2 and SLAM use

plus camera-side health: increment rate, gaps, inliers and speed. Comparing
the three distances tells you whether the camera or the filter loses distance.

  ros2 run woodland_navigation odom_test.py --distance 5.0
"""
import argparse
import math
import sys
import threading

import rclpy
from nav_msgs.msg import Odometry
from rclpy.duration import Duration
from rclpy.node import Node
from rclpy.time import Time
from tf2_ros import Buffer, TransformListener

from woodland_navigation.msg import VisualOdometryIncrement


def stamp_seconds(stamp):
    return stamp.sec + stamp.nanosec * 1e-9


def yaw_of(q):
    return math.atan2(2.0 * (q.w * q.z + q.x * q.y), 1.0 - 2.0 * (q.y * q.y + q.z * q.z))


class Track:
    """Start pose, path length and current pose of one Odometry topic."""

    def __init__(self):
        self.reset()

    def reset(self):
        self.start = None
        self.last = None
        self.path = 0.0
        self.count = 0

    def add(self, x, y, yaw):
        if self.start is None:
            self.start = (x, y, yaw)
        elif self.last is not None:
            self.path += math.hypot(x - self.last[0], y - self.last[1])
        self.last = (x, y, yaw)
        self.count += 1

    def summary(self):
        if self.start is None or self.last is None:
            return None
        dx = self.last[0] - self.start[0]
        dy = self.last[1] - self.start[1]
        dyaw = math.degrees(math.atan2(math.sin(self.last[2] - self.start[2]),
                                       math.cos(self.last[2] - self.start[2])))
        return math.hypot(dx, dy), self.path, dyaw


class OdomTest(Node):
    def __init__(self):
        super().__init__("odom_test")
        self.lock = threading.Lock()
        self.active = False
        self.tracks = {"/visual_odom": Track(), "/odometry/filtered": Track(),
                       "TF map->base_link": Track()}
        self.reset_increments()
        for topic in ("/visual_odom", "/odometry/filtered"):
            self.create_subscription(Odometry, topic,
                                     lambda msg, t=topic: self.on_odom(t, msg), 50)
        # What RViz shows with fixed frame "map": the odometry plus SLAM's map->odom.
        self.tf_buffer = Buffer()
        self.tf_listener = TransformListener(self.tf_buffer, self)
        self.create_timer(0.1, self.on_tf_timer)
        self.create_subscription(VisualOdometryIncrement, "/visual_odom/increment",
                                 self.on_increment, 50)

    def reset_increments(self):
        self.inc_count = 0
        self.inc_first = None
        self.inc_last = None
        self.inc_distance = 0.0
        self.inc_gaps_025 = 0
        self.inc_gaps_060 = 0
        self.inc_max_gap = 0.0
        self.inc_inliers = []
        self.inc_speed_max = 0.0
        self.inc_over_limit = 0

    def on_odom(self, topic, msg):
        with self.lock:
            if self.active:
                p = msg.pose.pose.position
                self.tracks[topic].add(p.x, p.y, yaw_of(msg.pose.pose.orientation))

    def on_tf_timer(self):
        try:
            tf = self.tf_buffer.lookup_transform("map", "base_link", Time(),
                                                 timeout=Duration(seconds=0.0))
        except Exception:  # no map frame (sensors.launch.py only) or not yet
            return
        with self.lock:
            if self.active:
                t = tf.transform.translation
                self.tracks["TF map->base_link"].add(t.x, t.y, yaw_of(tf.transform.rotation))

    def on_increment(self, msg):
        with self.lock:
            if not self.active:
                return
            t = stamp_seconds(msg.header.stamp)
            speed = math.sqrt(sum(v * v for v in msg.velocity))
            if self.inc_last is not None:
                dt = t - self.inc_last
                if 0.0 < dt < 1.0:
                    # Forward (base_link x) speed only: |v| would count jitter as distance.
                    self.inc_distance += msg.velocity[0] * dt
                self.inc_max_gap = max(self.inc_max_gap, dt)
                self.inc_gaps_025 += dt > 0.25
                self.inc_gaps_060 += dt > 0.6
            else:
                self.inc_first = t
            self.inc_last = t
            self.inc_count += 1
            self.inc_inliers.append(msg.inlier_count)
            self.inc_speed_max = max(self.inc_speed_max, speed)
            self.inc_over_limit += speed > 1.0

    def start(self):
        with self.lock:
            for track in self.tracks.values():
                track.reset()
            self.reset_increments()
            self.active = True

    def stop(self):
        with self.lock:
            self.active = False

    def report(self, true_distance):
        with self.lock:
            print("\n================ odometry test ================")

            def line(name, straight, path, extra=""):
                err = ""
                if true_distance:
                    err = f"  error {100.0 * (straight - true_distance) / true_distance:+6.1f} %"
                print(f"{name:<22} straight {straight:6.3f} m  path {path:6.3f} m{err}{extra}")

            for topic, track in self.tracks.items():
                result = track.summary()
                if result is None:
                    print(f"{topic:<22} no data received")
                else:
                    line(topic, result[0], result[1], f"  yaw {result[2]:+6.1f} deg")
            if self.inc_count:
                line("increment integration", self.inc_distance, self.inc_distance)
            if true_distance:
                print(f"{'tape measure':<22} {true_distance:6.3f} m")

            print("\n--- camera / VO health ---")
            if self.inc_count < 2:
                print("fewer than 2 increments received: is motion_estimation running?")
            else:
                span = self.inc_last - self.inc_first
                inliers = sorted(self.inc_inliers)
                print(f"increments       {self.inc_count} in {span:.1f} s "
                      f"({self.inc_count / max(span, 1e-6):.1f} Hz)")
                print(f"gaps > 0.25 s    {self.inc_gaps_025}   gaps > 0.6 s {self.inc_gaps_060}"
                      f"   longest {self.inc_max_gap:.2f} s")
                print(f"inliers          min {inliers[0]}  median {inliers[len(inliers) // 2]}"
                      f"  max {inliers[-1]}")
                print(f"max VO speed     {self.inc_speed_max:.2f} m/s "
                      f"({self.inc_over_limit} increments over 1.0 m/s are rejected)")

            print("\nHow to read it:")
            print("  /visual_odom and increments close to the tape, filtered short -> ESKF")
            print("  /visual_odom already short -> camera side (depth, timestamps, mount)")
            print("  filtered right but TF map->base_link short -> SLAM moves map->odom")
            print("  TF map->base_link right but the map looks small -> depth/scan ranges")
            print("===============================================\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--distance", type=float, default=0.0,
                        help="tape-measured distance of the run in metres (for the error %%)")
    args, ros_args = parser.parse_known_args()

    rclpy.init(args=ros_args)
    node = OdomTest()
    spinner = threading.Thread(target=rclpy.spin, args=(node,), daemon=True)
    spinner.start()

    try:
        while True:
            input("Robot still at the start mark? Press Enter to START the run...")
            node.start()
            print("Recording. Move the robot, stop it, then press Enter to STOP.")
            input()
            node.stop()
            node.report(args.distance)
            again = input("Another run? [Y/n] ").strip().lower()
            if again == "n":
                break
    except (KeyboardInterrupt, EOFError):
        node.stop()
        node.report(args.distance)
    finally:
        node.destroy_node()
        rclpy.shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
