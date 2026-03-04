#!/usr/bin/env python3

import os
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.substitutions import PathJoinSubstitution
from ament_index_python.packages import get_package_share_directory
import yaml

def generate_launch_description():
    # Get package share directories
    dmbot_serial_dir = get_package_share_directory('dmbot_serial')
    rx_arm_describtion_dir = get_package_share_directory('rx_arm_describtion')
    
    # Load robot description from the existing URDF file
    urdf_file_path = os.path.join(rx_arm_describtion_dir, 'TRLC-DK1-Follower.urdf')
    with open(urdf_file_path, 'r') as urdf_file:
        robot_description_content = urdf_file.read()
    
    # Add ROS2 Control configuration to the URDF content
    ros2_control_config = """
    <ros2_control name="dmbot_hardware_interface" type="system">
        <hardware>
            <plugin>dmbot_serial_hardware/DmbotHardwareInterface</plugin>
            <param name="robot_name">TRLC-DK1-Follower</param>
            <param name="joints">["joint1", "joint2", "joint3", "joint4", "joint5", "joint6"]</param>
            <param name="motor_ids">[1, 2, 3, 4, 5, 6]</param>
            <param name="can_interface">can0</param>
            <param name="control_mode">0</param>
        </hardware>
        <joint name="joint1">
            <command_interface name="position" />
            <state_interface name="position" />
            <state_interface name="velocity" />
            <state_interface name="effort" />
        </joint>
        <joint name="joint2">
            <command_interface name="position" />
            <state_interface name="position" />
            <state_interface name="velocity" />
            <state_interface name="effort" />
        </joint>
        <joint name="joint3">
            <command_interface name="position" />
            <state_interface name="position" />
            <state_interface name="velocity" />
            <state_interface name="effort" />
        </joint>
        <joint name="joint4">
            <command_interface name="position" />
            <state_interface name="position" />
            <state_interface name="velocity" />
            <state_interface name="effort" />
        </joint>
        <joint name="joint5">
            <command_interface name="position" />
            <state_interface name="position" />
            <state_interface name="velocity" />
            <state_interface name="effort" />
        </joint>
        <joint name="joint6">
            <command_interface name="position" />
            <state_interface name="position" />
            <state_interface name="velocity" />
            <state_interface name="effort" />
        </joint>
    </ros2_control>
    </robot>"""
    
    # Replace the closing </robot> tag with our extended configuration
    robot_description_content = robot_description_content.replace('</robot>', ros2_control_config)
    
    robot_description = {
        'robot_description': robot_description_content
    }
    
    # Hardware interface parameters
    hardware_parameters = {
        'can_interface': 'can0',
        'motor_ids': '1,2,3,4,5,6',
        'motor_types': 'DM4340,DM4340,DM4340,DM4310,DM4310,DM4310',
        'control_mode': '0',
        'use_canfd': 'true'
    }
    
    # Controller manager parameters
    controller_manager_parameters = {
        'controller_manager': {
            'ros__parameters': {
                'update_rate': 100
            }
        },
        'joint_state_broadcaster': {
            'ros__parameters': {
                'use_local_topics': True
            }
        },
        'position_controllers': {
            'ros__parameters': {
                'joints': ['joint1', 'joint2', 'joint3', 'joint4', 'joint5', 'joint6'],
                'interface_name': 'position'
            }
        }
    }
    
    # Create launch description
    return LaunchDescription([
        # Robot State Publisher
        Node(
            package='robot_state_publisher',
            executable='robot_state_publisher',
            name='robot_state_publisher',
            output='both',
            parameters=[robot_description],
        ),
        
        # ROS2 Control node with hardware interface and controller configurations
        Node(
            package='controller_manager',
            executable='ros2_control_node',
            parameters=[
                {
                    'robot_description': robot_description_content,
                    'update_rate': 100,
                    'robot_name': 'TRLC-DK1-Follower',
                    'joints': ['joint1', 'joint2', 'joint3', 'joint4', 'joint5', 'joint6'],
                    'motor_ids': [1, 2, 3, 4, 5, 6],
                    'can_interface': 'can0',
                    'control_mode': '0'
                },
                {
                    'controller_manager': {
                        'ros__parameters': {
                            'update_rate': 100,
                            'joint_state_broadcaster': {
                                'type': 'joint_state_broadcaster/JointStateBroadcaster'
                            },
                            'position_controllers': {
                                'type': 'position_controllers/JointGroupPositionController'
                            }
                        }
                    },
                    'joint_state_broadcaster': {
                        'ros__parameters': {
                            'use_local_topics': True
                        }
                    },
                    'position_controllers': {
                        'ros__parameters': {
                            'joints': ['joint1', 'joint2', 'joint3', 'joint4', 'joint5', 'joint6'],
                            'interface_name': 'position'
                        }
                    }
                }
            ],
            output='screen',
            remappings=[
                ('/controller_manager/robot_description', '/robot_description'),
            ],
        ),
        
        # Joint State Broadcaster
        Node(
            package='controller_manager',
            executable='spawner',
            arguments=['joint_state_broadcaster', '--controller-manager', '/controller_manager', '--controller-type', 'joint_state_broadcaster/JointStateBroadcaster'],
            output='screen',
        ),
    ])