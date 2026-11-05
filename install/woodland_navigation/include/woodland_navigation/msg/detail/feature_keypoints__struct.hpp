// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from woodland_navigation:msg/FeatureKeypoints.idl
// generated code does not contain a copyright notice

#ifndef WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__STRUCT_HPP_
#define WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__STRUCT_HPP_

#include <rosidl_runtime_cpp/bounded_vector.hpp>
#include <rosidl_runtime_cpp/message_initialization.hpp>
#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <vector>


// Include directives for member types
// Member 'header'
#include "std_msgs/msg/detail/header__struct.hpp"

#ifndef _WIN32
# define DEPRECATED__woodland_navigation__msg__FeatureKeypoints __attribute__((deprecated))
#else
# define DEPRECATED__woodland_navigation__msg__FeatureKeypoints __declspec(deprecated)
#endif

namespace woodland_navigation
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct FeatureKeypoints_
{
  using Type = FeatureKeypoints_<ContainerAllocator>;

  explicit FeatureKeypoints_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : header(_init)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->fx = 0.0f;
      this->fy = 0.0f;
      this->cx = 0.0f;
      this->cy = 0.0f;
      this->descriptor_rows = 0ul;
      this->descriptor_cols = 0ul;
    }
  }

  explicit FeatureKeypoints_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : header(_alloc, _init)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->fx = 0.0f;
      this->fy = 0.0f;
      this->cx = 0.0f;
      this->cy = 0.0f;
      this->descriptor_rows = 0ul;
      this->descriptor_cols = 0ul;
    }
  }

  // field types and members
  using _header_type =
    std_msgs::msg::Header_<ContainerAllocator>;
  _header_type header;
  using _fx_type =
    float;
  _fx_type fx;
  using _fy_type =
    float;
  _fy_type fy;
  using _cx_type =
    float;
  _cx_type cx;
  using _cy_type =
    float;
  _cy_type cy;
  using _x_type =
    std::vector<float, typename ContainerAllocator::template rebind<float>::other>;
  _x_type x;
  using _y_type =
    std::vector<float, typename ContainerAllocator::template rebind<float>::other>;
  _y_type y;
  using _size_type =
    std::vector<float, typename ContainerAllocator::template rebind<float>::other>;
  _size_type size;
  using _angle_type =
    std::vector<float, typename ContainerAllocator::template rebind<float>::other>;
  _angle_type angle;
  using _response_type =
    std::vector<float, typename ContainerAllocator::template rebind<float>::other>;
  _response_type response;
  using _x_3d_type =
    std::vector<float, typename ContainerAllocator::template rebind<float>::other>;
  _x_3d_type x_3d;
  using _y_3d_type =
    std::vector<float, typename ContainerAllocator::template rebind<float>::other>;
  _y_3d_type y_3d;
  using _z_3d_type =
    std::vector<float, typename ContainerAllocator::template rebind<float>::other>;
  _z_3d_type z_3d;
  using _descriptors_type =
    std::vector<float, typename ContainerAllocator::template rebind<float>::other>;
  _descriptors_type descriptors;
  using _descriptor_rows_type =
    uint32_t;
  _descriptor_rows_type descriptor_rows;
  using _descriptor_cols_type =
    uint32_t;
  _descriptor_cols_type descriptor_cols;

  // setters for named parameter idiom
  Type & set__header(
    const std_msgs::msg::Header_<ContainerAllocator> & _arg)
  {
    this->header = _arg;
    return *this;
  }
  Type & set__fx(
    const float & _arg)
  {
    this->fx = _arg;
    return *this;
  }
  Type & set__fy(
    const float & _arg)
  {
    this->fy = _arg;
    return *this;
  }
  Type & set__cx(
    const float & _arg)
  {
    this->cx = _arg;
    return *this;
  }
  Type & set__cy(
    const float & _arg)
  {
    this->cy = _arg;
    return *this;
  }
  Type & set__x(
    const std::vector<float, typename ContainerAllocator::template rebind<float>::other> & _arg)
  {
    this->x = _arg;
    return *this;
  }
  Type & set__y(
    const std::vector<float, typename ContainerAllocator::template rebind<float>::other> & _arg)
  {
    this->y = _arg;
    return *this;
  }
  Type & set__size(
    const std::vector<float, typename ContainerAllocator::template rebind<float>::other> & _arg)
  {
    this->size = _arg;
    return *this;
  }
  Type & set__angle(
    const std::vector<float, typename ContainerAllocator::template rebind<float>::other> & _arg)
  {
    this->angle = _arg;
    return *this;
  }
  Type & set__response(
    const std::vector<float, typename ContainerAllocator::template rebind<float>::other> & _arg)
  {
    this->response = _arg;
    return *this;
  }
  Type & set__x_3d(
    const std::vector<float, typename ContainerAllocator::template rebind<float>::other> & _arg)
  {
    this->x_3d = _arg;
    return *this;
  }
  Type & set__y_3d(
    const std::vector<float, typename ContainerAllocator::template rebind<float>::other> & _arg)
  {
    this->y_3d = _arg;
    return *this;
  }
  Type & set__z_3d(
    const std::vector<float, typename ContainerAllocator::template rebind<float>::other> & _arg)
  {
    this->z_3d = _arg;
    return *this;
  }
  Type & set__descriptors(
    const std::vector<float, typename ContainerAllocator::template rebind<float>::other> & _arg)
  {
    this->descriptors = _arg;
    return *this;
  }
  Type & set__descriptor_rows(
    const uint32_t & _arg)
  {
    this->descriptor_rows = _arg;
    return *this;
  }
  Type & set__descriptor_cols(
    const uint32_t & _arg)
  {
    this->descriptor_cols = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator> *;
  using ConstRawPtr =
    const woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__woodland_navigation__msg__FeatureKeypoints
    std::shared_ptr<woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__woodland_navigation__msg__FeatureKeypoints
    std::shared_ptr<woodland_navigation::msg::FeatureKeypoints_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const FeatureKeypoints_ & other) const
  {
    if (this->header != other.header) {
      return false;
    }
    if (this->fx != other.fx) {
      return false;
    }
    if (this->fy != other.fy) {
      return false;
    }
    if (this->cx != other.cx) {
      return false;
    }
    if (this->cy != other.cy) {
      return false;
    }
    if (this->x != other.x) {
      return false;
    }
    if (this->y != other.y) {
      return false;
    }
    if (this->size != other.size) {
      return false;
    }
    if (this->angle != other.angle) {
      return false;
    }
    if (this->response != other.response) {
      return false;
    }
    if (this->x_3d != other.x_3d) {
      return false;
    }
    if (this->y_3d != other.y_3d) {
      return false;
    }
    if (this->z_3d != other.z_3d) {
      return false;
    }
    if (this->descriptors != other.descriptors) {
      return false;
    }
    if (this->descriptor_rows != other.descriptor_rows) {
      return false;
    }
    if (this->descriptor_cols != other.descriptor_cols) {
      return false;
    }
    return true;
  }
  bool operator!=(const FeatureKeypoints_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct FeatureKeypoints_

// alias to use template instance with default allocator
using FeatureKeypoints =
  woodland_navigation::msg::FeatureKeypoints_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace woodland_navigation

#endif  // WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__STRUCT_HPP_
