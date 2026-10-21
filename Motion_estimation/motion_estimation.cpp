#include <iostream>
#include <vector>

using namespace std;

bool fs = true;

struct FeaturePoint
{
    double x;
    double y;
    double z;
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
    double timestamp;
};

int main()
{

    return 0;
}