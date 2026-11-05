#include <chrono>
#include <iostream>
#include <memory>
#include <thread>

#include "rclcpp/rclcpp.hpp"

class ImuCalibrationClient : public rclcpp::Node
{
public:
    ImuCalibrationClient()
        : Node("imu_calibration_client"),
          param_client_(std::make_shared<rclcpp::SyncParametersClient>(this, "imu_node"))
    {
    }

    bool set_calibration_record(bool state)
    {
        while (!param_client_->wait_for_service(std::chrono::seconds(1)))
        {
            if (!rclcpp::ok())
            {
                return false;
            }
            RCLCPP_INFO(get_logger(), "Waiting for /imu_node to become available...");
        }

        const auto results = param_client_->set_parameters({
            rclcpp::Parameter("calibration_record", state),
        });
        return results.size() == 1 && results[0].successful;
    }

    bool run_sequence()
    {
        std::cout << "\nIMU calibration data collection\n"
                  << "The IMU will record continuously to a timestamped CSV.\n"
                  << "Keep the IMU still during the initial 50-second bias interval.\n"
                  << "Then collect 36 distinct orientations, holding each still while prompted.\n\n"
                  << "Place the IMU in a stable position, then press 'n' to start: ";
        if (!wait_for_next())
        {
            return false;
        }

        if (!set_calibration_record(true))
        {
            RCLCPP_ERROR(get_logger(), "Could not start IMU calibration recording");
            return false;
        }

        std::cout << "Keep the IMU completely still for 50 seconds.\n";
        if (!wait_for_seconds(50))
        {
            set_calibration_record(false);
            return false;
        }

        constexpr int kOrientationCount = 36;
        constexpr int kStaticWaitSeconds = 4;
        for (int position = 1; position <= kOrientationCount; ++position)
        {
            std::cout << "\nOrientation " << position << "/" << kOrientationCount
                      << ": move to a new, clearly different orientation and hold still.\n"
                      << "When stationary, press 'n'; keep holding for "
                      << kStaticWaitSeconds << " seconds: ";
            if (!wait_for_next())
            {
                set_calibration_record(false);
                return false;
            }
            if (!wait_for_seconds(kStaticWaitSeconds))
            {
                set_calibration_record(false);
                return false;
            }
        }

        if (!set_calibration_record(false))
        {
            RCLCPP_ERROR(get_logger(), "Could not stop IMU calibration recording");
            return false;
        }

        std::cout << "\nRecording complete. Use the resulting CSV with imu_calibraiton.py.\n";
        return true;
    }

private:
    bool wait_for_next()
    {
        char input = '\0';
        while (rclcpp::ok() && std::cin >> input)
        {
            if (input == 'n' || input == 'N')
            {
                return true;
            }
            std::cout << "Press 'n' then Enter to continue: ";
        }
        return false;
    }

    bool wait_for_seconds(int seconds)
    {
        for (int elapsed = 0; elapsed < seconds && rclcpp::ok(); ++elapsed)
        {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            std::cout << "\r" << (seconds - elapsed - 1) << " seconds remaining "
                      << std::flush;
        }
        std::cout << '\n';
        return rclcpp::ok();
    }

    std::shared_ptr<rclcpp::SyncParametersClient> param_client_;
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ImuCalibrationClient>();
    const bool success = node->run_sequence();
    rclcpp::shutdown();
    return success ? 0 : 1;
}
