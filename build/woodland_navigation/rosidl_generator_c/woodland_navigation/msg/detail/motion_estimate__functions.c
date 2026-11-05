// generated from rosidl_generator_c/resource/idl__functions.c.em
// with input from woodland_navigation:msg/MotionEstimate.idl
// generated code does not contain a copyright notice
#include "woodland_navigation/msg/detail/motion_estimate__functions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "rcutils/allocator.h"


// Include directives for member types
// Member `header`
#include "std_msgs/msg/detail/header__functions.h"

bool
woodland_navigation__msg__MotionEstimate__init(woodland_navigation__msg__MotionEstimate * msg)
{
  if (!msg) {
    return false;
  }
  // header
  if (!std_msgs__msg__Header__init(&msg->header)) {
    woodland_navigation__msg__MotionEstimate__fini(msg);
    return false;
  }
  // dx
  // dy
  // dz
  // vx
  // vy
  // vz
  // t_start
  // t_end
  // inlier_count
  // valid
  // covariance
  return true;
}

void
woodland_navigation__msg__MotionEstimate__fini(woodland_navigation__msg__MotionEstimate * msg)
{
  if (!msg) {
    return;
  }
  // header
  std_msgs__msg__Header__fini(&msg->header);
  // dx
  // dy
  // dz
  // vx
  // vy
  // vz
  // t_start
  // t_end
  // inlier_count
  // valid
  // covariance
}

bool
woodland_navigation__msg__MotionEstimate__are_equal(const woodland_navigation__msg__MotionEstimate * lhs, const woodland_navigation__msg__MotionEstimate * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  // header
  if (!std_msgs__msg__Header__are_equal(
      &(lhs->header), &(rhs->header)))
  {
    return false;
  }
  // dx
  if (lhs->dx != rhs->dx) {
    return false;
  }
  // dy
  if (lhs->dy != rhs->dy) {
    return false;
  }
  // dz
  if (lhs->dz != rhs->dz) {
    return false;
  }
  // vx
  if (lhs->vx != rhs->vx) {
    return false;
  }
  // vy
  if (lhs->vy != rhs->vy) {
    return false;
  }
  // vz
  if (lhs->vz != rhs->vz) {
    return false;
  }
  // t_start
  if (lhs->t_start != rhs->t_start) {
    return false;
  }
  // t_end
  if (lhs->t_end != rhs->t_end) {
    return false;
  }
  // inlier_count
  if (lhs->inlier_count != rhs->inlier_count) {
    return false;
  }
  // valid
  if (lhs->valid != rhs->valid) {
    return false;
  }
  // covariance
  for (size_t i = 0; i < 36; ++i) {
    if (lhs->covariance[i] != rhs->covariance[i]) {
      return false;
    }
  }
  return true;
}

bool
woodland_navigation__msg__MotionEstimate__copy(
  const woodland_navigation__msg__MotionEstimate * input,
  woodland_navigation__msg__MotionEstimate * output)
{
  if (!input || !output) {
    return false;
  }
  // header
  if (!std_msgs__msg__Header__copy(
      &(input->header), &(output->header)))
  {
    return false;
  }
  // dx
  output->dx = input->dx;
  // dy
  output->dy = input->dy;
  // dz
  output->dz = input->dz;
  // vx
  output->vx = input->vx;
  // vy
  output->vy = input->vy;
  // vz
  output->vz = input->vz;
  // t_start
  output->t_start = input->t_start;
  // t_end
  output->t_end = input->t_end;
  // inlier_count
  output->inlier_count = input->inlier_count;
  // valid
  output->valid = input->valid;
  // covariance
  for (size_t i = 0; i < 36; ++i) {
    output->covariance[i] = input->covariance[i];
  }
  return true;
}

woodland_navigation__msg__MotionEstimate *
woodland_navigation__msg__MotionEstimate__create()
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  woodland_navigation__msg__MotionEstimate * msg = (woodland_navigation__msg__MotionEstimate *)allocator.allocate(sizeof(woodland_navigation__msg__MotionEstimate), allocator.state);
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(woodland_navigation__msg__MotionEstimate));
  bool success = woodland_navigation__msg__MotionEstimate__init(msg);
  if (!success) {
    allocator.deallocate(msg, allocator.state);
    return NULL;
  }
  return msg;
}

