#include "feature_extractor.hpp"
#include "image_input.hpp"
#include <opencv2/opencv.hpp>

#include <iostream>
#include <stdexcept>

int main(int argc, char **argv)
{
	if (argc != 3 && argc != 7 && argc != 8)
	{
		std::cerr
			<< "Usage: " << argv[0]
			<< " <image> <depth_map> [fx fy cx cy [depth_scale]]\n";
		return 1;
	}

	try
	{
		const cv::Mat image = feature_extraction::loadImage(argv[1]);
		const double depthScale = argc == 8 ? std::stod(argv[7]) : 1.0;
		const cv::Mat depth =
			feature_extraction::loadDepthMap(argv[2], depthScale);
		if (depth.size() != image.size())
		{
			throw std::invalid_argument("Image and depth map must have equal dimensions");
		}

		const feature_extraction::FeatureExtractor extractor(1000);
		const auto result = argc >= 7
			? extractor.process(
				image,
				depth,
				std::stod(argv[3]),
				std::stod(argv[4]),
				std::stod(argv[5]),
				std::stod(argv[6]))
			: extractor.process(image, depth);
		if (!cv::imwrite("annotated_features.png", result.annotatedImage))
		{
			throw std::runtime_error("Could not write annotated_features.png");
		}

		std::cout << "Features detected: "
				  << result.features.size() << '\n';
		std::cout << "Valid 3D points: " << result.points3d.size() << '\n';
	}
	catch (const std::exception &error)
	{
		std::cerr << error.what() << '\n';
		return 1;
	}

	return 0;
}