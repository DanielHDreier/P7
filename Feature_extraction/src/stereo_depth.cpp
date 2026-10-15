#include "feature_extraction/stereo_depth.hpp"

#include <opencv2/calib3d.hpp>
#include <opencv2/imgproc.hpp>

#include <cmath>
#include <limits>
#include <stdexcept>

namespace feature_extraction {

StereoDepth::StereoDepth(double focalLengthPixels, double baselineMeters)
	: focalLengthPixels_(focalLengthPixels), baselineMeters_(baselineMeters)
{
	if (focalLengthPixels_ <= 0.0 || baselineMeters_ <= 0.0) {
		throw std::invalid_argument(
			"Focal length and baseline must be positive");
	}
}

cv::Mat StereoDepth::computeDepth(
	const cv::Mat& leftRectified,
	const cv::Mat& rightRectified) const
{
	if (leftRectified.empty() || rightRectified.empty()) {
		throw std::invalid_argument("Stereo images must not be empty");
	}
	if (leftRectified.size() != rightRectified.size()) {
		throw std::invalid_argument("Stereo images must have equal dimensions");
	}

	cv::Mat leftGray;
	cv::Mat rightGray;
	if (leftRectified.channels() == 1 && rightRectified.channels() == 1) {
		leftGray = leftRectified;
		rightGray = rightRectified;
	} else if (leftRectified.channels() == 3 && rightRectified.channels() == 3) {
		cv::cvtColor(leftRectified, leftGray, cv::COLOR_BGR2GRAY);
		cv::cvtColor(rightRectified, rightGray, cv::COLOR_BGR2GRAY);
	} else {
		throw std::invalid_argument(
			"Stereo images must both have one or three channels");
	}

	const int minimumDisparity = 0;
	const int numberOfDisparities = 16 * 12;
	const int blockSize = 5;
	const cv::Ptr<cv::StereoSGBM> matcher = cv::StereoSGBM::create(
		minimumDisparity,
		numberOfDisparities,
		blockSize,
		8 * blockSize * blockSize,
		32 * blockSize * blockSize,
		1,
		63,
		10,
		100,
		cv::StereoSGBM::MODE_SGBM_3WAY);

	cv::Mat disparity16;
	matcher->compute(leftGray, rightGray, disparity16);

	cv::Mat disparity;
	disparity16.convertTo(disparity, CV_32F, 1.0 / 16.0);

	cv::Mat depth(
		disparity.size(),
		CV_32F,
		cv::Scalar(std::numeric_limits<float>::quiet_NaN()));
	for (int row = 0; row < disparity.rows; ++row) {
		for (int column = 0; column < disparity.cols; ++column) {
			const float pixelDisparity = disparity.at<float>(row, column);
			if (pixelDisparity > 0.0f) {
				depth.at<float>(row, column) = static_cast<float>(
					focalLengthPixels_ * baselineMeters_ / pixelDisparity);
			}
		}
	}

	return depth;
}

}  // namespace feature_extraction
