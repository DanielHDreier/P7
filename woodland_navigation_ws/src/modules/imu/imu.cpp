#include <array>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sys/ioctl.h>
#include <thread>
#include <time.h>
#include <unistd.h>
#include <vector>
#include <linux/i2c-dev.h> // I2C communication with Jetson

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "sensor_msgs/msg/temperature.hpp"

extern "C"
{
#include <i2c/smbus.h>
}

using Clock = std::chrono::steady_clock;
using ms = std::chrono::milliseconds;
using RawSample = std::array<int16_t, 7>; // ax, ay, az, gx, gy, gz, temp in units q

static int16_t be16(const __u8 *p) { return (int16_t)((p[0] << 8) | p[1]); }

static RawSample read_sample(const __u8 *buf)
{
    return {be16(buf), be16(buf + 2), be16(buf + 4), be16(buf + 8),
            be16(buf + 10), be16(buf + 12), be16(buf + 6)};
}

template <typename T>
static void set_xyz(T &target, const std::array<double, 3> &values)
{
    target.x = values[0];
    target.y = values[1];
    target.z = values[2];
}

class ImuNode : public rclcpp::Node
{
public:
    ImuNode() : Node("imu_node")
    {
        auto bus = declare_parameter<std::string>("i2c_bus", "/dev/i2c-8");
        int addr = declare_parameter<int>("slave_address", 0x69);
        rate_hz_ = declare_parameter<int>("rate_hz", 400);
        if (rate_hz_ <= 0)
        {
            throw std::invalid_argument("rate_hz must be positive");
        }
        rec_req_ = declare_parameter<bool>("calibration_record", false); // runtime toggle
        cal_dir_ = declare_parameter<std::string>("calibration_dir", "imu_calibration");
        calibration_file_ = declare_parameter<std::string>("calibration_file", "");
        accel_bias_counts_ = declareFixedParameter<3>(
            "accel_bias_counts", {0.0, 0.0, 0.0});
        accel_matrix_ = declareFixedParameter<9>(
            "accel_matrix",
            {9.816 / 16384.0, 0.0, 0.0,
             0.0, 9.816 / 16384.0, 0.0,
             0.0, 0.0, 9.816 / 16384.0});
        gyro_bias_counts_ = declareFixedParameter<3>(
            "gyro_bias_counts", {0.0, 0.0, 0.0});
        gyro_matrix_ = declareFixedParameter<9>(
            "gyro_matrix",
            {0.017453292519943295 / 131.0, 0.0, 0.0,
             0.0, 0.017453292519943295 / 131.0, 0.0,
             0.0, 0.0, 0.017453292519943295 / 131.0});

        param_cb_ = add_on_set_parameters_callback([this](const std::vector<rclcpp::Parameter> &ps)
                                                   {
            for (auto &p : ps) {
                if (p.get_type() != rclcpp::ParameterType::PARAMETER_BOOL) continue;
                if (p.get_name() == "calibration_record") rec_req_ = p.as_bool();
            }
            rcl_interfaces::msg::SetParametersResult r; r.successful = true; return r; });

        auto qos = rclcpp::SensorDataQoS();
        imu_pub_ = create_publisher<sensor_msgs::msg::Imu>("imu/data_raw", qos);
        temp_pub_ = create_publisher<sensor_msgs::msg::Temperature>("imu/temperature", qos);

        file_ = open_dev(bus, addr);
        if (file_ < 0 || i2c_smbus_write_byte_data(file_, 0x6B, 0x01) < 0)
        { // wake, auto clock
            RCLCPP_FATAL(get_logger(), "ICM20600 init failed on %s at 0x%02X", bus.c_str(), addr);
            throw std::runtime_error("IMU init failed");
        }
        usleep(10000);

        RCLCPP_INFO(get_logger(), "IMU on %s 0x%02X, target %d Hz. Calibration ready (Position 1/10).",
                    bus.c_str(), addr, rate_hz_);
        thread_ = std::thread([this]
                              { loop(); });
    }

    ~ImuNode()
    {
        running_ = false;
        if (thread_.joinable())
            thread_.join();
        if (file_ >= 0)
            close(file_);
    }

private:
    template <std::size_t N>
    std::array<double, N> declareFixedParameter(
        const std::string &name,
        const std::array<double, N> &default_value)
    {
        const std::vector<double> values =
            declare_parameter<std::vector<double>>(
                name,
                std::vector<double>(default_value.begin(), default_value.end()));
        if (values.size() != N)
        {
            throw std::invalid_argument(name + " must contain " + std::to_string(N) + " values");
        }

        std::array<double, N> result{};
        std::copy(values.begin(), values.end(), result.begin());
        for (const double value : result)
        {
            if (!std::isfinite(value))
            {
                throw std::invalid_argument(name + " values must be finite");
            }
        }
        return result;
    }

