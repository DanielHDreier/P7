#pragma once
#include <opencv2/opencv.hpp>

namespace feature_extraction
{

	class StereoDepth
	{
	public:
		StereoDepth(string resolution)
		{
			if (resolution == "2K")
			{
				left = {fx = 1401.03, fy = 1401.03, cx = 1174.23, cy = 551.902, k1 = -0.174096, k2 = 0.0268796, p1 = 0, p2 = 0, k3 = 0};
				right = {fx = 1398.72, fy = 1398.72, cx = 1138.87, cy = 579.026, k1 = -0.174364, k2 = 0.0280423, p1 = 0, p2 = 0, k3 = 0};
			}
			else if (resolution == "FHD")
			{
				left = {fx = 1401.03, fy = 1401.03, cx = 1030.23, cy = 470.902, k1 = -0.174096, k2 = 0.0268796, p1 = 0, p2 = 0, k3 = 0};
				right = {fx = 1398.72, fy = 1398.72, cx = 994.87, cy = 498.026, k1 = -0.174364, k2 = 0.0280423, p1 = 0, p2 = 0, k3 = 0};
			}
			else if (resolution == "HD")
			{
				left = {fx = 700.515, fy = 700.515, cx = 673.615, cy = 323.951, k1 = -0.174096, k2 = 0.0268796, p1 = 0, p2 = 0, k3 = 0};
				right = {fx = 699.36, fy = 699.36, cx = 655.935, cy = 337.513, k1 = -0.174364, k2 = 0.0280423, p1 = 0, p2 = 0, k3 = 0};
			}
			else if (resolution == "VGA")
			{
				left = {fx = 350.2575, fy = 350.2575, cx = 352.3075, cy = 169.4755, k1 = -0.174096, k2 = 0.0268796, p1 = 0, p2 = 0, k3 = 0};
				right = {fx = 1398.72, fy = 1398.72, cx = 994.87, cy = 498.026, k1 = -0.174364, k2 = 0.0280423, p1 = 0, p2 = 0, k3 = 0};
			}
			else
			{
				throw std::invalid_argument("Valid resolution: 2K, FHD, HD or VGA");
			}

			const double baselineMeters = 0.12; // Baseline(camera1 to camera2) in meters

			Z = (focalLength * baselineMeters) / disparity;
		}

		// Input images must already be rectified.
		// Invalid or non-positive disparity produces NaN depth.
		cv::Mat computeDepth(
			const cv::Mat &leftRectified,
			const cv::Mat &rightRectified) const;

	private:
		const double focalLength = 2.8;		// Focal length in mm
		const double baselineMeters = 0.12; // Baseline in meters
	};

} // namespace feature_extraction
