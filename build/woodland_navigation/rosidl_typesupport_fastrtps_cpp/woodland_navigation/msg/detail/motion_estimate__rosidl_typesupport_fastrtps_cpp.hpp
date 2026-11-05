// generated from rosidl_typesupport_fastrtps_cpp/resource/idl__rosidl_typesupport_fastrtps_cpp.hpp.em
// with input from woodland_navigation:msg/MotionEstimate.idl
// generated code does not contain a copyright notice

#ifndef WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__ROSIDL_TYPESUPPORT_FASTRTPS_CPP_HPP_
#define WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__ROSIDL_TYPESUPPORT_FASTRTPS_CPP_HPP_

#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_interface/macros.h"
#include "woodland_navigation/msg/rosidl_typesupport_fastrtps_cpp__visibility_control.h"
#include "woodland_navigation/msg/detail/motion_estimate__struct.hpp"

#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wunused-parameter"
# ifdef __clang__
#  pragma clang diagnostic ignored "-Wdeprecated-register"
#  pragma clang diagnostic ignored "-Wreturn-type-c-linkage"
# endif
#endif
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif

#include "fastcdr/Cdr.h"

namespace woodland_navigation
{

namespace msg
{

namespace typesupport_fastrtps_cpp
{

bool
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_woodland_navigation
cdr_serialize(
  const woodland_navigation::msg::MotionEstimate & ros_message,
  eprosima::fastcdr::Cdr & cdr);

bool
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_woodland_navigation
cdr_deserialize(
  eprosima::fastcdr::Cdr & cdr,
  woodland_navigation::msg::MotionEstimate & ros_message);

size_t
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_woodland_navigation
get_serialized_size(
  const woodland_navigation::msg::MotionEstimate & ros_message,
  size_t current_alignment);

size_t
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_woodland_navigation
max_serialized_size_MotionEstimate(
  bool & full_bounded,
  size_t current_alignment);

}  // namespace typesupport_fastrtps_cpp

}  // namespace msg

}  // namespace woodland_navigation

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_woodland_navigation
const rosidl_message_type_support_t *
  ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_fastrtps_cpp, woodland_navigation, msg, MotionEstimate)();

#ifdef __cplusplus
}
#endif

#endif  // WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__ROSIDL_TYPESUPPORT_FASTRTPS_CPP_HPP_
