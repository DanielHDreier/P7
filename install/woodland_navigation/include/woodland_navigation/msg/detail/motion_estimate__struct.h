// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from woodland_navigation:msg/MotionEstimate.idl
// generated code does not contain a copyright notice

#ifndef WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__STRUCT_H_
#define WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

// Include directives for member types
// Member 'header'
#include "std_msgs/msg/detail/header__struct.h"

// Struct defined in msg/MotionEstimate in the package woodland_navigation.
typedef struct woodland_navigation__msg__MotionEstimate
{
  std_msgs__msg__Header header;
  double dx;
  double dy;
  double dz;
  double vx;
  double vy;
  double vz;
  double t_start;
  double t_end;
  uint32_t inlier_count;
  bool valid;
  double covariance[36];
} woodland_navigation__msg__MotionEstimate;

// Struct for a sequence of woodland_navigation__msg__MotionEstimate.
typedef struct woodland_navigation__msg__MotionEstimate__Sequence
{
  woodland_navigation__msg__MotionEstimate * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} woodland_navigation__msg__MotionEstimate__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__STRUCT_H_
