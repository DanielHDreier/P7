namespace MotionEstimation
{
    struct FeaturePoint
    {
        double x;
        double y;
        double z;
        double timestamp;
    };

    struct Features
    {
        FeaturePoint current;
        FeaturePoint prior;
    };

    struct MotionOutput
    {
        // Delta: Translation and Rotation
        double dx, dy, dz;
        double vx, vy, vz;
        double t_start, t_end;
    };
    MotionOutput calcMotion(const Features &features) // Function to calc d_motion
    {
        MotionOutput output{};

        output.dx = features.current.x - features.prior.x;
        output.dy = features.current.y - features.prior.y;
        output.dz = features.current.z - features.prior.z;

        output.vx = (features.current.x - features.prior.x) / (features.current.timestamp - features.prior.timestamp);
        output.vy = (features.current.y - features.prior.y) / (features.current.timestamp - features.prior.timestamp);
        output.vz = (features.current.z - features.prior.z) / (features.current.timestamp - features.prior.timestamp);

        output.t_start = features.prior.timestamp;
        output.t_end = features.current.timestamp;

        return output;
    }
}
