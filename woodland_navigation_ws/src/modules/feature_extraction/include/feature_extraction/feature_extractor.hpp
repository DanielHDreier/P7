#pragma once

#include <opencv2/core.hpp>

#include <vector>

namespace feature_extraction {

struct FeatureResult {
	std::vector<cv::KeyPoint> features;
	cv::Mat descriptors;
	cv::Mat annotated_image;
};

class FeatureExtractor {
public:
	explicit FeatureExtractor(int maximumFeatures = 1000);

	FeatureResult process(
		const cv::Mat& image,
		const cv::Mat& depth = cv::Mat()) const;

private:
	int maximumFeatures_;
};

}  // namespace feature_extraction
