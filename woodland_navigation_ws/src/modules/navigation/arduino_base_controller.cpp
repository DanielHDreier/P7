#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <termios.h>
#include <unistd.h>

#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"

class ArduinoBaseController final : public rclcpp::Node
{
public:
    ArduinoBaseController()
        : Node("arduino_base_controller")
    {
        serial_device_ = declare_parameter<std::string>(
            "serial_device", "/dev/ttyACM0");
        wheelbase_ = declare_parameter<double>("wheelbase_m", 0.49);
        max_linear_speed_ = declare_parameter<double>("max_linear_speed", 0.5);
        max_pwm_ = declare_parameter<int>("max_pwm", 50);
        min_start_pwm_ = declare_parameter<int>("min_start_pwm", 30);
        max_steering_angle_deg_ =
            declare_parameter<double>("max_steering_angle_deg", 25.0);
        servo_center_ = declare_parameter<int>("servo_center", 90);
        servo_min_ = declare_parameter<int>("servo_min", 65);
        servo_max_ = declare_parameter<int>("servo_max", 115);
        servo_degrees_per_steering_degree_ =
            declare_parameter<double>("servo_degrees_per_steering_degree", 1.0);
        steering_sign_ = declare_parameter<int>("steering_sign", 1);
        motor_sign_ = declare_parameter<int>("motor_sign", 1);
        command_timeout_sec_ =
            declare_parameter<double>("command_timeout_sec", 0.3);
        declare_parameter<bool>("enable_motor", false);

        validateParameters();
        target_servo_angle_ = servo_center_;
        openSerialPort();

        command_sub_ = create_subscription<geometry_msgs::msg::Twist>(
            "/cmd_vel",
            rclcpp::QoS(10),
            std::bind(
                &ArduinoBaseController::commandCallback,
                this,
                std::placeholders::_1));
        command_timer_ = create_wall_timer(
            std::chrono::milliseconds(100),
            std::bind(&ArduinoBaseController::sendPeriodicCommand, this));

        RCLCPP_INFO(
            get_logger(),
            "Connected to Arduino on %s; motor output is disabled until enable_motor=true",
            serial_device_.c_str());
    }

    ~ArduinoBaseController() override
    {
        if (serial_fd_ >= 0)
        {
            writeCommand(0, servo_center_);
            close(serial_fd_);
        }
    }

private:
    void validateParameters() const
    {
        if (wheelbase_ <= 0.0 || !std::isfinite(wheelbase_) ||
            max_linear_speed_ <= 0.0 || !std::isfinite(max_linear_speed_) ||
            max_pwm_ < 1 || max_pwm_ > 255 ||
            min_start_pwm_ < 0 || min_start_pwm_ > max_pwm_ ||
            max_steering_angle_deg_ <= 0.0 ||
            max_steering_angle_deg_ > 90.0 ||
            !std::isfinite(max_steering_angle_deg_) ||
            servo_center_ < 0 || servo_center_ > 180 ||
            servo_min_ < 0 || servo_max_ > 180 ||
            servo_min_ > servo_center_ || servo_center_ > servo_max_ ||
            servo_degrees_per_steering_degree_ <= 0.0 ||
            !std::isfinite(servo_degrees_per_steering_degree_) ||
            (steering_sign_ != -1 && steering_sign_ != 1) ||
            (motor_sign_ != -1 && motor_sign_ != 1) ||
            command_timeout_sec_ <= 0.0 ||
            !std::isfinite(command_timeout_sec_))
        {
            throw std::invalid_argument("Invalid Arduino base-controller parameter");
        }
    }

    void openSerialPort()
    {
        serial_fd_ = open(
            serial_device_.c_str(),
            O_RDWR | O_NOCTTY | O_NONBLOCK);
        if (serial_fd_ < 0)
        {
            throw std::runtime_error(
                "Could not open serial device " + serial_device_ + ": " +
                std::strerror(errno));
        }

        termios options{};
        if (tcgetattr(serial_fd_, &options) != 0)
        {
            const std::string error = std::strerror(errno);
            close(serial_fd_);
            serial_fd_ = -1;
            throw std::runtime_error("Could not read serial settings: " + error);
        }

        cfmakeraw(&options);
        cfsetispeed(&options, B115200);
        cfsetospeed(&options, B115200);
        options.c_cflag |= CLOCAL | CREAD;
        options.c_cflag &= ~CSTOPB;
        options.c_cflag &= ~PARENB;
        options.c_cflag = (options.c_cflag & ~CSIZE) | CS8;
        options.c_cc[VMIN] = 0;
        options.c_cc[VTIME] = 0;
        if (tcsetattr(serial_fd_, TCSANOW, &options) != 0)
        {
            const std::string error = std::strerror(errno);
            close(serial_fd_);
            serial_fd_ = -1;
            throw std::runtime_error("Could not configure serial port: " + error);
        }
        tcflush(serial_fd_, TCIOFLUSH);
    }

