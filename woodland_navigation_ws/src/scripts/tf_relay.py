#!/usr/bin/env python3
"""Copy /tf and /tf_static to a private TF namespace (default /slam/tf...).

slam_toolbox 2.4.1 always publishes map -> odom, even with scan matching off
and transform_publish_period 0, and it fought the identity map -> odom that
online_navigation_rviz.launch.py pins when slam_correction is false. The
launch file remaps slam_toolbox's /tf and /tf_static to /slam/tf and
/slam/tf_static: this relay feeds it the real tree there (odom -> base_link,
sensor frames) while whatever slam_toolbox publishes stays off the real /tf.
"""
import rclpy
from rclpy.node import Node
from rclpy.qos import DurabilityPolicy, HistoryPolicy, QoSProfile, ReliabilityPolicy
from tf2_msgs.msg import TFMessage


class TfRelay(Node):
    def __init__(self):
        super().__init__("tf_relay")
        prefix = self.declare_parameter("prefix", "/slam").value.rstrip("/")
        # Frames whose parent link is never forwarded (slam_toolbox's own output).
        self.blocked = {("map", "odom")}

        dynamic_qos = QoSProfile(depth=100, history=HistoryPolicy.KEEP_LAST,
                                 reliability=ReliabilityPolicy.RELIABLE)
        static_qos = QoSProfile(depth=100, history=HistoryPolicy.KEEP_LAST,
                                reliability=ReliabilityPolicy.RELIABLE,
                                durability=DurabilityPolicy.TRANSIENT_LOCAL)
        self.tf_pub = self.create_publisher(TFMessage, prefix + "/tf", dynamic_qos)
        self.static_pub = self.create_publisher(TFMessage, prefix + "/tf_static", static_qos)
        self.static_transforms = {}
        self.create_subscription(TFMessage, "/tf", self.on_tf, dynamic_qos)
        self.create_subscription(TFMessage, "/tf_static", self.on_static, static_qos)

    def keep(self, transform):
        return (transform.header.frame_id.lstrip("/"),
                transform.child_frame_id.lstrip("/")) not in self.blocked

    def on_tf(self, message):
        transforms = [t for t in message.transforms if self.keep(t)]
        if transforms:
            self.tf_pub.publish(TFMessage(transforms=transforms))

    def on_static(self, message):
        # Static publishers latch one message each; re-latch the union so a late
        # subscriber gets every static frame, not just the last publisher's.
        for t in message.transforms:
            if self.keep(t):
                self.static_transforms[t.child_frame_id] = t
        self.static_pub.publish(TFMessage(transforms=list(self.static_transforms.values())))


def main():
    rclpy.init()
    node = TfRelay()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
