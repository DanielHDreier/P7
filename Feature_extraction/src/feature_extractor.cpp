#include "feature_extraction/feature_extractor.hpp"

#include <opencv2/features2d.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <stdexcept>
#include <string>

namespace feature_extraction {

FeatureExtractor::FeatureExtractor(int maximumFeatures)
	: maximumFeatures_(maximumFeatures)
{
	if (maximumFeatures_ <= 0) {
		throw std::invalid_argument("Maximum feature count must be positive");
	}
}

FeatureResult FeatureExtractor::process(
	const cv::Mat& image,
	const cv::Mat& depth) const
{
	if (image.empty()) {
		throw std::invalid_argument("Cannot extract features from an empty image");
	}
	if (!depth.empty() && depth.size() != image.size()) {
		throw std::invalid_argument("Depth image dimensions must match input image");
	}

	cv::Mat grayscale;
	if (image.channels() == 1) {
		grayscale = image;
	} else if (image.channels() == 3) {
		cv::cvtColor(image, grayscale, cv::COLOR_BGR2GRAY);
	} else {
		throw std::invalid_argument("Input image must have one or three channels");
	}

	const cv::Ptr<cv::SIFT> sift = cv::SIFT::create(maximumFeatures_);
	FeatureResult result;
	sift->detectAndCompute(grayscale, cv::noArray(), result.features, result.descriptors);
	cv::drawKeypoints(
		image,
		result.features,
		result.annotated_image,
		cv::Scalar(0, 255, 0),
		cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);

	if (!depth.empty()) {
		for (const cv::KeyPoint& keypoint : result.features) {
			const int x = std::clamp(
				static_cast<int>(keypoint.pt.x), 0, depth.cols - 1);
			const int y = std::clamp(
				static_cast<int>(keypoint.pt.y), 0, depth.rows - 1);
			const float value = depth.at<float>(y, x);
			if (std::isfinite(value) && value > 0.0f) {
				cv::putText(
					result.annotated_image,
					std::to_string(static_cast<int>(value * 100.0f)) + "cm",
					cv::Point(x, y),
					cv::FONT_HERSHEY_SIMPLEX,
					0.35,
					cv::Scalar(0, 0, 255),
					1);
			}
		}
	}

	return result;
}

}  // namespace feature_extraction
