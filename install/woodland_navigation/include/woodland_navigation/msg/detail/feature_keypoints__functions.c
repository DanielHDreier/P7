// generated from rosidl_generator_c/resource/idl__functions.c.em
// with input from woodland_navigation:msg/FeatureKeypoints.idl
// generated code does not contain a copyright notice
#include "woodland_navigation/msg/detail/feature_keypoints__functions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "rcutils/allocator.h"


// Include directives for member types
// Member `header`
#include "std_msgs/msg/detail/header__functions.h"
// Member `x`
// Member `y`
// Member `size`
// Member `angle`
// Member `response`
// Member `x_3d`
// Member `y_3d`
// Member `z_3d`
// Member `descriptors`
#include "rosidl_runtime_c/primitives_sequence_functions.h"

bool
woodland_navigation__msg__FeatureKeypoints__init(woodland_navigation__msg__FeatureKeypoints * msg)
{
  if (!msg) {
    return false;
  }
  // header
  if (!std_msgs__msg__Header__init(&msg->header)) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
    return false;
  }
  // fx
  // fy
  // cx
  // cy
  // x
  if (!rosidl_runtime_c__float__Sequence__init(&msg->x, 0)) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
    return false;
  }
  // y
  if (!rosidl_runtime_c__float__Sequence__init(&msg->y, 0)) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
    return false;
  }
  // size
  if (!rosidl_runtime_c__float__Sequence__init(&msg->size, 0)) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
    return false;
  }
  // angle
  if (!rosidl_runtime_c__float__Sequence__init(&msg->angle, 0)) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
    return false;
  }
  // response
  if (!rosidl_runtime_c__float__Sequence__init(&msg->response, 0)) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
    return false;
  }
  // x_3d
  if (!rosidl_runtime_c__float__Sequence__init(&msg->x_3d, 0)) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
    return false;
  }
  // y_3d
  if (!rosidl_runtime_c__float__Sequence__init(&msg->y_3d, 0)) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
    return false;
  }
  // z_3d
  if (!rosidl_runtime_c__float__Sequence__init(&msg->z_3d, 0)) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
    return false;
  }
  // descriptors
  if (!rosidl_runtime_c__float__Sequence__init(&msg->descriptors, 0)) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
    return false;
  }
  // descriptor_rows
  // descriptor_cols
  return true;
}

void
woodland_navigation__msg__FeatureKeypoints__fini(woodland_navigation__msg__FeatureKeypoints * msg)
{
  if (!msg) {
    return;
  }
  // header
  std_msgs__msg__Header__fini(&msg->header);
  // fx
  // fy
  // cx
  // cy
  // x
  rosidl_runtime_c__float__Sequence__fini(&msg->x);
  // y
  rosidl_runtime_c__float__Sequence__fini(&msg->y);
  // size
  rosidl_runtime_c__float__Sequence__fini(&msg->size);
  // angle
  rosidl_runtime_c__float__Sequence__fini(&msg->angle);
  // response
  rosidl_runtime_c__float__Sequence__fini(&msg->response);
  // x_3d
  rosidl_runtime_c__float__Sequence__fini(&msg->x_3d);
  // y_3d
  rosidl_runtime_c__float__Sequence__fini(&msg->y_3d);
  // z_3d
  rosidl_runtime_c__float__Sequence__fini(&msg->z_3d);
  // descriptors
  rosidl_runtime_c__float__Sequence__fini(&msg->descriptors);
  // descriptor_rows
  // descriptor_cols
}

bool
woodland_navigation__msg__FeatureKeypoints__are_equal(const woodland_navigation__msg__FeatureKeypoints * lhs, const woodland_navigation__msg__FeatureKeypoints * rhs)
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
  // fx
  if (lhs->fx != rhs->fx) {
    return false;
  }
  // fy
  if (lhs->fy != rhs->fy) {
    return false;
  }
  // cx
  if (lhs->cx != rhs->cx) {
    return false;
  }
  // cy
  if (lhs->cy != rhs->cy) {
    return false;
  }
  // x
  if (!rosidl_runtime_c__float__Sequence__are_equal(
      &(lhs->x), &(rhs->x)))
  {
    return false;
  }
  // y
  if (!rosidl_runtime_c__float__Sequence__are_equal(
      &(lhs->y), &(rhs->y)))
  {
    return false;
  }
  // size
  if (!rosidl_runtime_c__float__Sequence__are_equal(
      &(lhs->size), &(rhs->size)))
  {
    return false;
  }
  // angle
  if (!rosidl_runtime_c__float__Sequence__are_equal(
      &(lhs->angle), &(rhs->angle)))
  {
    return false;
  }
  // response
  if (!rosidl_runtime_c__float__Sequence__are_equal(
      &(lhs->response), &(rhs->response)))
  {
    return false;
  }
  // x_3d
  if (!rosidl_runtime_c__float__Sequence__are_equal(
      &(lhs->x_3d), &(rhs->x_3d)))
  {
    return false;
  }
  // y_3d
  if (!rosidl_runtime_c__float__Sequence__are_equal(
      &(lhs->y_3d), &(rhs->y_3d)))
  {
    return false;
  }
  // z_3d
  if (!rosidl_runtime_c__float__Sequence__are_equal(
      &(lhs->z_3d), &(rhs->z_3d)))
  {
    return false;
  }
  // descriptors
  if (!rosidl_runtime_c__float__Sequence__are_equal(
      &(lhs->descriptors), &(rhs->descriptors)))
  {
    return false;
  }
  // descriptor_rows
  if (lhs->descriptor_rows != rhs->descriptor_rows) {
    return false;
  }
  // descriptor_cols
  if (lhs->descriptor_cols != rhs->descriptor_cols) {
    return false;
  }
  return true;
}

