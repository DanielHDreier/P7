#!/usr/bin/env python3

import argparse
import math
import select
import sys
import termios
import time
import tty

import rclpy
from geometry_msgs.msg import Twist


def positive_float(value):
    number = float(value)
    if not math.isfinite(number) or number <= 0.0:
        raise argparse.ArgumentTypeError("must be a finite number greater than zero")
    return number


def parse_args():
    parser = argparse.ArgumentParser(
        description="Drive the robot using WASD in an SSH terminal."
    )
    parser.add_argument("--topic", default="/cmd_vel", help="Twist command topic")
    parser.add_argument(
        "--speed", type=positive_float, default=0.4, help="forward/reverse speed in m/s"
    )
    parser.add_argument(
        "--turn-rate",
        type=positive_float,
        default=0.3,
        help="unused, kept so old commands still work; use --max-steering-deg",
    )
    parser.add_argument(
        "--max-steering-deg",
        type=positive_float,
        default=35.0,
        help="steering angle for A/D (also capped by max_steering_angle_deg "
        "in base_controller.yaml)",
    )
    parser.add_argument(
        "--wheelbase",
        type=positive_float,
        default=0.49,
        help="wheelbase in m; must match wheelbase_m in base_controller.yaml",
    )
    parser.add_argument(
        "--steering-rate-deg-s",
        type=positive_float,
        default=80.0,
        help="steering angle change rate while stopped, in degrees per second",
    )
    parser.add_argument(
        "--steering-deadman",
        type=positive_float,
        default=1.0,
        help="center steering after this many seconds without A/D input",
    )
    parser.add_argument(
        "--deadman",
        type=positive_float,
        default=0.4,
        help="stop after this many seconds without a key press",
    )
    return parser.parse_args()


def main():
    args = parse_args()
    if not sys.stdin.isatty():
        raise SystemExit("Run this script in an interactive SSH terminal.")

    rclpy.init()
    node = rclpy.create_node("drive_keyboard")
    publisher = node.create_publisher(Twist, args.topic, 10)
    linear = 0.0
    angular = 0.0
    stopped_steering_angle = 0.0
    steering_direction = 0
    last_key_time = 0.0
    last_steering_key_time = 0.0
    last_update_time = time.monotonic()
    old_terminal = termios.tcgetattr(sys.stdin.fileno())

    def publish_command():
        command = Twist()
        command.linear.x = linear
        command.angular.z = angular
        publisher.publish(command)

    print(
        "W/S: drive, hold A/D: smoothly steer, release: smoothly center, "
        "Space: stop and center steering, Q: quit"
    )
    try:
        tty.setcbreak(sys.stdin.fileno())
        while rclpy.ok():
            readable, _, _ = select.select([sys.stdin], [], [], 0.05)
            if readable:
                key = sys.stdin.read(1).lower()
                if key == "q":
                    break
                if key == " ":
                    linear = 0.0
                    angular = 0.0
                    stopped_steering_angle = 0.0
                    steering_direction = 0
                    last_key_time = 0.0
                    last_steering_key_time = 0.0
                elif key in ("w", "s", "a", "d"):
                    last_key_time = time.monotonic()
                    if key == "w":
                        linear = args.speed
                        angular = 0.0
                        stopped_steering_angle = 0.0
                        steering_direction = 0
                        last_steering_key_time = 0.0
                    elif key == "s":
                        linear = -args.speed
                        angular = 0.0
                        stopped_steering_angle = 0.0
                        steering_direction = 0
                        last_steering_key_time = 0.0
                    elif key == "a":
                        steering_direction = 1
                        last_steering_key_time = time.monotonic()
                    elif key == "d":
                        steering_direction = -1
                        last_steering_key_time = time.monotonic()

            now = time.monotonic()
            delta_time = min(now - last_update_time, 0.1)
            last_update_time = now

            if last_key_time and now - last_key_time > args.deadman:
                linear = 0.0
                last_key_time = 0.0

            if linear == 0.0:
                steering_input_active = (
                    last_steering_key_time != 0.0
                    and now - last_steering_key_time <= args.steering_deadman
                )
                target_angle = (
                    steering_direction * math.radians(args.max_steering_deg)
                    if steering_input_active
                    else 0.0
                )
                max_angle_change = math.radians(
                    args.steering_rate_deg_s
                ) * delta_time
                angle_difference = target_angle - stopped_steering_angle
                if abs(angle_difference) <= max_angle_change:
                    stopped_steering_angle = target_angle
                else:
                    stopped_steering_angle += math.copysign(
                        max_angle_change, angle_difference
                    )
                angular = stopped_steering_angle
            else:
                # The base controller steers atan(wheelbase * angular / linear),
                # so this gives exactly max_steering_deg, forwards and reverse.
                angular = (
                    steering_direction * linear
                    * math.tan(math.radians(args.max_steering_deg))
                    / args.wheelbase
                    if steering_direction
                    else 0.0
                )

            publish_command()
    except KeyboardInterrupt:
        pass
    finally:
        linear = 0.0
        angular = 0.0
        for _ in range(3):
            publish_command()
            time.sleep(0.02)
        termios.tcsetattr(sys.stdin.fileno(), termios.TCSADRAIN, old_terminal)
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
