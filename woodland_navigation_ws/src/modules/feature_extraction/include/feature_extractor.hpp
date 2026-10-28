#pragma once

#include <opencv2/opencv.hpp>
#include <vector>

namespace feature_extraction
{
	struct FeatureResult
	{
		std::vector<cv::KeyPoint> features;
		cv::Mat descriptors;
		std::vector<cv::Point3f> points3d;
		cv::Mat annotatedImage;
	};

	class FeatureExtractor
	{
	public:
		explicit FeatureExtractor(
			int maxFeatures = 1000,
			double nearFeatureFraction = 0.65,
			double nearDepthPercentile = 0.40);

		FeatureResult process(
			const cv::Mat &image,
			const cv::Mat &depth = cv::Mat(),
			double fx = 0.0,
			double fy = 0.0,
			double cx = 0.0,
			double cy = 0.0) const;

	private:
		int maxFeatures_;
		double nearFeatureFraction_;
		double nearDepthPercentile_;
	};

} // namespace feature_extraction
