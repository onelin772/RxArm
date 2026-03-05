# rx_moveit 包

## 1. 简介

rx_moveit 是一个基于 MoveIt2 的机械臂运动规划包，用于控制 TRLC-DK1-Follower 机械臂。该包集成了 ROS2 Control 硬件接口，支持与达妙电机的通信和控制。

## 2. 功能特性

- 基于 MoveIt2 的运动规划和控制
- 支持 ROS2 Control 硬件接口
- 集成达妙电机控制
- 支持关节空间和笛卡尔空间规划
- 提供 RViz 可视化界面
- 支持碰撞检测和避障

## 3. 安装与构建

### 3.1 依赖

- ROS2 Humble
- MoveIt2
- ROS2 Control
- dmbot_serial 包（达妙电机控制）

### 3.2 构建

```bash
# 进入工作空间
cd /home/abc/rx_arm

# 构建包
colcon build --packages-select rx_moveit

# 刷新环境
source install/setup.bash
```

## 4. 配置文件

### 4.1 主要配置文件

- **TRLC-DK1-Follower.urdf.xacro**：机器人模型配置
- **TRLC-DK1-Follower.ros2_control.xacro**：ROS2 Control 硬件接口配置
- **TRLC-DK1-Follower.srdf**：机器人语义描述文件
- **ros2_controllers.yaml**：控制器配置
- **moveit_controllers.yaml**：MoveIt 控制器配置
- **kinematics.yaml**：运动学配置
- **joint_limits.yaml**：关节限制配置
- **initial_positions.yaml**：初始位置配置

### 4.2 硬件接口配置

在 `TRLC-DK1-Follower.ros2_control.xacro` 文件中，您可以配置：

- **硬件接口类型**：RealSystem（实际硬件）或 FakeSystem（模拟硬件）
- **CAN接口**：CAN设备名称（如 can0）
- **电机ID**：各关节对应的电机ID
- **电机类型**：各关节对应的电机型号
- **控制模式**：0=MIT模式, 1=位置速度模式, 2=速度模式
- **CANFD模式**：是否使用CANFD通信

## 5. 使用方法

### 5.1 启动机器人状态发布器

```bash
# 启动机器人状态发布器和ROS2 Control节点
ros2 launch rx_moveit rsp.launch.py
```

### 5.2 启动控制器

```bash
# 启动控制器
ros2 launch rx_moveit spawn_controllers.launch.py
```

### 5.3 启动 MoveIt2 规划器

```bash
# 启动 MoveIt2 规划器和 RViz
ros2 launch rx_moveit demo.launch.py
```

### 5.4 启动 RViz

```bash
# 启动 RViz
ros2 launch rx_moveit moveit_rviz.launch.py
```

## 6. 控制器配置

### 6.1 关节状态广播器

- **名称**：joint_state_broadcaster
- **类型**：joint_state_broadcaster/JointStateBroadcaster
- **功能**：发布关节状态信息

### 6.2 轨迹控制器

- **名称**：rx_arm_group_controller
- **类型**：joint_trajectory_controller/JointTrajectoryController
- **功能**：处理关节轨迹命令
- **关节**：joint1, joint2, joint3, joint4, joint5, joint6
- **命令接口**：position
- **状态接口**：position, velocity

## 7. 硬件接口

### 7.1 达妙电机硬件接口

- **插件名称**：dmbot_serial_hardware/DmbotHardwareInterface
- **支持的控制模式**：MIT模式、位置速度模式、速度模式
- **通信方式**：CAN/CANFD
- **支持的电机型号**：DM4310, DM4340 等

### 7.2 模拟硬件接口

- **插件名称**：mock_components/GenericSystem
- **功能**：用于测试和仿真，不需要实际硬件

## 8. 故障排除

### 8.1 CAN接口问题

- **错误**：`Unable to select CAN interface can0: I/O control error`
- **解决方案**：确保CAN接口已正确配置并启用
  ```bash
  sudo ip link set can0 up type can bitrate 1000000
  ```

### 8.2 硬件接口加载失败

- **错误**：`Failed to load hardware interface`
- **解决方案**：检查硬件接口配置是否正确，确保 dmbot_serial 包已正确编译

### 8.3 控制器加载失败

- **错误**：`Failed loading controller rx_arm_group_controller`
- **解决方案**：检查控制器配置文件是否正确，确保控制器类型正确设置

### 8.4 RViz 显示问题

- **错误**：只有部分 link 显示
- **解决方案**：确保硬件接口能正确返回关节状态，或使用 FakeSystem 进行测试

## 9. 示例

### 9.1 使用 MoveIt2 规划运动

1. 启动 demo.launch.py
2. 在 RViz 中使用 Motion Planning 插件
3. 设置目标位置并规划运动
4. 执行规划的轨迹

### 9.2 使用命令行控制

```bash
# 发布关节位置命令
ros2 topic pub /rx_arm_group_controller/joint_trajectory trajectory_msgs/msg/JointTrajectory "{
  header: {
    stamp: {
      sec: 0,
      nanosec: 0
    },
    frame_id: ''
  },
  joint_names: ['joint1', 'joint2', 'joint3', 'joint4', 'joint5', 'joint6'],
  points: [{
    positions: [0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
    velocities: [],
    accelerations: [],
    time_from_start: {
      sec: 1,
      nanosec: 0
    }
  }]
}"
```

## 10. 注意事项

- 在使用 RealSystem 时，确保 CAN 设备已正确连接和配置
- 首次使用时，建议先使用 FakeSystem 进行测试
- 确保电机 ID 和类型配置与实际硬件匹配
- 调整控制参数以获得最佳控制效果

## 11. 许可证

MIT License