// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from woodland_navigation:msg/FeatureKeypoints.idl
// generated code does not contain a copyright notice

#ifndef WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__BUILDER_HPP_
#define WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__BUILDER_HPP_

#include "woodland_navigation/msg/detail/feature_keypoints__struct.hpp"
#include <rosidl_runtime_cpp/message_initialization.hpp>
#include <algorithm>
#include <utility>


namespace woodland_navigation
{

namespace msg
{

namespace builder
{

class Init_FeatureKeypoints_descriptor_cols
{
public:
  explicit Init_FeatureKeypoints_descriptor_cols(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  ::woodland_navigation::msg::FeatureKeypoints descriptor_cols(::woodland_navigation::msg::FeatureKeypoints::_descriptor_cols_type arg)
  {
    msg_.descriptor_cols = std::move(arg);
    return std::move(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_descriptor_rows
{
public:
  explicit Init_FeatureKeypoints_descriptor_rows(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_descriptor_cols descriptor_rows(::woodland_navigation::msg::FeatureKeypoints::_descriptor_rows_type arg)
  {
    msg_.descriptor_rows = std::move(arg);
    return Init_FeatureKeypoints_descriptor_cols(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_descriptors
{
public:
  explicit Init_FeatureKeypoints_descriptors(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_descriptor_rows descriptors(::woodland_navigation::msg::FeatureKeypoints::_descriptors_type arg)
  {
    msg_.descriptors = std::move(arg);
    return Init_FeatureKeypoints_descriptor_rows(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_z_3d
{
public:
  explicit Init_FeatureKeypoints_z_3d(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_descriptors z_3d(::woodland_navigation::msg::FeatureKeypoints::_z_3d_type arg)
  {
    msg_.z_3d = std::move(arg);
    return Init_FeatureKeypoints_descriptors(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_y_3d
{
public:
  explicit Init_FeatureKeypoints_y_3d(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_z_3d y_3d(::woodland_navigation::msg::FeatureKeypoints::_y_3d_type arg)
  {
    msg_.y_3d = std::move(arg);
    return Init_FeatureKeypoints_z_3d(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_x_3d
{
public:
  explicit Init_FeatureKeypoints_x_3d(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_y_3d x_3d(::woodland_navigation::msg::FeatureKeypoints::_x_3d_type arg)
  {
    msg_.x_3d = std::move(arg);
    return Init_FeatureKeypoints_y_3d(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_response
{
public:
  explicit Init_FeatureKeypoints_response(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_x_3d response(::woodland_navigation::msg::FeatureKeypoints::_response_type arg)
  {
    msg_.response = std::move(arg);
    return Init_FeatureKeypoints_x_3d(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_angle
{
public:
  explicit Init_FeatureKeypoints_angle(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_response angle(::woodland_navigation::msg::FeatureKeypoints::_angle_type arg)
  {
    msg_.angle = std::move(arg);
    return Init_FeatureKeypoints_response(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_size
{
public:
  explicit Init_FeatureKeypoints_size(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_angle size(::woodland_navigation::msg::FeatureKeypoints::_size_type arg)
  {
    msg_.size = std::move(arg);
    return Init_FeatureKeypoints_angle(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_y
{
public:
  explicit Init_FeatureKeypoints_y(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_size y(::woodland_navigation::msg::FeatureKeypoints::_y_type arg)
  {
    msg_.y = std::move(arg);
    return Init_FeatureKeypoints_size(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_x
{
public:
  explicit Init_FeatureKeypoints_x(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_y x(::woodland_navigation::msg::FeatureKeypoints::_x_type arg)
  {
    msg_.x = std::move(arg);
    return Init_FeatureKeypoints_y(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_cy
{
public:
  explicit Init_FeatureKeypoints_cy(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_x cy(::woodland_navigation::msg::FeatureKeypoints::_cy_type arg)
  {
    msg_.cy = std::move(arg);
    return Init_FeatureKeypoints_x(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_cx
{
public:
  explicit Init_FeatureKeypoints_cx(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_cy cx(::woodland_navigation::msg::FeatureKeypoints::_cx_type arg)
  {
    msg_.cx = std::move(arg);
    return Init_FeatureKeypoints_cy(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_fy
{
public:
  explicit Init_FeatureKeypoints_fy(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_cx fy(::woodland_navigation::msg::FeatureKeypoints::_fy_type arg)
  {
    msg_.fy = std::move(arg);
    return Init_FeatureKeypoints_cx(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_fx
{
public:
  explicit Init_FeatureKeypoints_fx(::woodland_navigation::msg::FeatureKeypoints & msg)
  : msg_(msg)
  {}
  Init_FeatureKeypoints_fy fx(::woodland_navigation::msg::FeatureKeypoints::_fx_type arg)
  {
    msg_.fx = std::move(arg);
    return Init_FeatureKeypoints_fy(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

class Init_FeatureKeypoints_header
{
public:
  Init_FeatureKeypoints_header()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_FeatureKeypoints_fx header(::woodland_navigation::msg::FeatureKeypoints::_header_type arg)
  {
    msg_.header = std::move(arg);
    return Init_FeatureKeypoints_fx(msg_);
  }

private:
  ::woodland_navigation::msg::FeatureKeypoints msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::woodland_navigation::msg::FeatureKeypoints>()
{
  return woodland_navigation::msg::builder::Init_FeatureKeypoints_header();
}

}  // namespace woodland_navigation

#endif  // WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__BUILDER_HPP_
