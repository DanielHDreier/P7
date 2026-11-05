# generated from rosidl_generator_py/resource/_idl.py.em
# with input from woodland_navigation:msg/FeatureKeypoints.idl
# generated code does not contain a copyright notice


# Import statements for member types

# Member 'x'
# Member 'y'
# Member 'size'
# Member 'angle'
# Member 'response'
# Member 'x_3d'
# Member 'y_3d'
# Member 'z_3d'
# Member 'descriptors'
import array  # noqa: E402, I100

import rosidl_parser.definition  # noqa: E402, I100


class Metaclass_FeatureKeypoints(type):
    """Metaclass of message 'FeatureKeypoints'."""

    _CREATE_ROS_MESSAGE = None
    _CONVERT_FROM_PY = None
    _CONVERT_TO_PY = None
    _DESTROY_ROS_MESSAGE = None
    _TYPE_SUPPORT = None

    __constants = {
    }

    @classmethod
    def __import_type_support__(cls):
        try:
            from rosidl_generator_py import import_type_support
            module = import_type_support('woodland_navigation')
        except ImportError:
            import logging
            import traceback
            logger = logging.getLogger(
                'woodland_navigation.msg.FeatureKeypoints')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._CREATE_ROS_MESSAGE = module.create_ros_message_msg__msg__feature_keypoints
            cls._CONVERT_FROM_PY = module.convert_from_py_msg__msg__feature_keypoints
            cls._CONVERT_TO_PY = module.convert_to_py_msg__msg__feature_keypoints
            cls._TYPE_SUPPORT = module.type_support_msg__msg__feature_keypoints
            cls._DESTROY_ROS_MESSAGE = module.destroy_ros_message_msg__msg__feature_keypoints

            from std_msgs.msg import Header
            if Header.__class__._TYPE_SUPPORT is None:
                Header.__class__.__import_type_support__()

    @classmethod
    def __prepare__(cls, name, bases, **kwargs):
        # list constant names here so that they appear in the help text of
        # the message class under "Data and other attributes defined here:"
        # as well as populate each message instance
        return {
        }