    void commandCallback(const geometry_msgs::msg::Twist::SharedPtr message)
    {
        if (!std::isfinite(message->linear.x) ||
            !std::isfinite(message->angular.z))
        {
            target_pwm_ = 0;
            target_servo_angle_ = servo_center_;
            last_command_time_ = std::chrono::steady_clock::now();
            RCLCPP_WARN(get_logger(), "Ignoring non-finite /cmd_vel; stopping");
            return;
        }

        const double velocity = std::clamp(
            message->linear.x, -max_linear_speed_, max_linear_speed_);
        const int requested_pwm = static_cast<int>(std::lround(
            std::abs(velocity) / max_linear_speed_ * max_pwm_));
        const int pwm = requested_pwm == 0
            ? 0
            : std::max(requested_pwm, min_start_pwm_);
        target_pwm_ = motor_sign_ * (velocity < 0.0 ? -pwm : pwm);

        double steering_angle_deg = 0.0;
        if (std::abs(message->linear.x) > 0.02)
        {
            // Use the commanded (unclamped) speed: Nav2 sends angular = linear *
            // curvature, so this ratio is the path curvature even when the
            // speed is clamped to max_linear_speed.
            const double steering_angle = std::atan(
                wheelbase_ * message->angular.z / message->linear.x);
            steering_angle_deg = std::clamp(
                steering_angle * 180.0 / M_PI,
                -max_steering_angle_deg_,
                max_steering_angle_deg_);
        }
        else
        {
            steering_angle_deg = std::clamp(
                message->angular.z * 180.0 / M_PI,
                -max_steering_angle_deg_,
                max_steering_angle_deg_);
        }

        const double servo_angle = servo_center_ +
            steering_sign_ * steering_angle_deg *
                servo_degrees_per_steering_degree_;
        target_servo_angle_ = std::clamp(
            static_cast<int>(std::lround(servo_angle)),
            servo_min_,
            servo_max_);
        last_command_time_ = std::chrono::steady_clock::now();
    }

    void sendPeriodicCommand()
    {
        const auto now = std::chrono::steady_clock::now();
        const bool command_is_fresh =
            last_command_time_.has_value() &&
            std::chrono::duration<double>(now - *last_command_time_).count() <=
                command_timeout_sec_;
        const bool motor_enabled =
            get_parameter("enable_motor").as_bool();

        const int pwm = motor_enabled && command_is_fresh ? target_pwm_ : 0;
        const int servo_angle =
            motor_enabled ? target_servo_angle_ : servo_center_;
        if (!writeCommand(pwm, servo_angle))
        {
            RCLCPP_ERROR_THROTTLE(
                get_logger(),
                *get_clock(),
                2000,
                "Failed to write motor command to %s",
                serial_device_.c_str());
        }
    }

    bool writeCommand(int pwm, int servo_angle)
    {
        const std::string command =
            "M," + std::to_string(pwm) + "," +
            std::to_string(servo_angle) + "\n";
        std::size_t written = 0;
        while (written < command.size())
        {
            const ssize_t count = write(
                serial_fd_,
                command.data() + written,
                command.size() - written);
            if (count > 0)
            {
                written += static_cast<std::size_t>(count);
            }
            else if (count < 0 && errno == EINTR)
            {
                continue;
            }
            else if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            {
                // USB buffer full: wait briefly rather than leaving half a
                // line on the wire, which the Arduino would glue onto the
                // next command and parse as a wrong PWM/servo value.
                pollfd descriptor{serial_fd_, POLLOUT, 0};
                if (poll(&descriptor, 1, 50) > 0)
                {
                    continue;
                }
                return false;
            }
            else
            {
                return false;
            }
        }
        return true;
    }

    std::string serial_device_;
    double wheelbase_;
    double max_linear_speed_;
    int max_pwm_;
    int min_start_pwm_;
    double max_steering_angle_deg_;
    int servo_center_;
    int servo_min_;
    int servo_max_;
    double servo_degrees_per_steering_degree_;
    int steering_sign_;
    int motor_sign_;
    double command_timeout_sec_;
    int serial_fd_{-1};
    int target_pwm_{0};
    int target_servo_angle_{90};
    std::optional<std::chrono::steady_clock::time_point> last_command_time_;
    rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr command_sub_;
    rclcpp::TimerBase::SharedPtr command_timer_;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    try
    {
        rclcpp::spin(std::make_shared<ArduinoBaseController>());
    }
    catch (const std::exception &error)
    {
        RCLCPP_FATAL(
            rclcpp::get_logger("arduino_base_controller"),
            "%s",
            error.what());
        rclcpp::shutdown();
        return 1;
    }
    rclcpp::shutdown();
    return 0;
}
