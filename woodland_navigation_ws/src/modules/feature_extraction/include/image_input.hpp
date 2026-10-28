#pragma once
#include <opencv2/opencv.hpp>
#include <string>

namespace feature_extraction
{
	cv::Mat loadImage(const std::string &path);
	cv::Mat loadDepthMap(const std::string &path, double depthScale = 1.0);

} // namespace feature_extraction
