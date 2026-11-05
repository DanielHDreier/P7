// generated from rosidl_generator_c/resource/idl__functions.h.em
// with input from woodland_navigation:msg/FeatureKeypoints.idl
// generated code does not contain a copyright notice

#ifndef WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__FUNCTIONS_H_
#define WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__FUNCTIONS_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stdlib.h>

#include "rosidl_runtime_c/visibility_control.h"
#include "woodland_navigation/msg/rosidl_generator_c__visibility_control.h"

#include "woodland_navigation/msg/detail/feature_keypoints__struct.h"

/// Initialize msg/FeatureKeypoints message.
/**
 * If the init function is called twice for the same message without
 * calling fini inbetween previously allocated memory will be leaked.
 * \param[in,out] msg The previously allocated message pointer.
 * Fields without a default value will not be initialized by this function.
 * You might want to call memset(msg, 0, sizeof(
 * woodland_navigation__msg__FeatureKeypoints
 * )) before or use
 * woodland_navigation__msg__FeatureKeypoints__create()
 * to allocate and initialize the message.
 * \return true if initialization was successful, otherwise false
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
bool
woodland_navigation__msg__FeatureKeypoints__init(woodland_navigation__msg__FeatureKeypoints * msg);

/// Finalize msg/FeatureKeypoints message.
/**
 * \param[in,out] msg The allocated message pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
void
woodland_navigation__msg__FeatureKeypoints__fini(woodland_navigation__msg__FeatureKeypoints * msg);

/// Create msg/FeatureKeypoints message.
/**
 * It allocates the memory for the message, sets the memory to zero, and
 * calls
 * woodland_navigation__msg__FeatureKeypoints__init().
 * \return The pointer to the initialized message if successful,
 * otherwise NULL
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
woodland_navigation__msg__FeatureKeypoints *
woodland_navigation__msg__FeatureKeypoints__create();

/// Destroy msg/FeatureKeypoints message.
/**
 * It calls
 * woodland_navigation__msg__FeatureKeypoints__fini()
 * and frees the memory of the message.
 * \param[in,out] msg The allocated message pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
void
woodland_navigation__msg__FeatureKeypoints__destroy(woodland_navigation__msg__FeatureKeypoints * msg);

/// Check for msg/FeatureKeypoints message equality.
/**
 * \param[in] lhs The message on the left hand size of the equality operator.
 * \param[in] rhs The message on the right hand size of the equality operator.
 * \return true if messages are equal, otherwise false.
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
bool
woodland_navigation__msg__FeatureKeypoints__are_equal(const woodland_navigation__msg__FeatureKeypoints * lhs, const woodland_navigation__msg__FeatureKeypoints * rhs);

/// Copy a msg/FeatureKeypoints message.
/**
 * This functions performs a deep copy, as opposed to the shallow copy that
 * plain assignment yields.
 *
 * \param[in] input The source message pointer.
 * \param[out] output The target message pointer, which must
 *   have been initialized before calling this function.
 * \return true if successful, or false if either pointer is null
 *   or memory allocation fails.
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
bool
woodland_navigation__msg__FeatureKeypoints__copy(
  const woodland_navigation__msg__FeatureKeypoints * input,
  woodland_navigation__msg__FeatureKeypoints * output);

/// Initialize array of msg/FeatureKeypoints messages.
/**
 * It allocates the memory for the number of elements and calls
 * woodland_navigation__msg__FeatureKeypoints__init()
 * for each element of the array.
 * \param[in,out] array The allocated array pointer.
 * \param[in] size The size / capacity of the array.
 * \return true if initialization was successful, otherwise false
 * If the array pointer is valid and the size is zero it is guaranteed
 # to return true.
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
bool
woodland_navigation__msg__FeatureKeypoints__Sequence__init(woodland_navigation__msg__FeatureKeypoints__Sequence * array, size_t size);

/// Finalize array of msg/FeatureKeypoints messages.
/**
 * It calls
 * woodland_navigation__msg__FeatureKeypoints__fini()
 * for each element of the array and frees the memory for the number of
 * elements.
 * \param[in,out] array The initialized array pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
void
woodland_navigation__msg__FeatureKeypoints__Sequence__fini(woodland_navigation__msg__FeatureKeypoints__Sequence * array);

/// Create array of msg/FeatureKeypoints messages.
/**
 * It allocates the memory for the array and calls
 * woodland_navigation__msg__FeatureKeypoints__Sequence__init().
 * \param[in] size The size / capacity of the array.
 * \return The pointer to the initialized array if successful, otherwise NULL
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
woodland_navigation__msg__FeatureKeypoints__Sequence *
woodland_navigation__msg__FeatureKeypoints__Sequence__create(size_t size);

/// Destroy array of msg/FeatureKeypoints messages.
/**
 * It calls
 * woodland_navigation__msg__FeatureKeypoints__Sequence__fini()
 * on the array,
 * and frees the memory of the array.
 * \param[in,out] array The initialized array pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
void
woodland_navigation__msg__FeatureKeypoints__Sequence__destroy(woodland_navigation__msg__FeatureKeypoints__Sequence * array);

/// Check for msg/FeatureKeypoints message array equality.
/**
 * \param[in] lhs The message array on the left hand size of the equality operator.
 * \param[in] rhs The message array on the right hand size of the equality operator.
 * \return true if message arrays are equal in size and content, otherwise false.
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
bool
woodland_navigation__msg__FeatureKeypoints__Sequence__are_equal(const woodland_navigation__msg__FeatureKeypoints__Sequence * lhs, const woodland_navigation__msg__FeatureKeypoints__Sequence * rhs);

/// Copy an array of msg/FeatureKeypoints messages.
/**
 * This functions performs a deep copy, as opposed to the shallow copy that
 * plain assignment yields.
 *
 * \param[in] input The source array pointer.
 * \param[out] output The target array pointer, which must
 *   have been initialized before calling this function.
 * \return true if successful, or false if either pointer
 *   is null or memory allocation fails.
 */
ROSIDL_GENERATOR_C_PUBLIC_woodland_navigation
bool
woodland_navigation__msg__FeatureKeypoints__Sequence__copy(
  const woodland_navigation__msg__FeatureKeypoints__Sequence * input,
  woodland_navigation__msg__FeatureKeypoints__Sequence * output);

#ifdef __cplusplus
}
#endif

#endif  // WOODLAND_NAVIGATION__MSG__DETAIL__FEATURE_KEYPOINTS__FUNCTIONS_H_
