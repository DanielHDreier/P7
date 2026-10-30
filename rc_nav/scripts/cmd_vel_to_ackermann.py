#!/usr/bin/env python3
"""Converts Nav2 Twist (v, omega) into Ackermann (speed, steering angle).

    steering = atan(wheelbase * omega / v)

Publishes ackermann_msgs/AckermannDriveStamped on /ackermann_cmd.
Write your own tiny node (VESC / Arduino serial / PWM / micro-ROS) that subscribes to
/ackermann_cmd and drives the motor + steering servo. That node is the ONLY
hardware-specific piece in the whole stack.
"""
import math
import rclpy
from rclpy.node import Node
from geometry_msgs.msg import Twist
from ackermann_msgs.msg import AckermannDriveStamped


class CmdVelToAckermann(Node):
    def __init__(self):
        super().__init__('cmd_vel_to_ackermann')
        self.L = self.declare_parameter('wheelbase', 0.32).value
        self.max_steer = self.declare_parameter('max_steer', 0.5).value
        self.max_speed = self.declare_parameter('max_speed', 1.5).value
        self.min_speed = self.declare_parameter('min_speed_for_steering', 0.05).value
        self.timeout = self.declare_parameter('cmd_timeout', 0.5).value
        self.pub = self.create_publisher(AckermannDriveStamped, '/ackermann_cmd', 10)
        self.create_subscription(Twist, '/cmd_vel', self.cb, 10)
        self.last = self.get_clock().now()
        self.create_timer(0.1, self.watchdog)

    def cb(self, msg: Twist):
        self.last = self.get_clock().now()
        v = max(-self.max_speed, min(self.max_speed, msg.linear.x))
        if abs(v) < self.min_speed:
            steer = 0.0                      # a car can't turn while stationary
        else:
            steer = math.atan(self.L * msg.angular.z / v)
        steer = max(-self.max_steer, min(self.max_steer, steer))
        self.send(v, steer)

    def watchdog(self):  # safety: stop if Nav2 goes quiet
        if (self.get_clock().now() - self.last).nanoseconds * 1e-9 > self.timeout:
            self.send(0.0, 0.0)

    def send(self, v, steer):
        out = AckermannDriveStamped()
        out.header.stamp = self.get_clock().now().to_msg()
        out.header.frame_id = 'base_link'
        out.drive.speed = float(v)
        out.drive.steering_angle = float(steer)
        self.pub.publish(out)


def main():
    rclpy.init()
    rclpy.spin(CmdVelToAckermann())


if __name__ == '__main__':
    main()
