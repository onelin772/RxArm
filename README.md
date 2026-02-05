# RxArm 6-DOF Robot Arm

基于达妙电机的六轴机械臂ROS2控制系统，集成了ros2_control和MoveIt进行运动规划和逆运动学求解。

## 目录结构

```
RxArm/
├── src/
│   ├── rx_arm_bringup/           # 启动包
│   │   ├── launch/
│   │   │   ├── view_robot.launch.py
│   │   │   └── rx_arm_control.launch.py
│   │   ├── config/
│   │   │   └── rx_arm_controllers.yaml
│   │   ├── CMakeLists.txt
│   │   └── package.xml
│   │
│   ├── rx_arm_hardware_interface/ # 硬件接口包
│   │   ├── include/
│   │   │   ├── rx_arm_hardware_interface.hpp
│   │   │   └── rx_arm_motor_driver.hpp
│   │   ├── src/
│   │   │   ├── rx_arm_hardware_interface.cpp
│   │   │   ├── rx_arm_motor_driver.cpp
│   │   │   └── rx_arm_motor_test.cpp
│   │   ├── config/
│   │   │   └── rx_arm_hardware.yaml
│   │   ├── launch/
│   │   │   └── motor_test.launch.py
│   │   ├── lib/
│   │   │   └── libdm_device.so
│   │   ├── CMakeLists.txt
│   │   └── package.xml
│   │
│   ├── rx_arm_description/        # 机器人描述包
│   │   ├── urdf/
│   │   │   ├── rx_arm.urdf.xacro
│   │   │   └── macros.xacro
│   │   ├── srdf/
│   │   │   └── rx_arm.srdf
│   │   ├── meshes/
│   │   │   ├── visual/
│   │   │   └── collision/
│   │   ├── CMakeLists.txt
│   │   └── package.xml
│   │
│   └── rx_arm_moveit_config/      # MoveIt配置包
│       ├── launch/
│       │   └── rx_arm_moveit.launch.py
│       ├── config/
│       │   ├── moveit_config.yaml
│       │   ├── kinematics.yaml
│       │   ├── ompl_planning.yaml
│       │   ├── moveit_controllers.yaml
│       │   ├── trajectory_execution.yaml
│       │   └── sensors_3d.yaml
│       ├── CMakeLists.txt
│       └── package.xml
│
└── README.md
```

## 硬件配置

- 6个达妙DM4310电机
- USB转CANFD设备
- 6轴机械臂结构

## 使用说明

### 1. 编译项目

```bash
cd ~/RxArm
colcon build --packages-select rx_arm_description
colcon build --packages-select rx_arm_hardware_interface
colcon build --packages-select rx_arm_bringup
colcon build --packages-select rx_arm_moveit_config
```

### 2. 电机测试

```bash
source install/setup.bash
ros2 launch rx_arm_hardware_interface motor_test.launch.py
```

### 3. 启动机械臂控制

```bash
source install/setup.bash
ros2 launch rx_arm_bringup rx_arm_control.launch.py
```

### 4. 启动MoveIt

```bash
source install/setup.bash
ros2 launch rx_arm_moveit_config rx_arm_moveit.launch.py
```

## 控制接口

### 关节轨迹控制

```bash
# 发送关节轨迹命令
ros2 topic pub /rx_arm_controller/joint_trajectory trajectory_msgs/msg/JointTrajectory "
header:
  frame_id: ''
joint_names: [joint1, joint2, joint3, joint4, joint5, joint6]
points:
- positions: [0.0, 0.5, 0.0, 0.5, 0.0, 0.0]
  velocities: [0.0, 0.0, 0.0, 0.0, 0.0, 0.0]
  time_from_start: {sec: 2, nanosec: 0}"
```

### 夹爪控制

```bash
# 打开夹爪
ros2 topic pub /gripper_controller/gripper_command control_msgs/msg/GripperCommand "
command: 0.0
max_effort: 10.0"

# 关闭夹爪
ros2 topic pub /gripper_controller/gripper_command control_msgs/msg/GripperCommand "
command: -0.04
max_effort: 10.0"
```

## MoveIt API使用

### Python示例

