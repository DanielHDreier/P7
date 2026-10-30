#include <chrono>
#include <fcntl.h>
#include <iostream>
#include <sched.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include <linux/i2c-dev.h>
#include <atomic>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"

// Required for libi2c SMBus helper functions
extern "C" {
#include <i2c/smbus.h>
}

#define TARGET_HZ 400
#define PERIOD_NS (1000000000L / TARGET_HZ) // 2.5 ms for 400 Hz

class ImuNode : public rclcpp::Node {
public:
    ImuNode() : Node("imu_node"), running_(true) {
        // Declare parameters or set defaults
        this->declare_parameter<std::string>("i2c_bus", "/dev/i2c-8");
        this->declare_parameter<int>("slave_address", 0x69);

        std::string bus_name;
        int slave_addr;
        this->get_parameter("i2c_bus", bus_name);
        this->get_parameter("slave_address", slave_addr);

        // Setup publisher
        imu_pub_ = this->create_publisher<sensor_msgs::msg::Imu>("imu/data_raw", 10);

        // Open I2C Bus
        file_ = open(bus_name.c_str(), O_RDWR);
        if (file_ < 0) {
            RCLCPP_FATAL(this->get_logger(), "Failed to open I2C bus %s", bus_name.c_str());
            throw std::runtime_error("I2C open failed");
        }

        // Set slave address
        if (ioctl(file_, I2C_SLAVE, slave_addr) < 0) {
            RCLCPP_FATAL(this->get_logger(), "Failed to acquire bus access to slave address 0x%X", slave_addr);
            close(file_);
            throw std::runtime_error("I2C slave address setup failed");
        }

        RCLCPP_INFO(this->get_logger(), "IMU Node initialized successfully on %s at 400 Hz", bus_name.c_str());

        // Start polling timer loop safely
        start_polling_loop();
    }

    ~ImuNode() {
        running_ = false;
        if (polling_thread_.joinable()) {
            polling_thread_.join();
        }
        if (file_ >= 0) {
            close(file_);
        }
    }

private:
    void set_realtime_priority() {
        struct sched_param param;
        param.sched_priority = 80; // High real-time priority
        if (sched_setscheduler(0, SCHED_FIFO, &param) != 0) {
            RCLCPP_WARN(this->get_logger(), "Failed to set SCHED_FIFO priority. Run with sudo for best performance.");
        }
    }

    void start_polling_loop() {
        polling_thread_ = std::thread([this]() {
            this->set_realtime_priority();

            __u8 read_buffer[6] = {0};
            struct timespec next_time;
            clock_gettime(CLOCK_MONOTONIC, &next_time);

            while (rclcpp::ok() && running_) {
                // Read 6 bytes starting from register 0x3B (Accel X, Y, Z) using libi2c
                int result = i2c_smbus_read_i2c_block_data(file_, 0x3B, 6, read_buffer);

                if (result >= 0) {
                    int16_t ax_raw = (int16_t)((read_buffer[0] << 8) | read_buffer[1]);
                    int16_t ay_raw = (int16_t)((read_buffer[2] << 8) | read_buffer[3]);
                    int16_t az_raw = (int16_t)((read_buffer[4] << 8) | read_buffer[5]);

                    // Scale raw values (assuming default ±2g range -> 16384 LSB/g)
                    // Convert g's to m/s^2 (1g ≈ 9.80665 m/s^2)
                    double scale = (9.80665 / 16384.0);
                    
                    auto imu_msg = sensor_msgs::msg::Imu();
                    imu_msg.header.stamp = this->now();
                    imu_msg.header.frame_id = "imu_link";

                    imu_msg.linear_acceleration.x = ax_raw * scale;
                    imu_msg.linear_acceleration.y = ay_raw * scale;
                    imu_msg.linear_acceleration.z = az_raw * scale;

                    // Mark orientation and angular velocity as unavailable (-1.0 in first element)
                    imu_msg.orientation_covariance[0] = -1.0;
                    imu_msg.angular_velocity_covariance[0] = -1.0;

                    // Set basic acceleration variance
                    imu_msg.linear_acceleration_covariance[0] = 0.01;
                    imu_msg.linear_acceleration_covariance[4] = 0.01;
                    imu_msg.linear_acceleration_covariance[8] = 0.01;

                    imu_pub_->publish(imu_msg);
                } else {
                    RCLCPP_ERROR_THROTTLE(this->get_logger(), *this->get_clock(), 1000, "libi2c read failed!");
                }

                // Absolute timing calculations to prevent drift
                next_time.tv_nsec += PERIOD_NS;
                if (next_time.tv_nsec >= 1000000000L) {
                    next_time.tv_sec++;
                    next_time.tv_nsec -= 1000000000L;
                }
                clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next_time, NULL);
            }
        });
    }

    std::atomic<bool> running_;
    int file_;
    rclcpp::Publisher<sensor_msgs::msg::Imu>::SharedPtr imu_pub_;
    std::thread polling_thread_;
};

int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv);
    try {
        auto node = std::make_shared<ImuNode>();
        rclcpp::spin(node);
    } catch (const std::exception& e) {
        std::cerr << "Exception caught in imu_node: " << e.what() << std::endl;
    }
    rclcpp::shutdown();
    return 0;
}
