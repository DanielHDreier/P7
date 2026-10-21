#include "feature_extraction/feature_extractor.hpp"
#include "feature_extraction/image_input.hpp"
#include "feature_extraction/stereo_depth.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <iostream>
#include <stdexcept>

int main(int argc, char** argv)
{
	if (argc != 2 && argc != 4) {
		std::cerr
			<< "Usage: " << argv[0]
			<< " <side_by_side_image> [focal_length_px baseline_m]\n";
		return 1;
	}

	try {
		const auto stereo =
			feature_extraction::loadStereoImage(argv[1]);

		cv::Mat depth;
		if (argc == 4) {
			const double focalLengthPixels = std::stod(argv[2]);
			const double baselineMeters = std::stod(argv[3]);
			const feature_extraction::StereoDepth stereoDepth(
				focalLengthPixels,
				baselineMeters);
			depth = stereoDepth.computeDepth(stereo.left, stereo.right);

			cv::Mat depthVisualization;
			cv::normalize(
				depth,
				depthVisualization,
				0.0,
				255.0,
				cv::NORM_MINMAX,
				CV_8U);
			cv::applyColorMap(
				depthVisualization,
				depthVisualization,
				cv::COLORMAP_TURBO);
			if (!cv::imwrite("depth_map.png", depthVisualization)) {
				throw std::runtime_error("Could not write depth_map.png");
			}
		}

		const feature_extraction::FeatureExtractor extractor(1000);
		const auto result = extractor.process(stereo.left, depth);
		if (!cv::imwrite("annotated_features.png", result.annotated_image)) {
			throw std::runtime_error("Could not write annotated_features.png");
		}

		std::cout << "Features detected: "
				  << result.features.size() << '\n';
		if (argc == 4) {
			std::cout << "Depth map written to depth_map.png\n";
		}
	} catch (const std::exception& error) {
		std::cerr << error.what() << '\n';
		return 1;
	}

	return 0;
}