#!/usr/bin/env python3
"""Persistent occupancy map built on the Kalman odometry (no SLAM).

Takes the ray-traced local grid from depth_occupancy_grid.py (base_link frame,
0 = free, 100 = occupied, -1 = unknown), places it in the map frame with TF
(map -> odom -> base_link, i.e. the kalman_fusion pose) and fuses it into a
fixed log-odds grid. The result is published as /map so Nav2's static layer
turns it into costs and RViz shows it like the SLAM map.
"""

import array
import math

import numpy as np
import rclpy
from nav_msgs.msg import OccupancyGrid
from rclpy.duration import Duration
from rclpy.node import Node
from rclpy.qos import DurabilityPolicy, QoSProfile, ReliabilityPolicy
from rclpy.time import Time
from tf2_ros import Buffer, TransformException, TransformListener


class OdomOccupancyMap(Node):
    def __init__(self):
        super().__init__("odom_occupancy_map")
        self.declare_parameter("local_grid_topic", "/depth_occupancy_grid")
        self.declare_parameter("map_topic", "/map")
        self.declare_parameter("map_frame", "map")
        self.declare_parameter("resolution", 0.05)
        # Map is a fixed square centred on the start pose (map == odom origin).
        self.declare_parameter("size", 60.0)
        self.declare_parameter("update_rate", 5.0)      # local grids fused per second
        self.declare_parameter("publish_rate", 1.0)     # /map publications per second
        self.declare_parameter("hit_log_odds", 0.85)
        self.declare_parameter("miss_log_odds", -0.4)
        self.declare_parameter("min_log_odds", -2.0)
        self.declare_parameter("max_log_odds", 3.5)
        self.declare_parameter("occupied_threshold", 0.65)   # probability
        self.declare_parameter("free_threshold", 0.35)

        get = lambda name: self.get_parameter(name).value
        self.map_frame = get("map_frame")
        self.resolution = float(get("resolution"))
        self.cells = int(round(float(get("size")) / self.resolution))
        self.origin = -0.5 * self.cells * self.resolution
        self.update_period = 1.0 / max(float(get("update_rate")), 0.1)
        self.hit = float(get("hit_log_odds"))
        self.miss = float(get("miss_log_odds"))
        self.min_lo = float(get("min_log_odds"))
        self.max_lo = float(get("max_log_odds"))
        to_lo = lambda p: math.log(p / (1.0 - p))
        self.occupied_lo = to_lo(float(get("occupied_threshold")))
        self.free_lo = to_lo(float(get("free_threshold")))

        self.log_odds = np.zeros((self.cells, self.cells), dtype=np.float32)
        self.observed = np.zeros((self.cells, self.cells), dtype=bool)
        self.last_update = None
        self.local_cache = None   # (width, height, resolution, origin) -> cell centres
        self.fused = 0

        self.tf_buffer = Buffer()
        self.tf_listener = TransformListener(self.tf_buffer, self)

        map_qos = QoSProfile(
            depth=1,
            reliability=ReliabilityPolicy.RELIABLE,
            durability=DurabilityPolicy.TRANSIENT_LOCAL,
        )
        self.map_publisher = self.create_publisher(OccupancyGrid, get("map_topic"), map_qos)
        self.create_subscription(
            OccupancyGrid, get("local_grid_topic"), self.local_grid_callback,
            QoSProfile(depth=1, reliability=ReliabilityPolicy.RELIABLE),
        )
        self.create_timer(1.0 / max(float(get("publish_rate")), 0.1), self.publish_map)
        self.get_logger().info(
            f"Building {self.cells}x{self.cells} map ({self.cells * self.resolution:.0f} m) "
            f"in '{self.map_frame}' from {get('local_grid_topic')}"
        )

    def local_cell_centres(self, info):
        key = (info.width, info.height, info.resolution,
               info.origin.position.x, info.origin.position.y)
        if self.local_cache is None or self.local_cache[0] != key:
            cols = info.origin.position.x + (np.arange(info.width) + 0.5) * info.resolution
            rows = info.origin.position.y + (np.arange(info.height) + 0.5) * info.resolution
            xs, ys = np.meshgrid(cols.astype(np.float32), rows.astype(np.float32))
            self.local_cache = (key, xs.reshape(-1), ys.reshape(-1))
        return self.local_cache[1], self.local_cache[2]

    def lookup_pose(self, frame, stamp):
        try:
            return self.tf_buffer.lookup_transform(self.map_frame, frame, Time.from_msg(stamp))
        except TransformException:
            pass
        try:
            # Depth stamp newer than the last odometry TF: use the latest pose.
            return self.tf_buffer.lookup_transform(self.map_frame, frame, Time())
        except TransformException as exc:
            self.get_logger().warning(
                f"No transform {self.map_frame} <- {frame}: {exc}", throttle_duration_sec=5.0)
            return None

    def local_grid_callback(self, message):
        now = self.get_clock().now()
        if self.last_update is not None and \
                now - self.last_update < Duration(seconds=self.update_period):
            return
        transform = self.lookup_pose(message.header.frame_id, message.header.stamp)
        if transform is None:
            return
        self.last_update = now

        local = np.frombuffer(message.data, dtype=np.int8) \
            if isinstance(message.data, (bytes, array.array)) \
            else np.asarray(message.data, dtype=np.int8)
        known = local >= 0
        if not np.any(known):
            return
        lx, ly = self.local_cell_centres(message.info)
        lx, ly, values = lx[known], ly[known], local[known]

        t = transform.transform
        q = t.rotation
        yaw = math.atan2(2.0 * (q.w * q.z + q.x * q.y), 1.0 - 2.0 * (q.y * q.y + q.z * q.z))
        c, s = math.cos(yaw), math.sin(yaw)
        mx = t.translation.x + c * lx - s * ly
        my = t.translation.y + s * lx + c * ly

        ix = np.floor((mx - self.origin) / self.resolution).astype(np.int32)
        iy = np.floor((my - self.origin) / self.resolution).astype(np.int32)
        inside = (ix >= 0) & (ix < self.cells) & (iy >= 0) & (iy < self.cells)
        if not np.all(inside):
            self.get_logger().warning(
                "Robot is near the edge of the odometry map; outside cells are dropped",
                throttle_duration_sec=10.0)
        ix, iy, values = ix[inside], iy[inside], values[inside]

        # Several local cells can land in one map cell after rotation: an
        # occupied observation wins over free so thin trunks are not erased.
        flat = iy * self.cells + ix
        occupied_cells = np.unique(flat[values >= 50])
        free_cells = np.setdiff1d(np.unique(flat[values < 50]), occupied_cells,
                                  assume_unique=True)
        lo = self.log_odds.reshape(-1)
        lo[free_cells] += self.miss
        lo[occupied_cells] += self.hit
        np.clip(lo, self.min_lo, self.max_lo, out=lo)
        seen = self.observed.reshape(-1)
        seen[free_cells] = True
        seen[occupied_cells] = True
        self.fused += 1

    def publish_map(self):
        grid = np.full(self.log_odds.shape, -1, dtype=np.int8)
        grid[self.observed & (self.log_odds <= self.free_lo)] = 0
        grid[self.observed & (self.log_odds >= self.occupied_lo)] = 100
        between = self.observed & (self.log_odds > self.free_lo) & (self.log_odds < self.occupied_lo)
        # Partially confirmed cells: scale to 1..99 so they show and cost a little.
        probability = 1.0 / (1.0 + np.exp(-self.log_odds[between]))
        grid[between] = np.clip(probability * 100.0, 1, 99).astype(np.int8)

        message = OccupancyGrid()
        message.header.stamp = self.get_clock().now().to_msg()
        message.header.frame_id = self.map_frame
        message.info.map_load_time = message.header.stamp
        message.info.resolution = self.resolution
        message.info.width = self.cells
        message.info.height = self.cells
        message.info.origin.position.x = self.origin
        message.info.origin.position.y = self.origin
        message.info.origin.orientation.w = 1.0
        message.data = array.array("b", grid.tobytes())
        self.map_publisher.publish(message)
        self.get_logger().info(
            f"Map: {int(np.count_nonzero(grid == 100))} occupied, "
            f"{int(np.count_nonzero(grid == 0))} free cells ({self.fused} grids fused)",
            throttle_duration_sec=10.0)


def main(args=None):
    rclpy.init(args=args)
    node = OdomOccupancyMap()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
