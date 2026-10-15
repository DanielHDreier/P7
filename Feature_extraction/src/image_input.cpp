#include "feature_extraction/image_input.hpp"

#include <opencv2/imgcodecs.hpp>

#include <stdexcept>

namespace feature_extraction {

StereoPair loadStereoImage(const std::string& path)
{
	const cv::Mat image = cv::imread(path, cv::IMREAD_COLOR);

	if (image.empty()) {
		throw std::runtime_error("Could not load stereo image: " + path);
	}

	if (image.cols % 2 != 0) {
		throw std::runtime_error(
			"Stereo image width must be divisible by two");
	}

	const int half = image.cols / 2;
	StereoPair pair;
	pair.left = image(cv::Rect(0, 0, half, image.rows)).clone();
	pair.right = image(cv::Rect(half, 0, half, image.rows)).clone();

	if (pair.left.size() != pair.right.size()) {
		throw std::runtime_error(
			"Left and right images have different dimensions");
	}

	return pair;
}

}  // namespace feature_extraction
