#!/usr/bin/env python3

import math
import time

import numpy as np
import rclpy
from nav_msgs.msg import OccupancyGrid
from rclpy.node import Node
from rclpy.qos import (
    DurabilityPolicy,
    QoSProfile,
    ReliabilityPolicy,
    qos_profile_sensor_data,
)
from sensor_msgs.msg import CameraInfo, Image, PointCloud2, PointField
from tf2_ros import Buffer, TransformException, TransformListener


class DepthOccupancyGrid(Node):
    def __init__(self):
        super().__init__("depth_occupancy_grid")
        self.declare_parameter("depth_topic", "/depth/image_rect_raw")
        self.declare_parameter("camera_info_topic", "/depth/camera_info")
        self.declare_parameter("grid_topic", "/depth_occupancy_grid")
        self.declare_parameter("target_frame", "base_link")
        self.declare_parameter("resolution", 0.05)
        self.declare_parameter("width", 8.0)
        self.declare_parameter("height", 8.0)
        self.declare_parameter("min_range", 0.35)
        self.declare_parameter("max_range", 8.0)
        self.declare_parameter("min_obstacle_height", 0.10)
        self.declare_parameter("max_obstacle_height", 1.8)
        self.declare_parameter("pixel_stride", 6)

        self.target_frame = self.get_parameter("target_frame").value
        self.resolution = float(self.get_parameter("resolution").value)
        self.width = int(round(
            float(self.get_parameter("width").value) / self.resolution
        ))
        self.height = int(round(
            float(self.get_parameter("height").value) / self.resolution
        ))
        self.min_range = float(self.get_parameter("min_range").value)
        self.max_range = float(self.get_parameter("max_range").value)
        self.min_obstacle_height = float(
            self.get_parameter("min_obstacle_height").value
        )
        self.max_obstacle_height = float(
            self.get_parameter("max_obstacle_height").value
        )
        self.pixel_stride = max(1, int(self.get_parameter("pixel_stride").value))
        self.camera_info = None
        self.camera_info_logged = False
        self.depth_logged = False
        self.last_grid_status_time = time.monotonic() - 5.0

        self.tf_buffer = Buffer()
        self.tf_listener = TransformListener(self.tf_buffer, self)
        map_qos = QoSProfile(
            depth=1,
            reliability=ReliabilityPolicy.RELIABLE,
            durability=DurabilityPolicy.TRANSIENT_LOCAL,
        )
        self.grid_publisher = self.create_publisher(
            OccupancyGrid, self.get_parameter("grid_topic").value, map_qos
        )
        self.declare_parameter("obstacle_cloud_topic", "/depth_obstacles")
        self.declare_parameter("free_cloud_topic", "/depth_free")
        self.declare_parameter("min_free_height", -0.5)
        self.min_free_height = float(self.get_parameter("min_free_height").value)
        self.obstacle_cloud_publisher = self.create_publisher(
            PointCloud2, self.get_parameter("obstacle_cloud_topic").value, 1
        )
        self.free_cloud_publisher = self.create_publisher(
            PointCloud2, self.get_parameter("free_cloud_topic").value, 1
        )
        # Best-effort like depthimage_to_laserscan: a reliable subscription to
        # 3.7 MB depth frames makes DDS retransmit fragments and can stall.
        self.create_subscription(
            CameraInfo,
            self.get_parameter("camera_info_topic").value,
            self.camera_info_callback,
            qos_profile_sensor_data,
        )
        self.create_subscription(
            Image,
            self.get_parameter("depth_topic").value,
            self.depth_callback,
            qos_profile_sensor_data,
        )

    def camera_info_callback(self, message):
        self.camera_info = message
        if not self.camera_info_logged:
            self.get_logger().info(
                f"Received CameraInfo {message.width}x{message.height} "
                f"in {message.header.frame_id}"
            )
            self.camera_info_logged = True

    @staticmethod
    def transform_points(x, y, z, transform):
        q = transform.rotation
        tx, ty, tz = transform.translation.x, transform.translation.y, transform.translation.z
        # Rotate the point arrays with the quaternion before applying translation.
        qx, qy, qz, qw = q.x, q.y, q.z, q.w
        xx = (1.0 - 2.0 * (qy * qy + qz * qz)) * x
        xx += 2.0 * (qx * qy - qz * qw) * y
        xx += 2.0 * (qx * qz + qy * qw) * z + tx
        yy = 2.0 * (qx * qy + qz * qw) * x
        yy += (1.0 - 2.0 * (qx * qx + qz * qz)) * y
        yy += 2.0 * (qy * qz - qx * qw) * z + ty
        zz = 2.0 * (qx * qz - qy * qw) * x
        zz += 2.0 * (qy * qz + qx * qw) * y
        zz += (1.0 - 2.0 * (qx * qx + qy * qy)) * z + tz
        return xx, yy, zz

    def depth_callback(self, message):
        if self.camera_info is None:
            self.get_logger().warning(
                "Waiting for CameraInfo before processing depth images",
                throttle_duration_sec=5.0,
            )
            return
        if not self.depth_logged:
            self.get_logger().info(
                f"Received depth image {message.width}x{message.height}, "
                f"encoding {message.encoding}, frame {message.header.frame_id}"
            )
            self.depth_logged = True
        if message.encoding not in ("32FC1", "16UC1"):
            self.get_logger().error(
                f"Unsupported depth encoding {message.encoding!r}; expected 32FC1 or 16UC1"
            )
            return
        item_size = 4 if message.encoding == "32FC1" else 2
        if (
            message.height == 0
            or message.width == 0
            or message.step < message.width * item_size
            or len(message.data) < message.step * message.height
        ):
            self.get_logger().error("Depth image has invalid dimensions or data length")
            return
        if (
            self.camera_info.width != message.width
            or self.camera_info.height != message.height
        ):
            self.get_logger().error(
                "Depth image dimensions do not match CameraInfo calibration"
            )
            return

        try:
            transform = self.tf_buffer.lookup_transform(
                self.target_frame, message.header.frame_id, message.header.stamp
            ).transform
        except TransformException as exc:
            self.get_logger().warning(
                f"Cannot transform depth points into {self.target_frame}: {exc}",
                throttle_duration_sec=5.0,
            )
            return

        dtype = np.dtype(">f4" if message.is_bigendian else "<f4")
        if message.encoding == "16UC1":
            dtype = np.dtype(">u2" if message.is_bigendian else "<u2")
        raw_depth = np.ndarray(
            shape=(message.height, message.width),
            dtype=dtype,
            buffer=message.data,
            strides=(message.step, dtype.itemsize),
        )
        depths = raw_depth[::self.pixel_stride, ::self.pixel_stride].astype(
            np.float32, copy=False
        )
        if message.encoding == "16UC1":
            depths = depths * 0.001

        info = self.camera_info
        fx, fy = float(info.k[0]), float(info.k[4])
        if fx <= 0.0 or fy <= 0.0:
            self.get_logger().error("CameraInfo contains invalid focal lengths")
            return
        rows = np.arange(0, message.height, self.pixel_stride, dtype=np.float32)
        cols = np.arange(0, message.width, self.pixel_stride, dtype=np.float32)
        u, v = np.meshgrid(cols, rows)

        valid = (
            np.isfinite(depths)
            & (depths >= self.min_range)
            & (depths <= self.max_range)
        )
        z_camera = depths[valid]
        x_camera = (u[valid] - info.k[2]) * z_camera / fx
        y_camera = (v[valid] - info.k[5]) * z_camera / fy
        x, y, z = self.transform_points(
            x_camera, y_camera, z_camera, transform
        )
        self.publish_grid(message, transform.translation, x, y, z)

    def make_cloud(self, stamp, x, y, z):
        points = np.stack((x, y, z), axis=1).astype(np.float32)
        message = PointCloud2()
        message.header.stamp = stamp
        message.header.frame_id = self.target_frame
        message.height = 1
        message.width = points.shape[0]
        message.fields = [
            PointField(name=n, offset=4 * i, datatype=PointField.FLOAT32, count=1)
            for i, n in enumerate("xyz")
        ]
        message.is_bigendian = False
        message.point_step = 12
        message.row_step = 12 * points.shape[0]
        message.is_dense = True
        message.data = points.tobytes()
        return message

    def publish_clouds(self, stamp, x, y, z):
        """Obstacles mark+clear in Nav2; ground points only clear."""
        inside = (
            (np.abs(x) < 0.5 * self.width * self.resolution)
            & (np.abs(y) < 0.5 * self.height * self.resolution)
        )
        obstacles = (
            inside
            & (z >= self.min_obstacle_height)
            & (z <= self.max_obstacle_height)
        )
        ground = inside & (z >= self.min_free_height) & (z < self.min_obstacle_height)
        self.obstacle_cloud_publisher.publish(
            self.make_cloud(stamp, x[obstacles], y[obstacles], z[obstacles])
        )
        self.free_cloud_publisher.publish(
            self.make_cloud(stamp, x[ground], y[ground], z[ground])
        )

    def publish_grid(self, image, camera_origin, x, y, z):
        self.publish_clouds(image.header.stamp, x, y, z)
        origin_x = -0.5 * self.width * self.resolution
        origin_y = -0.5 * self.height * self.resolution
        origin_grid_x = math.floor((camera_origin.x - origin_x) / self.resolution)
        origin_grid_y = math.floor((camera_origin.y - origin_y) / self.resolution)

        inside_origin = (
            0 <= origin_grid_x < self.width and 0 <= origin_grid_y < self.height
        )
        if not inside_origin:
            self.get_logger().warning(
                "Camera origin is outside the occupancy grid; cannot ray-trace",
                throttle_duration_sec=5.0,
            )
            return

        dx = x - camera_origin.x
        dy = y - camera_origin.y
        endpoint_inside = (
            (x >= origin_x)
            & (x < origin_x + self.width * self.resolution)
            & (y >= origin_y)
            & (y < origin_y + self.height * self.resolution)
        )
        obstacle_points = (
            endpoint_inside
            & (z >= self.min_obstacle_height)
            & (z <= self.max_obstacle_height)
        )

        # Clip each ray to the grid edge while retaining only in-grid endpoints
        # as potential obstacle cells.
        t_exit = np.ones_like(dx)
        for delta, start, lower, upper in (
            (dx, camera_origin.x, origin_x, origin_x + self.width * self.resolution),
            (dy, camera_origin.y, origin_y, origin_y + self.height * self.resolution),
        ):
            positive = delta > 0.0
            negative = delta < 0.0
            t_exit = np.minimum(
                t_exit,
                np.where(positive, (upper - start) / np.where(positive, delta, 1.0), 1.0),
            )
            t_exit = np.minimum(
                t_exit,
                np.where(negative, (lower - start) / np.where(negative, delta, 1.0), 1.0),
            )
        clipped_x = camera_origin.x + dx * t_exit
        clipped_y = camera_origin.y + dy * t_exit

        grid = np.full((self.height, self.width), -1, dtype=np.int8)
        steps = np.ceil(
            np.maximum(np.abs(clipped_x - camera_origin.x),
                       np.abs(clipped_y - camera_origin.y)) / self.resolution
        ).astype(np.int32)
        max_steps = int(steps.max(initial=0))
        for step in range(1, max_steps + 1):
            active = steps >= step
            if not np.any(active):
                continue
            fraction = step / np.maximum(steps[active], 1)
            cells_x = np.floor(
                (camera_origin.x + (clipped_x[active] - camera_origin.x) * fraction
                 - origin_x) / self.resolution
            ).astype(np.int32)
            cells_y = np.floor(
                (camera_origin.y + (clipped_y[active] - camera_origin.y) * fraction
                 - origin_y) / self.resolution
            ).astype(np.int32)
            in_grid = (
                (cells_x >= 0) & (cells_x < self.width)
                & (cells_y >= 0) & (cells_y < self.height)
            )
            grid[cells_y[in_grid], cells_x[in_grid]] = 0

        obstacle_x = np.floor((x[obstacle_points] - origin_x) / self.resolution).astype(
            np.int32
        )
        obstacle_y = np.floor((y[obstacle_points] - origin_y) / self.resolution).astype(
            np.int32
        )
        grid[obstacle_y, obstacle_x] = 100

        message = OccupancyGrid()
        message.header.stamp = image.header.stamp
        message.header.frame_id = self.target_frame
        message.info.resolution = self.resolution
        message.info.width = self.width
        message.info.height = self.height
        message.info.origin.position.x = origin_x
        message.info.origin.position.y = origin_y
        message.info.origin.orientation.w = 1.0
        message.data = grid.reshape(-1).tolist()
        self.grid_publisher.publish(message)
        now = time.monotonic()
        if now - self.last_grid_status_time >= 5.0:
            occupied = int(np.count_nonzero(grid == 100))
            free = int(np.count_nonzero(grid == 0))
            unknown = int(np.count_nonzero(grid == -1))
            self.get_logger().info(
                f"Published {self.width}x{self.height} depth grid: "
                f"{occupied} occupied, {free} free, {unknown} unknown cells"
            )
            self.last_grid_status_time = now


def main(args=None):
    rclpy.init(args=args)
    node = DepthOccupancyGrid()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
