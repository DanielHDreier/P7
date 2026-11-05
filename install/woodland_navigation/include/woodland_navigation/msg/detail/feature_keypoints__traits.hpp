// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from woodland_navigation:msg/FeatureKeypoints.idl
// generated code does not contain a copyright notice

#ifndef WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__TRAITS_HPP_
#define WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__TRAITS_HPP_

#include "woodland_navigation/msg/detail/feature_keypoints__struct.hpp"
#include <rosidl_runtime_cpp/traits.hpp>
#include <stdint.h>
#include <type_traits>

// Include directives for member types
// Member 'header'
#include "std_msgs/msg/detail/header__traits.hpp"

namespace rosidl_generator_traits
{

template<>
inline const char * data_type<woodland_navigation::msg::FeatureKeypoints>()
{
  return "woodland_navigation::msg::FeatureKeypoints";
}

template<>
inline const char * name<woodland_navigation::msg::FeatureKeypoints>()
{
  return "woodland_navigation/msg/FeatureKeypoints";
}

template<>
struct has_fixed_size<woodland_navigation::msg::FeatureKeypoints>
  : std::integral_constant<bool, false> {};

template<>
struct has_bounded_size<woodland_navigation::msg::FeatureKeypoints>
  : std::integral_constant<bool, false> {};

template<>
struct is_message<woodland_navigation::msg::FeatureKeypoints>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__TRAITS_HPP_
