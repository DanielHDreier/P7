#!/usr/bin/env python3
"""Terminal replacement for RViz: watch the robot and send Nav2 goals.

Run on the robot (e.g. over SSH) while online_navigation_rviz.launch.py runs:

    ros2 run woodland_navigation nav_terminal.py

Commands:
    x y [yaw_deg]   send a goal in the map frame (yaw in degrees, default 0)
    r dx dy         send a goal relative to the current robot position (map axes)
    p               print robot pose, map info and nav status
    c               cancel the current goal
    h               help
    q               quit
"""

import math
import threading
import time

import rclpy
from action_msgs.msg import GoalStatus
from geometry_msgs.msg import PoseStamped
from nav2_msgs.action import NavigateToPose
from nav_msgs.msg import OccupancyGrid
from rclpy.action import ActionClient
from rclpy.duration import Duration
from rclpy.executors import MultiThreadedExecutor
from rclpy.node import Node
from rclpy.qos import DurabilityPolicy, QoSProfile, ReliabilityPolicy
from rclpy.time import Time
from tf2_ros import Buffer, TransformListener

STATUS_NAMES = {
    GoalStatus.STATUS_SUCCEEDED: "SUCCEEDED",
    GoalStatus.STATUS_CANCELED: "CANCELED",
    GoalStatus.STATUS_ABORTED: "ABORTED",
}

HELP = __doc__.split("Commands:")[1]


class NavTerminal(Node):
    def __init__(self):
        super().__init__("nav_terminal")
        self.declare_parameter("global_frame", "map")
        self.declare_parameter("base_frame", "base_link")
        self.declare_parameter("feedback_period", 2.0)
        self.global_frame = self.get_parameter("global_frame").value
        self.base_frame = self.get_parameter("base_frame").value
        self.feedback_period = float(self.get_parameter("feedback_period").value)

        self.tf_buffer = Buffer()
        self.tf_listener = TransformListener(self.tf_buffer, self)
        self.client = ActionClient(self, NavigateToPose, "/navigate_to_pose")

        map_qos = QoSProfile(
            depth=1,
            reliability=ReliabilityPolicy.RELIABLE,
            durability=DurabilityPolicy.TRANSIENT_LOCAL,
        )
        self.map_info = None
        self.map_stamp = 0.0
        self.create_subscription(OccupancyGrid, "/map", self.on_map, map_qos)

        self.lock = threading.Lock()
        self.goal_handle = None
        self.goal = None
        self.nav_state = "idle"
        self.distance_remaining = None
        self.last_feedback_print = 0.0

    # ---------- state ----------
    def on_map(self, msg):
        self.map_info = msg.info
        self.map_stamp = time.time()

    def robot_pose(self):
        try:
            t = self.tf_buffer.lookup_transform(
                self.global_frame, self.base_frame, Time(),
                timeout=Duration(seconds=0.5),
            )
        except Exception as error:  # noqa: BLE001 - any TF failure
            return None, str(error).splitlines()[0]
        tr = t.transform.translation
        q = t.transform.rotation
        yaw = math.atan2(2.0 * (q.w * q.z + q.x * q.y),
                         1.0 - 2.0 * (q.y * q.y + q.z * q.z))
        return (tr.x, tr.y, yaw), None

    def print_status(self):
        pose, err = self.robot_pose()
        if pose:
            print(f"  robot   x={pose[0]:7.2f}  y={pose[1]:7.2f}  "
                  f"yaw={math.degrees(pose[2]):6.1f} deg  ({self.global_frame})")
        else:
            print(f"  robot   pose unknown: {err}")
        if self.map_info:
            i = self.map_info
            age = time.time() - self.map_stamp
            print(f"  map     {i.width}x{i.height} cells @ {i.resolution:.2f} m, "
                  f"origin ({i.origin.position.x:.2f}, {i.origin.position.y:.2f}), "
                  f"x {i.origin.position.x:.1f}..{i.origin.position.x + i.width * i.resolution:.1f}, "
                  f"y {i.origin.position.y:.1f}..{i.origin.position.y + i.height * i.resolution:.1f}, "
                  f"updated {age:.0f}s ago")
        else:
            print("  map     no /map received yet")
        with self.lock:
            line = f"  nav     {self.nav_state}"
            if self.goal:
                line += f"  goal=({self.goal[0]:.2f}, {self.goal[1]:.2f})"
            if self.distance_remaining is not None and self.nav_state == "driving":
                line += f"  remaining={self.distance_remaining:.2f} m"
        print(line)
        print(f"  server  {'ready' if self.client.server_is_ready() else 'NOT available'}")

    # ---------- goals ----------
    def send_goal(self, x, y, yaw_rad):
        if not self.client.wait_for_server(timeout_sec=3.0):
            print("  Nav2 action server /navigate_to_pose not available "
                  "(is Nav2 up? check: ros2 lifecycle get /bt_navigator)")
            return
        goal = NavigateToPose.Goal()
        goal.pose = PoseStamped()
        goal.pose.header.frame_id = self.global_frame
        goal.pose.header.stamp = self.get_clock().now().to_msg()
        goal.pose.pose.position.x = x
        goal.pose.pose.position.y = y
        goal.pose.pose.orientation.z = math.sin(yaw_rad / 2.0)
        goal.pose.pose.orientation.w = math.cos(yaw_rad / 2.0)

        with self.lock:
            self.goal = (x, y)
            self.nav_state = "sending"
            self.distance_remaining = None
        print(f"  sending goal ({x:.2f}, {y:.2f}, {math.degrees(yaw_rad):.0f} deg)")
        future = self.client.send_goal_async(goal, feedback_callback=self.on_feedback)
        future.add_done_callback(self.on_goal_response)

    def on_goal_response(self, future):
        handle = future.result()
        if handle is None or not handle.accepted:
            with self.lock:
                self.nav_state = "rejected"
            print("\n  [nav] goal REJECTED by Nav2\n> ", end="", flush=True)
            return
        with self.lock:
            self.goal_handle = handle
            self.nav_state = "driving"
        print("\n  [nav] goal accepted\n> ", end="", flush=True)
        handle.get_result_async().add_done_callback(
            lambda f, h=handle: self.on_result(f, h))

    def on_feedback(self, msg):
        fb = msg.feedback
        with self.lock:
            self.distance_remaining = getattr(fb, "distance_remaining", None)
        now = time.time()
        if now - self.last_feedback_print < self.feedback_period:
            return
        self.last_feedback_print = now
        p = fb.current_pose.pose.position
        rem = (f"{self.distance_remaining:.2f} m" if self.distance_remaining is not None
               else "?")
        rec = getattr(fb, "number_of_recoveries", 0)
        print(f"\n  [nav] at ({p.x:.2f}, {p.y:.2f})  remaining {rem}  "
              f"recoveries {rec}\n> ", end="", flush=True)

    def on_result(self, future, handle):
        result = future.result()
        status = result.status if result else None
        name = STATUS_NAMES.get(status, f"status {status}")
        with self.lock:
            if self.goal_handle is handle:
                self.goal_handle = None
                self.nav_state = name.lower()
        print(f"\n  [nav] goal finished: {name}\n> ", end="", flush=True)

    def cancel(self):
        with self.lock:
            handle = self.goal_handle
        if handle is None:
            print("  no active goal")
            return
        handle.cancel_goal_async()
        print("  cancel requested")


