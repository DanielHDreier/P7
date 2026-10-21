#pragma once

#include <opencv2/core.hpp>

namespace feature_extraction {

class StereoDepth {
public:
	StereoDepth(double focalLengthPixels, double baselineMeters);

	// Input images must already be rectified.
	// Invalid or non-positive disparity produces NaN depth.
	cv::Mat computeDepth(
		const cv::Mat& leftRectified,
		const cv::Mat& rightRectified) const;

private:
	double focalLengthPixels_;
	double baselineMeters_;
};

}  // namespace feature_extraction
