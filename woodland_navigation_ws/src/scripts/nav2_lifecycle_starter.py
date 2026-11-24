#!/usr/bin/env python3
"""Robust replacement for Nav2's lifecycle_manager autostart on Foxy.

On Foxy + FastDDS the first lifecycle service request sent to a freshly
started node is sometimes dropped (discovery race). The stock
lifecycle_manager waits on that request forever, so the costmaps and Nav2
never activate and the whole launch has to be restarted.

This node does the same bringup (configure all, then activate all) but every
service call has a timeout, the real node state is re-read after each attempt,
and lost requests are simply retried.
"""

import sys

import rclpy
from lifecycle_msgs.msg import State, Transition
from lifecycle_msgs.srv import ChangeState, GetState
from rclpy.node import Node

DEFAULT_NODES = [
    "controller_server",
    "planner_server",
    "recoveries_server",
    "bt_navigator",
    "waypoint_follower",
]

TRANSITION_TARGET = {
    Transition.TRANSITION_CONFIGURE: State.PRIMARY_STATE_INACTIVE,
    Transition.TRANSITION_ACTIVATE: State.PRIMARY_STATE_ACTIVE,
}
TRANSITION_NAME = {
    Transition.TRANSITION_CONFIGURE: "configure",
    Transition.TRANSITION_ACTIVATE: "activate",
}


class Nav2LifecycleStarter(Node):
    def __init__(self):
        super().__init__("nav2_lifecycle_starter")
        self.declare_parameter("node_names", DEFAULT_NODES)
        self.declare_parameter("service_timeout", 5.0)
        self.declare_parameter("transition_timeout", 20.0)
        self.declare_parameter("max_attempts", 0)  # 0 = retry forever
        self.node_names = list(self.get_parameter("node_names").value)
        self.service_timeout = float(self.get_parameter("service_timeout").value)
        self.transition_timeout = float(self.get_parameter("transition_timeout").value)
        self.max_attempts = int(self.get_parameter("max_attempts").value)
        self.get_clients = {}
        self.change_clients = {}
        for name in self.node_names:
            self.get_clients[name] = self.create_client(GetState, f"{name}/get_state")
            self.change_clients[name] = self.create_client(
                ChangeState, f"{name}/change_state"
            )

    def _call(self, client, request, timeout):
        future = client.call_async(request)
        rclpy.spin_until_future_complete(self, future, timeout_sec=timeout)
        if future.done() and future.exception() is None:
            return future.result()
        future.cancel()
        return None

    def get_state(self, name):
        client = self.get_clients[name]
        if not client.wait_for_service(timeout_sec=self.service_timeout):
            return None
        result = self._call(client, GetState.Request(), self.service_timeout)
        return None if result is None else result.current_state.id

    def wait_for_stable_state(self, name, timeout):
        """Read the state, waiting while the node is in a transition state."""
        deadline = self.get_clock().now().nanoseconds + int(timeout * 1e9)
        while rclpy.ok():
            state = self.get_state(name)
            if state is not None and state < 10:  # primary states are 0..4
                return state
            if self.get_clock().now().nanoseconds > deadline:
                return state
            rclpy.spin_once(self, timeout_sec=0.2)
        return None

    def transition(self, name, transition_id):
        target = TRANSITION_TARGET[transition_id]
        label = TRANSITION_NAME[transition_id]
        attempt = 0
        while rclpy.ok():
            attempt += 1
            state = self.wait_for_stable_state(name, self.service_timeout)
            if state == target or (
                target == State.PRIMARY_STATE_INACTIVE
                and state == State.PRIMARY_STATE_ACTIVE
            ):
                return True
            if state is None:
                self.get_logger().warn(
                    f"{name}: busy or not reachable (attempt {attempt}), retrying. "
                    "If this repeats while activating, the costmap is usually "
                    "waiting for TF (odom/map -> base_link)"
                )
            else:
                self.get_logger().info(f"{name}: {label} (attempt {attempt})")
                request = ChangeState.Request()
                request.transition.id = transition_id
                result = self._call(
                    self.change_clients[name], request, self.transition_timeout
                )
                if result is None:
                    self.get_logger().warn(
                        f"{name}: no reply to {label} within "
                        f"{self.transition_timeout:.0f}s, re-checking state"
                    )
                elif not result.success:
                    self.get_logger().error(f"{name}: {label} was rejected")
                    if state == State.PRIMARY_STATE_UNCONFIGURED or \
                            state == State.PRIMARY_STATE_INACTIVE:
                        # Let the node settle before trying again.
                        rclpy.spin_once(self, timeout_sec=2.0)
            if self.max_attempts and attempt >= self.max_attempts:
                return False
        return False

    def run(self):
        self.get_logger().info(f"Bringing up: {', '.join(self.node_names)}")
        for transition_id in (
            Transition.TRANSITION_CONFIGURE,
            Transition.TRANSITION_ACTIVATE,
        ):
            for name in self.node_names:
                if not self.transition(name, transition_id):
                    self.get_logger().error(
                        f"{name}: failed to {TRANSITION_NAME[transition_id]}"
                    )
                    return False
        self.get_logger().info("All Nav2 nodes are active")
        return True


def main():
    rclpy.init()
    node = Nav2LifecycleStarter()
    try:
        ok = node.run()
    except KeyboardInterrupt:
        ok = True
    node.destroy_node()
    try:
        rclpy.shutdown()
    except Exception:
        pass
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
