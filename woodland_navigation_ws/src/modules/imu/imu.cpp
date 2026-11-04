#include <array>
#include <atomic>
#include <chrono>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sys/ioctl.h>
#include <thread>
#include <time.h>
#include <unistd.h>
#include <vector>
#include <linux/i2c-dev.h> // I2C communication with Jetson

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "sensor_msgs/msg/magnetic_field.hpp"
#include "sensor_msgs/msg/temperature.hpp"

extern "C"
{
#include <i2c/smbus.h>
}

using Clock = std::chrono::steady_clock;
using ms = std::chrono::milliseconds;
using RawSample = std::array<int16_t, 7>; // ax, ay, az, gx, gy, gz, temp in units q

static int16_t be16(const __u8 *p) { return (int16_t)((p[0] << 8) | p[1]); }
static int16_t le16(const __u8 *p) { return (int16_t)((p[1] << 8) | p[0]); }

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
        bool use_mag = declare_parameter<bool>("publish_mag", true);
        rec_req_ = declare_parameter<bool>("calibration_record", false); // runtime toggle
        cal_dir_ = declare_parameter<std::string>("calibration_dir", "imu_calibration");
        cal_n_ = declare_parameter<int>("calibration_samples", 3000); // auto-stop length

        param_cb_ = add_on_set_parameters_callback([this](const std::vector<rclcpp::Parameter> &ps)
                                                   {
            for (auto &p : ps) {
                if (p.get_type() != rclcpp::ParameterType::PARAMETER_BOOL) continue;
                if (p.get_name() == "calibration_record") rec_req_ = p.as_bool();
            }
            rcl_interfaces::msg::SetParametersResult r; r.successful = true; return r; });
        // After an auto-stop, flip the parameter back to false so it reads correctly
        timer_ = create_wall_timer(ms(200), [this]
                                   {
            if (cal_done_.exchange(false)) set_parameter(rclcpp::Parameter("calibration_record", false)); });

        auto qos = rclcpp::SensorDataQoS();
        imu_pub_ = create_publisher<sensor_msgs::msg::Imu>("imu/data_raw", qos);
        temp_pub_ = create_publisher<sensor_msgs::msg::Temperature>("imu/temperature", qos);
        mag_pub_ = create_publisher<sensor_msgs::msg::MagneticField>("imu/mag", qos);

        file_ = open_dev(bus, addr);
        if (file_ < 0 || i2c_smbus_write_byte_data(file_, 0x6B, 0x01) < 0)
        { // wake, auto clock
            RCLCPP_FATAL(get_logger(), "ICM20600 init failed on %s at 0x%02X", bus.c_str(), addr);
            throw std::runtime_error("IMU init failed");
        }
        usleep(10000);

        // AK09918 behind the ICM20600: enable bypass, check WIA2, soft reset, 100 Hz continuous
        if (use_mag && i2c_smbus_write_byte_data(file_, 0x37, 0x02) >= 0)
        {
            usleep(10000);
            mag_file_ = open_dev(bus, 0x0C);
            if (mag_file_ >= 0 && i2c_smbus_read_byte_data(mag_file_, 0x01) == 0x0C)
            {
                i2c_smbus_write_byte_data(mag_file_, 0x32, 0x01);
                usleep(100000);
                if (i2c_smbus_write_byte_data(mag_file_, 0x31, 0x08) < 0)
                    close_mag();
            }
            else
                close_mag();
        }
        RCLCPP_INFO(get_logger(), "IMU on %s 0x%02X, target %d Hz, mag %s. Calibration ready (Position 1/10).",
                    bus.c_str(), addr, rate_hz_, mag_file_ >= 0 ? "on" : "off");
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
        close_mag();
    }

