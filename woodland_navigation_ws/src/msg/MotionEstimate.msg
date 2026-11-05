# Motion-estimation output consumed by visual_odom_adapter.
std_msgs/Header header
# Camera-frame displacement in meters.
float64 dx
float64 dy
float64 dz
# Camera-frame linear velocity in meters per second.
float64 vx
float64 vy
float64 vz
# Start and end sample times in seconds.
float64 t_start
float64 t_end
uint32 inlier_count
bool valid
# Row-major 6x6 covariance matrix.
float64[36] covariance
