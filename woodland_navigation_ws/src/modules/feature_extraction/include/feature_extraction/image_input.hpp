#pragma once

#include <opencv2/core.hpp>

#include <string>

namespace feature_extraction {

struct StereoPair {
	cv::Mat left;
	cv::Mat right;
};

StereoPair loadStereoImage(const std::string& path);

}  // namespace feature_extraction