def main():
    rclpy.init()
    node = NavTerminal()
    executor = MultiThreadedExecutor()
    executor.add_node(node)
    threading.Thread(target=executor.spin, daemon=True).start()

    print("Nav terminal. Commands:" + HELP)
    time.sleep(1.0)  # let TF and /map arrive
    node.print_status()

    try:
        while rclpy.ok():
            try:
                line = input("> ").strip()
            except EOFError:
                break
            if not line:
                continue
            parts = line.split()
            cmd = parts[0].lower()
            try:
                if cmd in ("q", "quit", "exit"):
                    break
                elif cmd in ("h", "help", "?"):
                    print(HELP)
                elif cmd in ("p", "s", "status"):
                    node.print_status()
                elif cmd in ("c", "cancel", "stop"):
                    node.cancel()
                elif cmd == "r" and len(parts) >= 3:
                    pose, err = node.robot_pose()
                    if not pose:
                        print(f"  robot pose unknown: {err}")
                        continue
                    yaw = math.radians(float(parts[3])) if len(parts) > 3 else pose[2]
                    node.send_goal(pose[0] + float(parts[1]),
                                   pose[1] + float(parts[2]), yaw)
                elif len(parts) >= 2:
                    x, y = float(parts[0]), float(parts[1])
                    yaw = math.radians(float(parts[2])) if len(parts) > 2 else 0.0
                    node.send_goal(x, y, yaw)
                else:
                    print("  unknown command, type h for help")
            except ValueError:
                print("  numbers expected, e.g.  2.0 1.5 90")
    except KeyboardInterrupt:
        pass
    finally:
        if node.goal_handle is not None:
            node.cancel()
            time.sleep(0.5)  # let the cancel request go out
        executor.shutdown()
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
