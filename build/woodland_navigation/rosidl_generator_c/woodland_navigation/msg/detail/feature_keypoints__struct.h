// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from woodland_navigation:msg/FeatureKeypoints.idl
// generated code does not contain a copyright notice

#ifndef WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__STRUCT_H_
#define WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__STRUCT_H_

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
// Member 'x'
// Member 'y'
// Member 'size'
// Member 'angle'
// Member 'response'
// Member 'x_3d'
// Member 'y_3d'
// Member 'z_3d'
// Member 'descriptors'
#include "rosidl_runtime_c/primitives_sequence.h"

// Struct defined in msg/FeatureKeypoints in the package woodland_navigation.
typedef struct woodland_navigation__msg__FeatureKeypoints
{
  std_msgs__msg__Header header;
  float fx;
  float fy;
  float cx;
  float cy;
  rosidl_runtime_c__float__Sequence x;
  rosidl_runtime_c__float__Sequence y;
  rosidl_runtime_c__float__Sequence size;
  rosidl_runtime_c__float__Sequence angle;
  rosidl_runtime_c__float__Sequence response;
  rosidl_runtime_c__float__Sequence x_3d;
  rosidl_runtime_c__float__Sequence y_3d;
  rosidl_runtime_c__float__Sequence z_3d;
  rosidl_runtime_c__float__Sequence descriptors;
  uint32_t descriptor_rows;
  uint32_t descriptor_cols;
} woodland_navigation__msg__FeatureKeypoints;

// Struct for a sequence of woodland_navigation__msg__FeatureKeypoints.
typedef struct woodland_navigation__msg__FeatureKeypoints__Sequence
{
  woodland_navigation__msg__FeatureKeypoints * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} woodland_navigation__msg__FeatureKeypoints__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__STRUCT_H_
