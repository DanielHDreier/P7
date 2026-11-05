// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from woodland_navigation:msg/MotionEstimate.idl
// generated code does not contain a copyright notice

#ifndef WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__STRUCT_HPP_
#define WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__STRUCT_HPP_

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
# define DEPRECATED__woodland_navigation__msg__MotionEstimate __attribute__((deprecated))
#else
# define DEPRECATED__woodland_navigation__msg__MotionEstimate __declspec(deprecated)
#endif

namespace woodland_navigation
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct MotionEstimate_
{
  using Type = MotionEstimate_<ContainerAllocator>;

  explicit MotionEstimate_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : header(_init)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->dx = 0.0;
      this->dy = 0.0;
      this->dz = 0.0;
      this->vx = 0.0;
      this->vy = 0.0;
      this->vz = 0.0;
      this->t_start = 0.0;
      this->t_end = 0.0;
      this->inlier_count = 0ul;
      this->valid = false;
      std::fill<typename std::array<double, 36>::iterator, double>(this->covariance.begin(), this->covariance.end(), 0.0);
    }
  }

  explicit MotionEstimate_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : header(_alloc, _init),
    covariance(_alloc)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->dx = 0.0;
      this->dy = 0.0;
      this->dz = 0.0;
      this->vx = 0.0;
      this->vy = 0.0;
      this->vz = 0.0;
      this->t_start = 0.0;
      this->t_end = 0.0;
      this->inlier_count = 0ul;
      this->valid = false;
      std::fill<typename std::array<double, 36>::iterator, double>(this->covariance.begin(), this->covariance.end(), 0.0);
    }
  }

  // field types and members
  using _header_type =
    std_msgs::msg::Header_<ContainerAllocator>;
  _header_type header;
  using _dx_type =
    double;
  _dx_type dx;
  using _dy_type =
    double;
  _dy_type dy;
  using _dz_type =
    double;
  _dz_type dz;
  using _vx_type =
    double;
  _vx_type vx;
  using _vy_type =
    double;
  _vy_type vy;
  using _vz_type =
    double;
  _vz_type vz;
  using _t_start_type =
    double;
  _t_start_type t_start;
  using _t_end_type =
    double;
  _t_end_type t_end;
  using _inlier_count_type =
    uint32_t;
  _inlier_count_type inlier_count;
  using _valid_type =
    bool;
  _valid_type valid;
  using _covariance_type =
    std::array<double, 36>;
  _covariance_type covariance;

  // setters for named parameter idiom
  Type & set__header(
    const std_msgs::msg::Header_<ContainerAllocator> & _arg)
  {
    this->header = _arg;
    return *this;
  }
  Type & set__dx(
    const double & _arg)
  {
    this->dx = _arg;
    return *this;
  }
  Type & set__dy(
    const double & _arg)
  {
    this->dy = _arg;
    return *this;
  }
  Type & set__dz(
    const double & _arg)
  {
    this->dz = _arg;
    return *this;
  }
  Type & set__vx(
    const double & _arg)
  {
    this->vx = _arg;
    return *this;
  }
  Type & set__vy(
    const double & _arg)
  {
    this->vy = _arg;
    return *this;
  }
  Type & set__vz(
    const double & _arg)
  {
    this->vz = _arg;
    return *this;
  }
  Type & set__t_start(
    const double & _arg)
  {
    this->t_start = _arg;
    return *this;
  }
  Type & set__t_end(
    const double & _arg)
  {
    this->t_end = _arg;
    return *this;
  }
  Type & set__inlier_count(
    const uint32_t & _arg)
  {
    this->inlier_count = _arg;
    return *this;
  }
  Type & set__valid(
    const bool & _arg)
  {
    this->valid = _arg;
    return *this;
  }
  Type & set__covariance(
    const std::array<double, 36> & _arg)
  {
    this->covariance = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    woodland_navigation::msg::MotionEstimate_<ContainerAllocator> *;
  using ConstRawPtr =
    const woodland_navigation::msg::MotionEstimate_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<woodland_navigation::msg::MotionEstimate_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<woodland_navigation::msg::MotionEstimate_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      woodland_navigation::msg::MotionEstimate_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<woodland_navigation::msg::MotionEstimate_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      woodland_navigation::msg::MotionEstimate_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<woodland_navigation::msg::MotionEstimate_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<woodland_navigation::msg::MotionEstimate_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<woodland_navigation::msg::MotionEstimate_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__woodland_navigation__msg__MotionEstimate
    std::shared_ptr<woodland_navigation::msg::MotionEstimate_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__woodland_navigation__msg__MotionEstimate
    std::shared_ptr<woodland_navigation::msg::MotionEstimate_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const MotionEstimate_ & other) const
  {
    if (this->header != other.header) {
      return false;
    }
    if (this->dx != other.dx) {
      return false;
    }
    if (this->dy != other.dy) {
      return false;
    }
    if (this->dz != other.dz) {
      return false;
    }
    if (this->vx != other.vx) {
      return false;
    }
    if (this->vy != other.vy) {
      return false;
    }
    if (this->vz != other.vz) {
      return false;
    }
    if (this->t_start != other.t_start) {
      return false;
    }
    if (this->t_end != other.t_end) {
      return false;
    }
    if (this->inlier_count != other.inlier_count) {
      return false;
    }
    if (this->valid != other.valid) {
      return false;
    }
    if (this->covariance != other.covariance) {
      return false;
    }
    return true;
  }
  bool operator!=(const MotionEstimate_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct MotionEstimate_

// alias to use template instance with default allocator
using MotionEstimate =
  woodland_navigation::msg::MotionEstimate_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace woodland_navigation

#endif  // WOODLAND_NAVIGATION__MSG__DETAIL__MOTION_ESTIMATE__STRUCT_HPP_
