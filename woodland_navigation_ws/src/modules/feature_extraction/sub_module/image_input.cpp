#include "image_input.hpp"
#include <opencv2/opencv.hpp>

#include <stdexcept>

namespace feature_extraction
{
	cv::Mat loadImage(const std::string &path)
	{
		cv::Mat image = cv::imread(path, cv::IMREAD_COLOR);
		if (image.empty())
		{
			throw std::runtime_error("Failed to load image: " + path);
		}

		return image;
	}

	cv::Mat loadDepthMap(const std::string &path, double depthScale)
	{
		if (depthScale <= 0.0)
		{
			throw std::invalid_argument("Depth scale must be positive");
		}

		const cv::Mat rawDepth = cv::imread(path, cv::IMREAD_UNCHANGED);
		if (rawDepth.empty())
		{
			throw std::runtime_error("Failed to load depth map: " + path);
		}
		if (rawDepth.channels() != 1)
		{
			throw std::invalid_argument("Depth map must contain one channel");
		}

		cv::Mat depth;
		rawDepth.convertTo(depth, CV_32F, depthScale);
		return depth;
	}

} // namespace feature_extraction
