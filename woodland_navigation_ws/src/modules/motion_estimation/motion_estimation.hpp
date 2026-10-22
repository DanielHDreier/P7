namespace MotionEstimation
{
    struct FeaturePoint
    {
        double x, y, z;
        double roll, pitch, yaw;
        double Rot[3][3];
        double Trans[3];
        double timestamp;
    };

    struct Features
    {
        FeaturePoint prior;   // Feature data from frame t-1
        FeaturePoint current; // Feature data from frame t
    };

    struct MotionOutput
    {
        // Delta: Translation and Rotation
        double dx, dy, dz;
        double roll, pitch, yaw;
        double t_start, t_end;
    };
    MotionOutput calcMotion(const Features &features) // Function to calc d_motion
    {
        MotionOutput output{};

        output.dx = features.current.x - features.prior.x;
        output.dy = features.current.y - features.prior.y;
        output.dz = features.current.z - features.prior.z;

        output.roll = features.current.roll - features.prior.roll;
        output.pitch = features.current.pitch - features.prior.pitch;
        output.yaw = features.current.yaw - features.prior.yaw;

        output.t_start = features.prior.timestamp;
        output.t_end = features.current.timestamp;

        return output;
    }
}
