# Frame-to-frame visual-odometry motion of base_link, consumed by the ESKF.
# header.stamp is the current camera frame; header.frame_id is base_link.
std_msgs/Header header
# Stamp of the camera frame this increment was matched against. The filter
# only uses delta_rotation when this equals the previous increment's stamp.
builtin_interfaces/Time previous_stamp
# Velocity of the base_link origin, expressed in the current base_link frame (m/s).
float64[3] velocity
# Rotation of the current base_link frame relative to the previous one,
# as a unit quaternion [w, x, y, z].
float64[4] delta_rotation
# PnP RANSAC inliers used for the estimate.
uint32 inlier_count
