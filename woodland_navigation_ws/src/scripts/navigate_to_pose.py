#!/usr/bin/env python3

import argparse
import math
import sys

from action_msgs.msg import GoalStatus
import rclpy
from geometry_msgs.msg import PoseStamped
from nav2_msgs.action import NavigateToPose
from rclpy.action import ActionClient


def finite_float(value):
    number = float(value)
    if not math.isfinite(number):
        raise argparse.ArgumentTypeError("must be a finite number")
    return number


def parse_args():
    parser = argparse.ArgumentParser(
        description="Send a navigation goal to the Nav2 NavigateToPose action."
    )
    parser.add_argument("x", type=finite_float, help="goal X coordinate in meters")
    parser.add_argument("y", type=finite_float, help="goal Y coordinate in meters")
    parser.add_argument(
        "--yaw",
        type=finite_float,
        default=0.0,
        help="goal heading in radians (default: 0)",
    )
    parser.add_argument(
        "--frame",
        default="map",
        help="goal coordinate frame (default: map; use odom for odometry-only navigation)",
    )
    parser.add_argument(
        "--action",
        default="/navigate_to_pose",
        help="Nav2 action name (default: /navigate_to_pose)",
    )
    return parser.parse_args()


def main():
    args = parse_args()
    rclpy.init()
    node = rclpy.create_node("navigate_to_pose_client")
    client = ActionClient(node, NavigateToPose, args.action)

    try:
        node.get_logger().info("Waiting for Nav2 action server...")
        if not client.wait_for_server(timeout_sec=10.0):
            raise RuntimeError(
                f"Nav2 action server {args.action!r} was not available after 10 seconds"
            )

        goal = NavigateToPose.Goal()
        goal.pose = PoseStamped()
        goal.pose.header.frame_id = args.frame
        goal.pose.header.stamp = node.get_clock().now().to_msg()
        goal.pose.pose.position.x = args.x
        goal.pose.pose.position.y = args.y
        goal.pose.pose.orientation.z = math.sin(args.yaw / 2.0)
        goal.pose.pose.orientation.w = math.cos(args.yaw / 2.0)

        node.get_logger().info(
            f"Sending goal ({args.x:.2f}, {args.y:.2f}) in {args.frame!r}"
        )
        send_goal_future = client.send_goal_async(
            goal,
            feedback_callback=lambda feedback: node.get_logger().info(
                f"Distance remaining: {feedback.feedback.distance_remaining:.2f} m"
            ),
        )
        rclpy.spin_until_future_complete(node, send_goal_future)
        goal_handle = send_goal_future.result()
        if goal_handle is None or not goal_handle.accepted:
            raise RuntimeError(
                "Nav2 rejected the navigation goal. Check that bt_navigator is active "
                "with: ros2 lifecycle get /bt_navigator"
            )

        node.get_logger().info("Goal accepted")
        result_future = goal_handle.get_result_async()
        rclpy.spin_until_future_complete(node, result_future)
        result = result_future.result()
        if result is None:
            raise RuntimeError("Nav2 returned no result")

        status = result.status
        if status != GoalStatus.STATUS_SUCCEEDED:
            raise RuntimeError(f"Navigation failed with action status {status}")
        node.get_logger().info("Navigation goal reached")
    except KeyboardInterrupt:
        node.get_logger().info("Navigation goal interrupted")
    except RuntimeError as error:
        node.get_logger().error(str(error))
        return 1
    finally:
        client.destroy()
        node.destroy_node()
        rclpy.shutdown()

    return 0


if __name__ == "__main__":
    sys.exit(main())