void
woodland_navigation__msg__MotionEstimate__destroy(woodland_navigation__msg__MotionEstimate * msg)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (msg) {
    woodland_navigation__msg__MotionEstimate__fini(msg);
  }
  allocator.deallocate(msg, allocator.state);
}


bool
woodland_navigation__msg__MotionEstimate__Sequence__init(woodland_navigation__msg__MotionEstimate__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  woodland_navigation__msg__MotionEstimate * data = NULL;

  if (size) {
    data = (woodland_navigation__msg__MotionEstimate *)allocator.zero_allocate(size, sizeof(woodland_navigation__msg__MotionEstimate), allocator.state);
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = woodland_navigation__msg__MotionEstimate__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        woodland_navigation__msg__MotionEstimate__fini(&data[i - 1]);
      }
      allocator.deallocate(data, allocator.state);
      return false;
    }
  }
  array->data = data;
  array->size = size;
  array->capacity = size;
  return true;
}

void
woodland_navigation__msg__MotionEstimate__Sequence__fini(woodland_navigation__msg__MotionEstimate__Sequence * array)
{
  if (!array) {
    return;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();

  if (array->data) {
    // ensure that data and capacity values are consistent
    assert(array->capacity > 0);
    // finalize all array elements
    for (size_t i = 0; i < array->capacity; ++i) {
      woodland_navigation__msg__MotionEstimate__fini(&array->data[i]);
    }
    allocator.deallocate(array->data, allocator.state);
    array->data = NULL;
    array->size = 0;
    array->capacity = 0;
  } else {
    // ensure that data, size, and capacity values are consistent
    assert(0 == array->size);
    assert(0 == array->capacity);
  }
}

woodland_navigation__msg__MotionEstimate__Sequence *
woodland_navigation__msg__MotionEstimate__Sequence__create(size_t size)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  woodland_navigation__msg__MotionEstimate__Sequence * array = (woodland_navigation__msg__MotionEstimate__Sequence *)allocator.allocate(sizeof(woodland_navigation__msg__MotionEstimate__Sequence), allocator.state);
  if (!array) {
    return NULL;
  }
  bool success = woodland_navigation__msg__MotionEstimate__Sequence__init(array, size);
  if (!success) {
    allocator.deallocate(array, allocator.state);
    return NULL;
  }
  return array;
}

void
woodland_navigation__msg__MotionEstimate__Sequence__destroy(woodland_navigation__msg__MotionEstimate__Sequence * array)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (array) {
    woodland_navigation__msg__MotionEstimate__Sequence__fini(array);
  }
  allocator.deallocate(array, allocator.state);
}

bool
woodland_navigation__msg__MotionEstimate__Sequence__are_equal(const woodland_navigation__msg__MotionEstimate__Sequence * lhs, const woodland_navigation__msg__MotionEstimate__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!woodland_navigation__msg__MotionEstimate__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
woodland_navigation__msg__MotionEstimate__Sequence__copy(
  const woodland_navigation__msg__MotionEstimate__Sequence * input,
  woodland_navigation__msg__MotionEstimate__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    const size_t allocation_size =
      input->size * sizeof(woodland_navigation__msg__MotionEstimate);
    woodland_navigation__msg__MotionEstimate * data =
      (woodland_navigation__msg__MotionEstimate *)realloc(output->data, allocation_size);
    if (!data) {
      return false;
    }
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!woodland_navigation__msg__MotionEstimate__init(&data[i])) {
        /* free currently allocated and return false */
        for (; i-- > output->capacity; ) {
          woodland_navigation__msg__MotionEstimate__fini(&data[i]);
        }
        free(data);
        return false;
      }
    }
    output->data = data;
    output->capacity = input->size;
  }
  output->size = input->size;
  for (size_t i = 0; i < input->size; ++i) {
    if (!woodland_navigation__msg__MotionEstimate__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}
