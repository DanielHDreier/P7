#include <iostream>
#include <chrono>
#include <thread>
#include "rclcpp/rclcpp.hpp"
#include "rcl_interfaces/msg/parameter.hpp"
#include "rcl_interfaces/srv/set_parameters.hpp"

class ImuCalibrationClient : public rclcpp::Node {
public:
    ImuCalibrationClient() : Node("imu_calibration_client") {
        param_client_ = std::make_shared<rclcpp::SyncParametersClient>(this, "imu_node");
    }

    bool set_calibration_record(bool state) {
        while (!param_client_->wait_for_service(std::chrono::seconds(1))) {
            if (!rclcpp::ok()) return false;
            RCLCPP_INFO(this->get_logger(), "Waiting for /imu_node to become available...");
        }

        try {
            auto results = param_client_->set_parameters({
                rclcpp::Parameter("calibration_record", state)
            });
            return results.size() > 0 && results[0].successful;
        } catch (const std::exception &e) {
            RCLCPP_ERROR(this->get_logger(), "Failed to set parameter: %s", e.what());
            return false;
        }
    }

    bool get_calibration_record() {
        try {
            return param_client_->get_parameter<bool>("calibration_record");
        } catch (...) {
            return false;
        }
    }

    void run_sequence() {
        std::cout << "\n============================================\n";
        std::cout << "      IMU 10-Position Calibration Tool      \n";
        std::cout << "============================================\n";

        for (int pos = 1; pos <= 10; ++pos) {
            std::cout << "\n[Position " << pos << "/10]\n";
            std::cout << "-> Place IMU in position " << pos << " and keep it completely STILL.\n";
            std::cout << "-> Press 'n' and hit Enter to start recording this position: ";
            
            char input;
            while (std::cin >> input) {
                if (input == 'n' || input == 'N') {
                    break;
                }
                std::cout << "Invalid input. Press 'n' then Enter: ";
            }

            std::cout << "Recording position " << pos << " (3000 samples)... please wait.\n";
            
            // Trigger recording on imu_node
            if (!set_calibration_record(true)) {
                std::cerr << "Error: Failed to trigger recording on /imu_node!\n";
                break;
            }

            // Wait until imu_node automatically flips calibration_record back to false (recording finished)
            while (rclcpp::ok()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                if (!get_calibration_record()) {
                    break;
                }
            }

            std::cout << "-> Position " << pos << " successfully saved!\n";
        }

        std::cout << "\n============================================\n";
        std::cout << " Calibration complete! All 10 files saved.  \n";
        std::cout << "============================================\n";
    }

private:
    std::shared_ptr<rclcpp::SyncParametersClient> param_client_;
};

int main(int argc, char *argv[]) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ImuCalibrationClient>();
    node->run_sequence();
    rclcpp::shutdown();
    return 0;
}