private:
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
    void close_mag()
    {
        if (mag_file_ >= 0)
            close(mag_file_);
        mag_file_ = -1;
    }

    // Save calibration sample to position_X.txt in relative path + "calibraiton_data/"
    void save_calibration(const std::vector<RawSample> &rec, int position)
    {
        namespace fs = std::filesystem;
        std::error_code ec;

        auto target_dir = fs::path(cal_dir_) / "calibraiton_data";
        fs::create_directories(target_dir, ec);

        auto path = target_dir / ("position_" + std::to_string(position) + ".txt");
        std::ofstream f(path);
        for (const auto &s : rec)
            f << s[0] << ',' << s[1] << ',' << s[2] << ',' << s[3] << ',' << s[4] << ',' << s[5] << ',' << s[6] << '\n';
        RCLCPP_INFO(get_logger(), "Calibration: saved position %d/10 (%zu samples with temp) to %s",
                    position, rec.size(), fs::absolute(path).c_str());
    }

    void loop()
    {
        const long period_ns = 1000000000L / rate_hz_;
        const double a_s = 9.816 / 16384.0;
        const double g_s = 0.017453292519943295 / 131.0;
        const double m_s = 0.15e-6;
        timespec next;
        clock_gettime(CLOCK_MONOTONIC, &next);
        auto t_mag = Clock::now(), t_temp = t_mag;
        std::array<double, 3> a{}, g{}, m{};
        double temp = 0;
        bool recording = false;
        std::vector<RawSample> rec;
        __u8 buf[14];

        while (rclcpp::ok() && running_)
        {
            auto stamp = now();
            int r = i2c_smbus_read_i2c_block_data(file_, 0x3B, 14, buf);
            if (r == 14)
            {
                if (rec_req_)
                {
                    if (cal_position_ > 10)
                    {
                        RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000,
                                             "Calibration already completed (10/10 positions recorded).");
                        rec_req_ = false;
                    }
                    else
                    {
                        if (!recording)
                        {
                            recording = true;
                            rec.clear();
                            rec.reserve(cal_n_);
                            RCLCPP_INFO(get_logger(), "Calibration: recording started for position %d/10, keep IMU still", cal_position_);
                        }
                        rec.push_back(read_sample(buf));

                        if ((int)rec.size() >= cal_n_)
                        {
                            save_calibration(rec, cal_position_);
                            cal_position_++;
                            rec_req_ = false;
                            cal_done_ = true;
                            recording = false;

                            if (cal_position_ <= 10)
                            {
                                RCLCPP_INFO(get_logger(),
                                            "Calibration: Position %d/10 finished. Move IMU to next position and set 'calibration_record' to true to start position %d.",
                                            cal_position_ - 1, cal_position_);
                            }
                            else
                            {
                                RCLCPP_INFO(get_logger(),
                                            "Calibration: All 10 positions successfully recorded and saved!");
                            }
                        }
                    }
                }

                for (int i = 0; i < 3; ++i)
                {
                    a[i] = be16(buf + 2 * i) * a_s;     // Accelerometer into m/s^2
                    g[i] = be16(buf + 8 + 2 * i) * g_s; // Gyroscope into rad/s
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
                __u8 b[9]; // ST1, XL..ZH (0x11-0x16), TMPS, ST2
                if (mag_file_ >= 0 && t - t_mag >= ms(10))
                { // mag ~100 Hz
                    t_mag = t;
                    if (i2c_smbus_read_i2c_block_data(mag_file_, 0x10, 9, b) == 9 && (b[0] & 1) && !(b[8] & 8))
                    {
                        for (int i = 0; i < 3; ++i)
                            m[i] = le16(b + 1 + 2 * i) * m_s; // Magnetometer into Tesla
                        sensor_msgs::msg::MagneticField mm;
                        mm.header.stamp = stamp;
                        mm.header.frame_id = "imu_link";
                        set_xyz(mm.magnetic_field, m);
                        for (int i : {0, 4, 8})
                            mm.magnetic_field_covariance[i] = 1e-12;
                        mag_pub_->publish(mm);
                    }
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
    }

    std::atomic<bool> running_{true}, rec_req_{false}, cal_done_{false};
    int file_{-1}, mag_file_{-1}, rate_hz_{500}, cal_n_{3000};
    int cal_position_{1};
    std::string cal_dir_;
    rclcpp::Publisher<sensor_msgs::msg::Imu>::SharedPtr imu_pub_;
    rclcpp::Publisher<sensor_msgs::msg::Temperature>::SharedPtr temp_pub_;
    rclcpp::Publisher<sensor_msgs::msg::MagneticField>::SharedPtr mag_pub_;
    OnSetParametersCallbackHandle::SharedPtr param_cb_;
    rclcpp::TimerBase::SharedPtr timer_;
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
