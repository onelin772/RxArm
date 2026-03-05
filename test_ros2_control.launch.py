import launch
from launch_ros.actions import Node
from launch.substitutions import PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():
    # Get the path to the URDF file
    urdf_file = PathJoinSubstitution([
        FindPackageShare('rx_moveit'),
        'config',
        'TRLC-DK1-Follower.urdf.xacro'
    ])

    # Launch robot state publisher
    robot_state_publisher = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        name='robot_state_publisher',
        output='screen',
        parameters=[
            {'robot_description': ParameterValue(launch.substitutions.Command(['xacro ', urdf_file]), value_type=str)}
        ]
    )

    # Launch ros2_control_node
    ros2_control_node = Node(
        package='controller_manager',
        executable='ros2_control_node',
        name='ros2_control_node',
        output='screen',
        parameters=[
            {'robot_description': ParameterValue(launch.substitutions.Command(['xacro ', urdf_file]), value_type=str)}
        ]
    )

    return launch.LaunchDescription([
        robot_state_publisher,
        ros2_control_node
    ])