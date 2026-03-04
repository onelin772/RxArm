# 达妙电机ROS2 Control集成

## 1. 简介

本文档介绍如何使用ROS2 Control框架控制达妙电机。ROS2 Control是ROS2的官方机器人控制框架，提供了标准化的硬件抽象层和控制器管理系统。

## 2. 架构概述

ROS2 Control架构主要包含以下组件：

- **硬件接口层(Hardware Interface)**：实现与物理硬件的通信
- **控制器管理器(Controller Manager)**：管理和协调多个控制器
- **控制器(Controllers)**：实现具体的控制算法
- **URDF配置**：定义机器人模型和硬件接口

本项目实现了`DmbotHardwareInterface`类，继承自`hardware_interface::SystemInterface`，用于与达妙电机通信。

## 3. 安装与构建

### 3.1 依赖

- ROS2 Humble
- ROS2 Control相关包：
  - hardware_interface
  - controller_interface
  - controller_manager
  - pluginlib

### 3.2 构建

```bash
# 进入工作空间
cd /home/abc/rx_arm

# 构建包
colcon build --packages-select dmbot_serial

# 刷新环境
source install/setup.bash
```

## 4. 配置文件

### 4.1 硬件接口配置 (config/hardware_interface.yaml)

```yaml
dmbot_serial:
  ros__parameters:
    can_interface: "can0"
    motor_ids: [1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
    motor_types: ["DM4310", "DM4310", "DM4310", "DM4310", "DM4310", "DM4310", "DM4310", "DM4310", "DM4310", "DM4310"]
    control_mode: 0  # 0: MIT模式, 1: 位置速度模式, 2: 速度模式, 3: 位置力模式
    use_canfd: true
```

### 4.2 控制器配置 (config/controllers.yaml)

```yaml
controller_manager:
  ros__parameters:
    update_rate: 100  # Hz

    joint_state_broadcaster:
      type: joint_state_broadcaster/JointStateBroadcaster

    forward_command_controller:
      type: forward_command_controller/ForwardCommandController
      ros__parameters:
        joints:
          - joint1
          - joint2
          - joint3
          - joint4
          - joint5
          - joint6
          - joint7
          - joint8
          - joint9
          - joint10
        interface_name: position
```

## 5. URDF配置

在机器人的URDF文件中，需要添加ROS2 Control的配置：

```xml
<ros2_control name="DmbotHardwareInterface" type="system">
  <hardware>
    <plugin>dmbot_serial/DmbotHardwareInterface</plugin>
    <param name="can_interface">can0</param>
    <param name="motor_ids">[1, 2, 3, 4, 5, 6, 7, 8, 9, 10]</param>
    <param name="motor_types">["DM4310", "DM4310", "DM4310", "DM4310", "DM4310", "DM4310", "DM4310", "DM4310", "DM4310", "DM4310"]</param>
    <param name="control_mode">0</param>
    <param name="use_canfd">true</param>
  </hardware>

  <joint name="joint1">
    <command_interface name="position" />
    <state_interface name="position" />
    <state_interface name="velocity" />
    <state_interface name="effort" />
  </joint>
  
  <!-- 其他关节配置类似 -->
</ros2_control>
```

## 6. 使用方法

### 6.1 配置CAN接口

```bash
# 启用CAN接口
sudo ip link set can0 up type can bitrate 1000000

# 如果使用CANFD
sudo ip link set can0 up type can bitrate 1000000 dbitrate 5000000 fd on
```

### 6.2 启动ROS2 Control

使用提供的启动文件启动ROS2 Control：

```bash
ros2 launch dmbot_serial ros2_control.launch.py
```

### 6.3 加载控制器

启动后，控制器管理器会自动加载配置的控制器：

- `joint_state_broadcaster`：发布关节状态
- `forward_command_controller`：转发位置命令

### 6.4 控制电机

可以使用ROS2话题发布控制命令：

```bash
# 发送位置命令
ros2 topic pub /forward_command_controller/commands std_msgs/msg/Float64MultiArray "{
  data: [0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0]
}"
```

## 7. 硬件接口实现细节

### 7.1 核心类

- **DmbotHardwareInterface**：实现了`hardware_interface::SystemInterface`接口
  - `on_init()`：初始化硬件接口
  - `configure()`：配置硬件接口参数
  - `activate()`：激活硬件接口
  - `deactivate()`：停用硬件接口
  - `read()`：读取硬件状态
  - `write()`：向硬件写入命令

### 7.2 参数解析

硬件接口支持多种参数格式：

- 电机ID可以是JSON数组格式：`[1, 2, 3]`
- 电机ID也可以是逗号分隔的字符串：`1,2,3`
- 电机类型需要与电机ID一一对应

### 7.3 通信协议

使用达妙电机的CAN/CANFD协议与电机通信，支持：

- 位置控制
- 速度控制
- 力矩控制
- 电机状态反馈

## 8. 控制器配置与使用

### 8.1 可用控制器

- **joint_state_broadcaster**：发布电机状态到`/joint_states`话题
- **forward_command_controller**：直接转发位置命令到电机
- **effort_controllers/JointGroupEffortController**：力矩控制（需配置）
- **velocity_controllers/JointGroupVelocityController**：速度控制（需配置）

### 8.2 自定义控制器

可以根据需要添加自定义控制器，只需在`controllers.yaml`中配置并实现相应的控制器类。

## 9. 常见问题与故障排除

### 9.1 CAN接口问题

- **错误信息**：`Unable to write: Socket can0 not open`
- **解决方案**：
  1. 检查CAN接口是否已正确配置：`ip -s link show can0`
  2. 确保用户有CAN设备访问权限：`sudo usermod -a -G dialout $USER`
  3. 检查CAN接口是否存在：`ls /sys/class/net/can0`

### 9.2 硬件接口加载失败

- **错误信息**：`Failed to load hardware interface plugin`
- **解决方案**：
  1. 检查插件声明文件`dmbot_hardware_interface.xml`是否正确
  2. 确保硬件接口库已正确编译为共享库
  3. 检查URDF中的硬件接口名称是否正确

### 9.3 控制器加载失败

- **错误信息**：`Failed to configure controller`
- **解决方案**：
  1. 检查控制器配置文件`controllers.yaml`是否正确
  2. 确保控制器依赖的硬件接口已正确实现
  3. 检查关节名称是否与URDF一致

## 10. 测试与调试

### 10.1 检查硬件接口状态

```bash
# 检查硬件接口是否激活
ros2 control list_hardware_interfaces
```

### 10.2 检查控制器状态

```bash
# 列出所有控制器
ros2 control list_controllers
```

### 10.3 查看关节状态

```bash
ros2 topic echo /joint_states
```

## 11. 扩展与定制

### 11.1 添加新的控制模式

可以通过修改`DmbotHardwareInterface`类添加新的控制模式：

1. 在`export_state_interfaces()`和`export_command_interfaces()`中添加新接口
2. 在`read()`和`write()`方法中实现相应的通信逻辑
3. 更新参数配置以支持新的控制模式

### 11.2 支持更多电机型号

在`damiao.h`中添加新的电机型号定义，并在`motor_hardware_interface.cpp`中更新电机初始化逻辑。

## 12. 许可证

TODO