    int open_dev(const std::string &bus, int addr)
    {
        int fd = open(bus.c_str(), O_RDWR);
        if (fd >= 0 && ioctl(fd, I2C_SLAVE, addr) < 0)
        {
            close(fd);
            return -1;
        }
        return fd;
    }
    void loop()
    {
        const long period_ns = 1000000000L / rate_hz_;
        timespec next;
        clock_gettime(CLOCK_MONOTONIC, &next);
        auto t_temp = Clock::now();
        std::array<double, 3> a{}, g{};
        double temp = 0;
        bool recording = false;
        std::ofstream calibration_stream;
        std::filesystem::path calibration_path;
        std::size_t calibration_samples = 0;
        __u8 buf[14];

        while (rclcpp::ok() && running_)
        {
            auto stamp = now();
            int r = i2c_smbus_read_i2c_block_data(file_, 0x3B, 14, buf);
            if (r == 14)
            {
                if (rec_req_ && !recording)
                {
                    std::error_code ec;
                    calibration_path_ = calibration_file_.empty()
                                            ? std::filesystem::path(cal_dir_)
                                            : std::filesystem::path(calibration_file_);
                    const auto output_directory = calibration_file_.empty()
                                                      ? calibration_path_
                                                      : calibration_path_.parent_path();
                    if (!output_directory.empty())
                    {
                        std::filesystem::create_directories(output_directory, ec);
                    }
                    if (ec)
                    {
                        RCLCPP_ERROR(get_logger(), "Cannot create calibration output directory: %s",
                                     ec.message().c_str());
                        rec_req_ = false;
                    }
                    else
                    {
                        if (calibration_file_.empty())
                        {
                            calibration_path_ /= "imu_calibration_" +
                                                 std::to_string(
                                                     Clock::now().time_since_epoch().count()) +
                                                 ".csv";
                        }
                        calibration_stream.open(calibration_path_);
                        if (!calibration_stream)
                        {
                            RCLCPP_ERROR(get_logger(), "Cannot open calibration file %s",
                                         calibration_path_.c_str());
                            rec_req_ = false;
                        }
                        else
                        {
                            calibration_stream
                                << "timestamp_ns,ax_raw,ay_raw,az_raw,gx_raw,gy_raw,gz_raw,temp_raw\n";
                            calibration_samples = 0;
                            recording = true;
                            RCLCPP_INFO(get_logger(), "Recording calibration stream to %s",
                                        std::filesystem::absolute(calibration_path_).c_str());
                        }
                    }
                }
                else if (!rec_req_ && recording)
                {
                    calibration_stream.close();
                    recording = false;
                    RCLCPP_INFO(get_logger(), "Saved %zu calibration samples to %s",
                                calibration_samples,
                                std::filesystem::absolute(calibration_path_).c_str());
                }

                const RawSample raw = read_sample(buf);
                if (recording)
                {
                    const auto timestamp_ns =
                        std::chrono::duration_cast<std::chrono::nanoseconds>(
                            Clock::now().time_since_epoch()).count();
                    calibration_stream << timestamp_ns;
                    for (const int16_t value : raw)
                    {
                        calibration_stream << ',' << value;
                    }
                    calibration_stream << '\n';
                    ++calibration_samples;
                    if (!calibration_stream)
                    {
                        RCLCPP_ERROR(get_logger(), "Failed writing calibration file %s",
                                     calibration_path_.c_str());
                        calibration_stream.close();
                        recording = false;
                        rec_req_ = false;
                    }
                }

                for (int i = 0; i < 3; ++i)
                {
                    double calibrated_acceleration = 0.0;
                    double calibrated_angular_velocity = 0.0;
                    for (int j = 0; j < 3; ++j)
                    {
                        calibrated_acceleration +=
                            accel_matrix_[i * 3 + j] *
                            (static_cast<double>(raw[j]) - accel_bias_counts_[j]);
                        calibrated_angular_velocity +=
                            gyro_matrix_[i * 3 + j] *
                            (static_cast<double>(raw[j + 3]) - gyro_bias_counts_[j]);
                    }
                    a[i] = calibrated_acceleration;
                    g[i] = calibrated_angular_velocity;
                }
                temp = be16(buf + 6) / 326.8 + 25.0; // Temperature in deg C
                sensor_msgs::msg::Imu msg;
                msg.header.stamp = stamp;
                msg.header.frame_id = "imu_link";
                set_xyz(msg.linear_acceleration, a);
                set_xyz(msg.angular_velocity, g);
                msg.orientation_covariance[0] = -1.0;
                for (int i : {0, 4, 8})
                {
                    msg.linear_acceleration_covariance[i] = 0.01;
                    msg.angular_velocity_covariance[i] = 0.002;
                }
                imu_pub_->publish(msg);

                auto t = Clock::now();
                if (t - t_temp >= ms(100))
                { // temperature ~10 Hz
                    t_temp = t;
                    sensor_msgs::msg::Temperature tm;
                    tm.header = msg.header;
                    tm.temperature = temp;
                    temp_pub_->publish(tm);
                }
            }
            else
            {
                RCLCPP_ERROR_THROTTLE(get_logger(), *get_clock(), 1000, "IMU read failed (%d/14 bytes)", r);
            }

            next.tv_nsec += period_ns;
            if (next.tv_nsec >= 1000000000L)
            {
                next.tv_sec++;
                next.tv_nsec -= 1000000000L;
            }
            clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, nullptr);
        }
        if (recording)
        {
            calibration_stream.close();
        }
    }

    std::atomic<bool> running_{true}, rec_req_{false};
    int file_{-1}, rate_hz_{400};
    std::string cal_dir_, calibration_file_;
    std::filesystem::path calibration_path_;
    std::array<double, 3> accel_bias_counts_{};
    std::array<double, 9> accel_matrix_{};
    std::array<double, 3> gyro_bias_counts_{};
    std::array<double, 9> gyro_matrix_{};
    rclcpp::Publisher<sensor_msgs::msg::Imu>::SharedPtr imu_pub_;
    rclcpp::Publisher<sensor_msgs::msg::Temperature>::SharedPtr temp_pub_;
    OnSetParametersCallbackHandle::SharedPtr param_cb_;
    std::thread thread_;
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    try
    {
        rclcpp::spin(std::make_shared<ImuNode>());
    }
    catch (const std::exception &e)
    {
        std::cerr << "imu_node: " << e.what() << std::endl;
    }
    rclcpp::shutdown();
}