class FeatureKeypoints(metaclass=Metaclass_FeatureKeypoints):
    """Message class 'FeatureKeypoints'."""

    __slots__ = [
        '_header',
        '_fx',
        '_fy',
        '_cx',
        '_cy',
        '_x',
        '_y',
        '_size',
        '_angle',
        '_response',
        '_x_3d',
        '_y_3d',
        '_z_3d',
        '_descriptors',
        '_descriptor_rows',
        '_descriptor_cols',
    ]

    _fields_and_field_types = {
        'header': 'std_msgs/Header',
        'fx': 'float',
        'fy': 'float',
        'cx': 'float',
        'cy': 'float',
        'x': 'sequence<float>',
        'y': 'sequence<float>',
        'size': 'sequence<float>',
        'angle': 'sequence<float>',
        'response': 'sequence<float>',
        'x_3d': 'sequence<float>',
        'y_3d': 'sequence<float>',
        'z_3d': 'sequence<float>',
        'descriptors': 'sequence<float>',
        'descriptor_rows': 'uint32',
        'descriptor_cols': 'uint32',
    }

    SLOT_TYPES = (
        rosidl_parser.definition.NamespacedType(['std_msgs', 'msg'], 'Header'),  # noqa: E501
        rosidl_parser.definition.BasicType('float'),  # noqa: E501
        rosidl_parser.definition.BasicType('float'),  # noqa: E501
        rosidl_parser.definition.BasicType('float'),  # noqa: E501
        rosidl_parser.definition.BasicType('float'),  # noqa: E501
        rosidl_parser.definition.UnboundedSequence(rosidl_parser.definition.BasicType('float')),  # noqa: E501
        rosidl_parser.definition.UnboundedSequence(rosidl_parser.definition.BasicType('float')),  # noqa: E501
        rosidl_parser.definition.UnboundedSequence(rosidl_parser.definition.BasicType('float')),  # noqa: E501
        rosidl_parser.definition.UnboundedSequence(rosidl_parser.definition.BasicType('float')),  # noqa: E501
        rosidl_parser.definition.UnboundedSequence(rosidl_parser.definition.BasicType('float')),  # noqa: E501
        rosidl_parser.definition.UnboundedSequence(rosidl_parser.definition.BasicType('float')),  # noqa: E501
        rosidl_parser.definition.UnboundedSequence(rosidl_parser.definition.BasicType('float')),  # noqa: E501
        rosidl_parser.definition.UnboundedSequence(rosidl_parser.definition.BasicType('float')),  # noqa: E501
        rosidl_parser.definition.UnboundedSequence(rosidl_parser.definition.BasicType('float')),  # noqa: E501
        rosidl_parser.definition.BasicType('uint32'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint32'),  # noqa: E501
    )

    def __init__(self, **kwargs):
        assert all('_' + key in self.__slots__ for key in kwargs.keys()), \
            'Invalid arguments passed to constructor: %s' % \
            ', '.join(sorted(k for k in kwargs.keys() if '_' + k not in self.__slots__))
        from std_msgs.msg import Header
        self.header = kwargs.get('header', Header())
        self.fx = kwargs.get('fx', float())
        self.fy = kwargs.get('fy', float())
        self.cx = kwargs.get('cx', float())
        self.cy = kwargs.get('cy', float())
        self.x = array.array('f', kwargs.get('x', []))
        self.y = array.array('f', kwargs.get('y', []))
        self.size = array.array('f', kwargs.get('size', []))
        self.angle = array.array('f', kwargs.get('angle', []))
        self.response = array.array('f', kwargs.get('response', []))
        self.x_3d = array.array('f', kwargs.get('x_3d', []))
        self.y_3d = array.array('f', kwargs.get('y_3d', []))
        self.z_3d = array.array('f', kwargs.get('z_3d', []))
        self.descriptors = array.array('f', kwargs.get('descriptors', []))
        self.descriptor_rows = kwargs.get('descriptor_rows', int())
        self.descriptor_cols = kwargs.get('descriptor_cols', int())

    def __repr__(self):
        typename = self.__class__.__module__.split('.')
        typename.pop()
        typename.append(self.__class__.__name__)
        args = []
        for s, t in zip(self.__slots__, self.SLOT_TYPES):
            field = getattr(self, s)
            fieldstr = repr(field)
            # We use Python array type for fields that can be directly stored
            # in them, and "normal" sequences for everything else.  If it is
            # a type that we store in an array, strip off the 'array' portion.
            if (
                isinstance(t, rosidl_parser.definition.AbstractSequence) and
                isinstance(t.value_type, rosidl_parser.definition.BasicType) and
                t.value_type.typename in ['float', 'double', 'int8', 'uint8', 'int16', 'uint16', 'int32', 'uint32', 'int64', 'uint64']
            ):
                if len(field) == 0:
                    fieldstr = '[]'
                else:
                    assert fieldstr.startswith('array(')
                    prefix = "array('X', "
                    suffix = ')'
                    fieldstr = fieldstr[len(prefix):-len(suffix)]
            args.append(s[1:] + '=' + fieldstr)
        return '%s(%s)' % ('.'.join(typename), ', '.join(args))

    def __eq__(self, other):
        if not isinstance(other, self.__class__):
            return False
        if self.header != other.header:
            return False
        if self.fx != other.fx:
            return False
        if self.fy != other.fy:
            return False
        if self.cx != other.cx:
            return False
        if self.cy != other.cy:
            return False
        if self.x != other.x:
            return False
        if self.y != other.y:
            return False
        if self.size != other.size:
            return False
        if self.angle != other.angle:
            return False
        if self.response != other.response:
            return False
        if self.x_3d != other.x_3d:
            return False
        if self.y_3d != other.y_3d:
            return False
        if self.z_3d != other.z_3d:
            return False
        if self.descriptors != other.descriptors:
            return False
        if self.descriptor_rows != other.descriptor_rows:
            return False
        if self.descriptor_cols != other.descriptor_cols:
            return False
        return True

    @classmethod
    def get_fields_and_field_types(cls):
        from copy import copy
        return copy(cls._fields_and_field_types)

    @property
    def header(self):
        """Message field 'header'."""
        return self._header

    @header.setter
    def header(self, value):
        if __debug__:
            from std_msgs.msg import Header
            assert \
                isinstance(value, Header), \
                "The 'header' field must be a sub message of type 'Header'"
        self._header = value

    @property
    def fx(self):
        """Message field 'fx'."""
        return self._fx

    @fx.setter
    def fx(self, value):
        if __debug__:
            assert \
                isinstance(value, float), \
                "The 'fx' field must be of type 'float'"
        self._fx = value

    @property
    def fy(self):
        """Message field 'fy'."""
        return self._fy

    @fy.setter
    def fy(self, value):
        if __debug__:
            assert \
                isinstance(value, float), \
                "The 'fy' field must be of type 'float'"
        self._fy = value

    @property
    def cx(self):
        """Message field 'cx'."""
        return self._cx

    @cx.setter
    def cx(self, value):
        if __debug__:
            assert \
                isinstance(value, float), \
                "The 'cx' field must be of type 'float'"
        self._cx = value

    @property
    def cy(self):
        """Message field 'cy'."""
        return self._cy

    @cy.setter
    def cy(self, value):
        if __debug__:
            assert \
                isinstance(value, float), \
                "The 'cy' field must be of type 'float'"
        self._cy = value

    @property
    def x(self):
        """Message field 'x'."""
        return self._x

    @x.setter
    def x(self, value):
        if isinstance(value, array.array):
            assert value.typecode == 'f', \
                "The 'x' array.array() must have the type code of 'f'"
            self._x = value
            return
        if __debug__:
            from collections.abc import Sequence
            from collections.abc import Set
            from collections import UserList
            from collections import UserString
            assert \
                ((isinstance(value, Sequence) or
                  isinstance(value, Set) or
                  isinstance(value, UserList)) and
                 not isinstance(value, str) and
                 not isinstance(value, UserString) and
                 all(isinstance(v, float) for v in value) and
                 True), \
                "The 'x' field must be a set or sequence and each value of type 'float'"
        self._x = array.array('f', value)

    @property
    def y(self):
        """Message field 'y'."""
        return self._y

    @y.setter
    def y(self, value):
        if isinstance(value, array.array):
            assert value.typecode == 'f', \
                "The 'y' array.array() must have the type code of 'f'"
            self._y = value
            return
        if __debug__:
            from collections.abc import Sequence
            from collections.abc import Set
            from collections import UserList
            from collections import UserString
            assert \
                ((isinstance(value, Sequence) or
                  isinstance(value, Set) or
                  isinstance(value, UserList)) and
                 not isinstance(value, str) and
                 not isinstance(value, UserString) and
                 all(isinstance(v, float) for v in value) and
                 True), \
                "The 'y' field must be a set or sequence and each value of type 'float'"
        self._y = array.array('f', value)

    @property
    def size(self):
        """Message field 'size'."""
        return self._size

    @size.setter
    def size(self, value):
        if isinstance(value, array.array):
            assert value.typecode == 'f', \
                "The 'size' array.array() must have the type code of 'f'"
            self._size = value
            return
        if __debug__:
            from collections.abc import Sequence
            from collections.abc import Set
            from collections import UserList
            from collections import UserString
            assert \
                ((isinstance(value, Sequence) or
                  isinstance(value, Set) or
                  isinstance(value, UserList)) and
                 not isinstance(value, str) and
                 not isinstance(value, UserString) and
                 all(isinstance(v, float) for v in value) and
                 True), \
                "The 'size' field must be a set or sequence and each value of type 'float'"
        self._size = array.array('f', value)

    @property
    def angle(self):
        """Message field 'angle'."""
        return self._angle

    @angle.setter
    def angle(self, value):
        if isinstance(value, array.array):
            assert value.typecode == 'f', \
                "The 'angle' array.array() must have the type code of 'f'"
            self._angle = value
            return
        if __debug__:
            from collections.abc import Sequence
            from collections.abc import Set
            from collections import UserList
            from collections import UserString
            assert \
                ((isinstance(value, Sequence) or
                  isinstance(value, Set) or
                  isinstance(value, UserList)) and
                 not isinstance(value, str) and
                 not isinstance(value, UserString) and
                 all(isinstance(v, float) for v in value) and
                 True), \
                "The 'angle' field must be a set or sequence and each value of type 'float'"
        self._angle = array.array('f', value)

    @property
    def response(self):
        """Message field 'response'."""
        return self._response

    @response.setter
    def response(self, value):
        if isinstance(value, array.array):
            assert value.typecode == 'f', \
                "The 'response' array.array() must have the type code of 'f'"
            self._response = value
            return
        if __debug__:
            from collections.abc import Sequence
            from collections.abc import Set
            from collections import UserList
            from collections import UserString
            assert \
                ((isinstance(value, Sequence) or
                  isinstance(value, Set) or
                  isinstance(value, UserList)) and
                 not isinstance(value, str) and
                 not isinstance(value, UserString) and
                 all(isinstance(v, float) for v in value) and
                 True), \
                "The 'response' field must be a set or sequence and each value of type 'float'"
        self._response = array.array('f', value)

    @property
    def x_3d(self):
        """Message field 'x_3d'."""
        return self._x_3d

    @x_3d.setter
    def x_3d(self, value):
        if isinstance(value, array.array):
            assert value.typecode == 'f', \
                "The 'x_3d' array.array() must have the type code of 'f'"
            self._x_3d = value
            return
        if __debug__:
            from collections.abc import Sequence
            from collections.abc import Set
            from collections import UserList
            from collections import UserString
            assert \
                ((isinstance(value, Sequence) or
                  isinstance(value, Set) or
                  isinstance(value, UserList)) and
                 not isinstance(value, str) and
                 not isinstance(value, UserString) and
                 all(isinstance(v, float) for v in value) and
                 True), \
                "The 'x_3d' field must be a set or sequence and each value of type 'float'"
        self._x_3d = array.array('f', value)

    @property
    def y_3d(self):
        """Message field 'y_3d'."""
        return self._y_3d

    @y_3d.setter
    def y_3d(self, value):
        if isinstance(value, array.array):
            assert value.typecode == 'f', \
                "The 'y_3d' array.array() must have the type code of 'f'"
            self._y_3d = value
            return
        if __debug__:
            from collections.abc import Sequence
            from collections.abc import Set
            from collections import UserList
            from collections import UserString
            assert \
                ((isinstance(value, Sequence) or
                  isinstance(value, Set) or
                  isinstance(value, UserList)) and
                 not isinstance(value, str) and
                 not isinstance(value, UserString) and
                 all(isinstance(v, float) for v in value) and
                 True), \
                "The 'y_3d' field must be a set or sequence and each value of type 'float'"
        self._y_3d = array.array('f', value)

    @property
    def z_3d(self):
        """Message field 'z_3d'."""
        return self._z_3d

    @z_3d.setter
    def z_3d(self, value):
        if isinstance(value, array.array):
            assert value.typecode == 'f', \
                "The 'z_3d' array.array() must have the type code of 'f'"
            self._z_3d = value
            return
        if __debug__:
            from collections.abc import Sequence
            from collections.abc import Set
            from collections import UserList
            from collections import UserString
            assert \
                ((isinstance(value, Sequence) or
                  isinstance(value, Set) or
                  isinstance(value, UserList)) and
                 not isinstance(value, str) and
                 not isinstance(value, UserString) and
                 all(isinstance(v, float) for v in value) and
                 True), \
                "The 'z_3d' field must be a set or sequence and each value of type 'float'"
        self._z_3d = array.array('f', value)

    @property
    def descriptors(self):
        """Message field 'descriptors'."""
        return self._descriptors

    @descriptors.setter
    def descriptors(self, value):
        if isinstance(value, array.array):
            assert value.typecode == 'f', \
                "The 'descriptors' array.array() must have the type code of 'f'"
            self._descriptors = value
            return
        if __debug__:
            from collections.abc import Sequence
            from collections.abc import Set
            from collections import UserList
            from collections import UserString
            assert \
                ((isinstance(value, Sequence) or
                  isinstance(value, Set) or
                  isinstance(value, UserList)) and
                 not isinstance(value, str) and
                 not isinstance(value, UserString) and
                 all(isinstance(v, float) for v in value) and
                 True), \
                "The 'descriptors' field must be a set or sequence and each value of type 'float'"
        self._descriptors = array.array('f', value)

    @property
    def descriptor_rows(self):
        """Message field 'descriptor_rows'."""
        return self._descriptor_rows

    @descriptor_rows.setter
    def descriptor_rows(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'descriptor_rows' field must be of type 'int'"
            assert value >= 0 and value < 4294967296, \
                "The 'descriptor_rows' field must be an unsigned integer in [0, 4294967295]"
        self._descriptor_rows = value

    @property
    def descriptor_cols(self):
        """Message field 'descriptor_cols'."""
        return self._descriptor_cols

    @descriptor_cols.setter
    def descriptor_cols(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'descriptor_cols' field must be of type 'int'"
            assert value >= 0 and value < 4294967296, \
                "The 'descriptor_cols' field must be an unsigned integer in [0, 4294967295]"
        self._descriptor_cols = value