bool
woodland_navigation__msg__FeatureKeypoints__copy(
  const woodland_navigation__msg__FeatureKeypoints * input,
  woodland_navigation__msg__FeatureKeypoints * output)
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
  // fx
  output->fx = input->fx;
  // fy
  output->fy = input->fy;
  // cx
  output->cx = input->cx;
  // cy
  output->cy = input->cy;
  // x
  if (!rosidl_runtime_c__float__Sequence__copy(
      &(input->x), &(output->x)))
  {
    return false;
  }
  // y
  if (!rosidl_runtime_c__float__Sequence__copy(
      &(input->y), &(output->y)))
  {
    return false;
  }
  // size
  if (!rosidl_runtime_c__float__Sequence__copy(
      &(input->size), &(output->size)))
  {
    return false;
  }
  // angle
  if (!rosidl_runtime_c__float__Sequence__copy(
      &(input->angle), &(output->angle)))
  {
    return false;
  }
  // response
  if (!rosidl_runtime_c__float__Sequence__copy(
      &(input->response), &(output->response)))
  {
    return false;
  }
  // x_3d
  if (!rosidl_runtime_c__float__Sequence__copy(
      &(input->x_3d), &(output->x_3d)))
  {
    return false;
  }
  // y_3d
  if (!rosidl_runtime_c__float__Sequence__copy(
      &(input->y_3d), &(output->y_3d)))
  {
    return false;
  }
  // z_3d
  if (!rosidl_runtime_c__float__Sequence__copy(
      &(input->z_3d), &(output->z_3d)))
  {
    return false;
  }
  // descriptors
  if (!rosidl_runtime_c__float__Sequence__copy(
      &(input->descriptors), &(output->descriptors)))
  {
    return false;
  }
  // descriptor_rows
  output->descriptor_rows = input->descriptor_rows;
  // descriptor_cols
  output->descriptor_cols = input->descriptor_cols;
  return true;
}

woodland_navigation__msg__FeatureKeypoints *
woodland_navigation__msg__FeatureKeypoints__create()
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  woodland_navigation__msg__FeatureKeypoints * msg = (woodland_navigation__msg__FeatureKeypoints *)allocator.allocate(sizeof(woodland_navigation__msg__FeatureKeypoints), allocator.state);
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(woodland_navigation__msg__FeatureKeypoints));
  bool success = woodland_navigation__msg__FeatureKeypoints__init(msg);
  if (!success) {
    allocator.deallocate(msg, allocator.state);
    return NULL;
  }
  return msg;
}

void
woodland_navigation__msg__FeatureKeypoints__destroy(woodland_navigation__msg__FeatureKeypoints * msg)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (msg) {
    woodland_navigation__msg__FeatureKeypoints__fini(msg);
  }
  allocator.deallocate(msg, allocator.state);
}


bool
woodland_navigation__msg__FeatureKeypoints__Sequence__init(woodland_navigation__msg__FeatureKeypoints__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  woodland_navigation__msg__FeatureKeypoints * data = NULL;

  if (size) {
    data = (woodland_navigation__msg__FeatureKeypoints *)allocator.zero_allocate(size, sizeof(woodland_navigation__msg__FeatureKeypoints), allocator.state);
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = woodland_navigation__msg__FeatureKeypoints__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        woodland_navigation__msg__FeatureKeypoints__fini(&data[i - 1]);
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
woodland_navigation__msg__FeatureKeypoints__Sequence__fini(woodland_navigation__msg__FeatureKeypoints__Sequence * array)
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
      woodland_navigation__msg__FeatureKeypoints__fini(&array->data[i]);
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

woodland_navigation__msg__FeatureKeypoints__Sequence *
woodland_navigation__msg__FeatureKeypoints__Sequence__create(size_t size)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  woodland_navigation__msg__FeatureKeypoints__Sequence * array = (woodland_navigation__msg__FeatureKeypoints__Sequence *)allocator.allocate(sizeof(woodland_navigation__msg__FeatureKeypoints__Sequence), allocator.state);
  if (!array) {
    return NULL;
  }
  bool success = woodland_navigation__msg__FeatureKeypoints__Sequence__init(array, size);
  if (!success) {
    allocator.deallocate(array, allocator.state);
    return NULL;
  }
  return array;
}

void
woodland_navigation__msg__FeatureKeypoints__Sequence__destroy(woodland_navigation__msg__FeatureKeypoints__Sequence * array)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (array) {
    woodland_navigation__msg__FeatureKeypoints__Sequence__fini(array);
  }
  allocator.deallocate(array, allocator.state);
}

bool
woodland_navigation__msg__FeatureKeypoints__Sequence__are_equal(const woodland_navigation__msg__FeatureKeypoints__Sequence * lhs, const woodland_navigation__msg__FeatureKeypoints__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!woodland_navigation__msg__FeatureKeypoints__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
woodland_navigation__msg__FeatureKeypoints__Sequence__copy(
  const woodland_navigation__msg__FeatureKeypoints__Sequence * input,
  woodland_navigation__msg__FeatureKeypoints__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    const size_t allocation_size =
      input->size * sizeof(woodland_navigation__msg__FeatureKeypoints);
    woodland_navigation__msg__FeatureKeypoints * data =
      (woodland_navigation__msg__FeatureKeypoints *)realloc(output->data, allocation_size);
    if (!data) {
      return false;
    }
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!woodland_navigation__msg__FeatureKeypoints__init(&data[i])) {
        /* free currently allocated and return false */
        for (; i-- > output->capacity; ) {
          woodland_navigation__msg__FeatureKeypoints__fini(&data[i]);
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
    if (!woodland_navigation__msg__FeatureKeypoints__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}
