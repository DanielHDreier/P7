#include "feature_extractor.hpp"
#include <opencv2/opencv.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace feature_extraction
{
	FeatureExtractor::FeatureExtractor(
		int maxFeatures,
		double nearFeatureFraction,
		double nearDepthPercentile)
		: maxFeatures_(maxFeatures),
		  nearFeatureFraction_(nearFeatureFraction),
		  nearDepthPercentile_(nearDepthPercentile)
	{
		if (maxFeatures_ <= 0)
		{
			throw std::invalid_argument("Maximum feature count must be positive");
		}
		if (nearFeatureFraction_ <= 0.0 || nearFeatureFraction_ >= 1.0)
		{
			throw std::invalid_argument(
				"Near feature fraction must be between zero and one");
		}
		if (nearDepthPercentile_ <= 0.0 || nearDepthPercentile_ >= 1.0)
		{
			throw std::invalid_argument(
				"Near depth percentile must be between zero and one");
		}
	}

	FeatureResult FeatureExtractor::process(
		const cv::Mat &image,
		const cv::Mat &depth,
		double fx,
		double fy,
		double cx,
		double cy) const
	{
		if (image.empty())
		{
			throw std::invalid_argument(
				"Cannot extract features from an empty image");
		}
		if (!depth.empty() && depth.size() != image.size())
		{
			throw std::invalid_argument(
				"Depth image dimensions must match input image");
		}

		cv::Mat grayscale;
		if (image.channels() == 1)
		{
			grayscale = image;
		}
		else if (image.channels() == 3)
		{
			cv::cvtColor(image, grayscale, cv::COLOR_BGR2GRAY);
		}
		else
		{
			throw std::invalid_argument(
				"Input image must have one or three channels");
		}

		const cv::Ptr<cv::SIFT> sift = cv::SIFT::create(maxFeatures_);
		FeatureResult result;
		sift->detectAndCompute(grayscale, cv::noArray(), result.features, result.descriptors);
		result.annotatedImage = image.clone();
		if (image.channels() == 1)
		{
			cv::cvtColor(image, result.annotatedImage, cv::COLOR_GRAY2BGR);
		}

		if (!depth.empty())
		{
			result.points3d.reserve(result.features.size());
			for (const cv::KeyPoint &keypoint : result.features)
			{
				const int x = std::clamp(static_cast<int>(keypoint.pt.x), 0, depth.cols - 1);
				const int y = std::clamp(static_cast<int>(keypoint.pt.y), 0, depth.rows - 1);
				const float value = depth.at<float>(y, x);
				if (std::isfinite(value) && value > 0.0f)
				{
					if (fx > 0.0 && fy > 0.0)
					{
						result.points3d.emplace_back(
							static_cast<float>((keypoint.pt.x - cx) * value / fx),
							static_cast<float>((keypoint.pt.y - cy) * value / fy),
							value);
					}
					cv::putText(
						result.annotatedImage,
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
} // namespace feature_extraction
