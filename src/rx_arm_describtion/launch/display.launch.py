import os
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.conditions import IfCondition, UnlessCondition
from launch.substitutions import Command, LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    # Get the package directory
    pkg_dir = FindPackageShare(package='rx_arm_describtion').find('rx_arm_describtion')
    
    # URDF file path
    urdf_file = os.path.join(pkg_dir, 'TRLC-DK1-Follower.urdf')
    
    # RViz config file path
    rviz_config_path = os.path.join(pkg_dir, 'rviz', 'display.rviz')
    
    # Check if RViz config file exists, if not, we'll use default
    rviz_config_exists = os.path.exists(rviz_config_path)
    
    # Declare the launch arguments
    declare_gui_cmd = DeclareLaunchArgument(
        'gui',
        default_value='true',
        description='Flag to enable joint_state_publisher_gui')
    
    # Get the launch configuration variables
    gui = LaunchConfiguration('gui')
    
    # Specify the actions
    # Publish the joint state values for the non-fixed joints in the URDF file.
    joint_state_publisher_node = Node(
        package='joint_state_publisher',
        executable='joint_state_publisher',
        condition=UnlessCondition(gui)
    )
    
    # A GUI to manipulate the joint state values
    joint_state_publisher_gui_node = Node(
        package='joint_state_publisher_gui',
        executable='joint_state_publisher_gui',
        condition=IfCondition(gui)
    )
    
    # Subscribe to the joint states of the robot, and publish the 3D pose of each link.
    robot_state_publisher_node = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        name='robot_state_publisher',
        output='screen',
        parameters=[
            {'robot_description': ParameterValue(
                Command(['cat ', urdf_file]),
                value_type=str
            )}
        ]
    )
    
    # Launch RViz
    rviz_node = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz2',
        output='screen',
        arguments=['-d', rviz_config_path] if rviz_config_exists else [],
        condition=IfCondition(gui)
    )
    
    # Create the launch description and populate
    ld = LaunchDescription()
    
    # Declare the launch options
    ld.add_action(declare_gui_cmd)
    
    # Add the actions to launch all of the nodes
    ld.add_action(joint_state_publisher_node)
    ld.add_action(joint_state_publisher_gui_node)
    ld.add_action(robot_state_publisher_node)
    ld.add_action(rviz_node)
    
    return ld