```python
#!/usr/bin/env python3

import rclpy
from rclpy.node import Node
import moveit_commander
import moveit_msgs.msg
import geometry_msgs.msg

class RxArmMoveItExample(Node):
    def __init__(self):
        super().__init__('rx_arm_moveit_example')
        
        # Initialize moveit_commander
        moveit_commander.roscpp_initialize(sys.argv)
        
        # Instantiate a RobotCommander object
        self.robot = moveit_commander.RobotCommander()
        
        # Instantiate a PlanningSceneInterface object
        self.scene = moveit_commander.PlanningSceneInterface()
        
        # Instantiate a MoveGroupCommander for the arm
        self.arm_group = moveit_commander.MoveGroupCommander("arm")
        
        # Instantiate a MoveGroupCommander for the gripper
        self.gripper_group = moveit_commander.MoveGroupCommander("gripper")
        
        # Create a DisplayTrajectory publisher
        self.display_trajectory_publisher = self.create_publisher(
            moveit_msgs.msg.DisplayTrajectory, '/move_group/display_planned_path', 10)
        
        # Getting Basic Information
        self.planning_frame = self.arm_group.get_planning_frame()
        self.eef_link = self.arm_group.get_end_effector_link()
        self.group_names = self.robot.get_group_names()
    
    def go_to_joint_state(self, joint_values):
        """Go to specified joint values"""
        self.arm_group.set_joint_value_target(joint_values)
        self.arm_group.go(wait=True)
        self.arm_group.stop()
        current_joints = self.arm_group.get_current_joint_values()
        return all_close(joint_values, current_joints, 0.01)
    
    def go_to_pose_goal(self, pose_goal):
        """Go to specified pose goal"""
        self.arm_group.set_pose_target(pose_goal)
        self.arm_group.go(wait=True)
        self.arm_group.stop()
        current_pose = self.arm_group.get_current_pose().pose
        return all_close(pose_goal, current_pose, 0.01)
    
    def plan_cartesian_path(self, waypoints, scale=1):
        """Plan a Cartesian path"""
        (plan, fraction) = self.arm_group.compute_cartesian_path(
            waypoints,
            0.01,  # eef_step
            0.0)   # jump_threshold
        return plan, fraction
    
    def display_trajectory(self, plan):
        """Display a trajectory in RViz"""
        display_trajectory = moveit_msgs.msg.DisplayTrajectory()
        display_trajectory.trajectory_start = self.robot.get_current_state()
        display_trajectory.trajectory.append(plan)
        self.display_trajectory_publisher.publish(display_trajectory)
    
    def execute_plan(self, plan):
        """Execute a plan"""
        self.arm_group.execute(plan, wait=True)
    
    def open_gripper(self):
        """Open the gripper"""
        self.gripper_group.set_named_target("open")
        self.gripper_group.go(wait=True)
        self.gripper_group.stop()
    
    def close_gripper(self):
        """Close the gripper"""
        self.gripper_group.set_named_target("close")
        self.gripper_group.go(wait=True)
        self.gripper_group.stop()

def all_close(goal, actual, tolerance):
    """Helper function to check if values are within tolerance"""
    if type(goal) is list:
        for index in range(len(goal)):
            if abs(actual[index] - goal[index]) > tolerance:
                return False
    elif type(goal) is geometry_msgs.msg.PoseStamped:
        return all_close(goal.pose, actual.pose, tolerance)
    elif type(goal) is geometry_msgs.msg.Pose:
        return all_close(pose_to_list(goal), pose_to_list(actual), tolerance)
    return True

def main(args=None):
    rclpy.init(args=args)
    
    try:
        rx_arm_example = RxArmMoveItExample()
        
        # Go to home position
        joint_home = [0.0, 0.0, 0.0, 0.0, 0.0, 0.0]
        rx_arm_example.go_to_joint_state(joint_home)
        
        # Open gripper
        rx_arm_example.open_gripper()
        
        # Go to up position
        joint_up = [0.0, -1.57, 1.57, 0.0, 0.0, 0.0]
        rx_arm_example.go_to_joint_state(joint_up)
        
        # Close gripper
        rx_arm_example.close_gripper()
        
        # Return to home
        rx_arm_example.go_to_joint_state(joint_home)
        
    except KeyboardInterrupt:
        pass
    except Exception as e:
        print(e)
    
    rclpy.shutdown()

if __name__ == '__main__':
    main()
```

## 注意事项

1. 在使用前，请确保USB转CANFD设备已正确连接，并设置了正确的设备序列号
2. 确保所有电机都已正确接线，并在末端电机接一个120欧的终端电阻
3. 首次使用前，建议先运行电机测试程序，确保每个电机都能正常工作
4. 在实际应用中，请根据需要调整控制参数和限位值

## 故障排除

1. 如果电机无法使能，请检查设备序列号是否正确
2. 如果运动规划失败，请检查关节限位和碰撞检测设置
3. 如果夹爪无法正常工作，请检查夹爪控制器的配置