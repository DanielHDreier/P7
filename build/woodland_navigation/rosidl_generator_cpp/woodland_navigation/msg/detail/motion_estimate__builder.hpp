// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from woodland_navigation:msg/MotionEstimate.idl
// generated code does not contain a copyright notice

#ifndef WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__BUILDER_HPP_
#define WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__BUILDER_HPP_

#include "woodland_navigation/msg/detail/motion_estimate__struct.hpp"
#include <rosidl_runtime_cpp/message_initialization.hpp>
#include <algorithm>
#include <utility>


namespace woodland_navigation
{

namespace msg
{

namespace builder
{

class Init_MotionEstimate_covariance
{
public:
  explicit Init_MotionEstimate_covariance(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  ::woodland_navigation::msg::MotionEstimate covariance(::woodland_navigation::msg::MotionEstimate::_covariance_type arg)
  {
    msg_.covariance = std::move(arg);
    return std::move(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_valid
{
public:
  explicit Init_MotionEstimate_valid(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  Init_MotionEstimate_covariance valid(::woodland_navigation::msg::MotionEstimate::_valid_type arg)
  {
    msg_.valid = std::move(arg);
    return Init_MotionEstimate_covariance(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_inlier_count
{
public:
  explicit Init_MotionEstimate_inlier_count(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  Init_MotionEstimate_valid inlier_count(::woodland_navigation::msg::MotionEstimate::_inlier_count_type arg)
  {
    msg_.inlier_count = std::move(arg);
    return Init_MotionEstimate_valid(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_t_end
{
public:
  explicit Init_MotionEstimate_t_end(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  Init_MotionEstimate_inlier_count t_end(::woodland_navigation::msg::MotionEstimate::_t_end_type arg)
  {
    msg_.t_end = std::move(arg);
    return Init_MotionEstimate_inlier_count(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_t_start
{
public:
  explicit Init_MotionEstimate_t_start(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  Init_MotionEstimate_t_end t_start(::woodland_navigation::msg::MotionEstimate::_t_start_type arg)
  {
    msg_.t_start = std::move(arg);
    return Init_MotionEstimate_t_end(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_vz
{
public:
  explicit Init_MotionEstimate_vz(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  Init_MotionEstimate_t_start vz(::woodland_navigation::msg::MotionEstimate::_vz_type arg)
  {
    msg_.vz = std::move(arg);
    return Init_MotionEstimate_t_start(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_vy
{
public:
  explicit Init_MotionEstimate_vy(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  Init_MotionEstimate_vz vy(::woodland_navigation::msg::MotionEstimate::_vy_type arg)
  {
    msg_.vy = std::move(arg);
    return Init_MotionEstimate_vz(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_vx
{
public:
  explicit Init_MotionEstimate_vx(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  Init_MotionEstimate_vy vx(::woodland_navigation::msg::MotionEstimate::_vx_type arg)
  {
    msg_.vx = std::move(arg);
    return Init_MotionEstimate_vy(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_dz
{
public:
  explicit Init_MotionEstimate_dz(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  Init_MotionEstimate_vx dz(::woodland_navigation::msg::MotionEstimate::_dz_type arg)
  {
    msg_.dz = std::move(arg);
    return Init_MotionEstimate_vx(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_dy
{
public:
  explicit Init_MotionEstimate_dy(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  Init_MotionEstimate_dz dy(::woodland_navigation::msg::MotionEstimate::_dy_type arg)
  {
    msg_.dy = std::move(arg);
    return Init_MotionEstimate_dz(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_dx
{
public:
  explicit Init_MotionEstimate_dx(::woodland_navigation::msg::MotionEstimate & msg)
  : msg_(msg)
  {}
  Init_MotionEstimate_dy dx(::woodland_navigation::msg::MotionEstimate::_dx_type arg)
  {
    msg_.dx = std::move(arg);
    return Init_MotionEstimate_dy(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

class Init_MotionEstimate_header
{
public:
  Init_MotionEstimate_header()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_MotionEstimate_dx header(::woodland_navigation::msg::MotionEstimate::_header_type arg)
  {
    msg_.header = std::move(arg);
    return Init_MotionEstimate_dx(msg_);
  }

private:
  ::woodland_navigation::msg::MotionEstimate msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::woodland_navigation::msg::MotionEstimate>()
{
  return woodland_navigation::msg::builder::Init_MotionEstimate_header();
}

}  // namespace woodland_navigation

#endif  // WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__BUILDER_HPP_
