# 达妙电机ROS2控制包

## 1. 简介

这是一个基于ROS2 Humble的达妙电机控制包，用于通过CAN/CANFD接口控制达妙系列电机。

## 2. 功能特性

- 支持多种达妙电机型号（DM3507, DM4310, DM4340, DM6006, DM6248P等）
- 支持CAN和CANFD通信模式
- 支持多种控制模式：MIT模式、位置速度模式、速度模式
- 实时发布电机状态（位置、速度、力矩）
- 提供命令接口控制电机

## 3. 安装与构建

### 3.1 依赖

- ROS2 Humble
- CAN/CANFD硬件支持
- 编译工具链

### 3.2 构建

```bash
# 进入工作空间
cd /home/abc/rx_arm

# 构建包
colcon build --packages-select dmbot_serial

# 刷新环境
source install/setup.bash
```

## 4. 使用方法

### 4.1 配置CAN接口

在运行节点前，需要先配置CAN接口：

```bash
# 启用CAN接口
sudo ip link set can0 up type can bitrate 1000000

# 如果使用CANFD
sudo ip link set can0 up type can bitrate 1000000 dbitrate 5000000 fd on
```

### 4.2 运行电机控制节点

#### 4.2.1 基本运行

```bash
ros2 run dmbot_serial motor_controller_node
```

#### 4.2.2 使用参数运行

```bash
ros2 run dmbot_serial motor_controller_node --ros-args \n  -p can_interface:=can0 \n  -p motor_ids:=[1,2] \n  -p motor_types:=["DM4310","DM4310"] \n  -p control_mode:=0 \n  -p use_canfd:=true
```

### 4.3 参数说明

| 参数名 | 类型 | 默认值 | 说明 |
|--------|------|--------|------|
| can_interface | string | can0 | CAN接口名称 |
| motor_ids | vector<int> | [1] | 电机ID列表 |
| motor_types | vector<string> | ["DM4310"] | 电机类型列表，与motor_ids一一对应 |
| control_mode | int | 0 | 控制模式：0=MIT, 1=位置速度, 2=速度, 3=位置力 |
| use_canfd | bool | true | 是否使用CANFD模式 |

### 4.4 话题接口

#### 4.4.1 发布话题

- **/joint_states** (sensor_msgs/msg/JointState)
  - 发布电机的实时状态（位置、速度、力矩）

#### 4.4.2 订阅话题

- **/motor_commands** (std_msgs/msg/Float64MultiArray)
  - 接收电机控制命令

### 4.5 控制命令格式

控制命令使用Float64MultiArray消息，数据格式根据控制模式不同而变化：

#### MIT模式命令（control_mode=0）
```
[data] = [motor_id, 3, kp, kd, q, dq, tau]
```

#### 位置控制命令（control_mode=1）
```
[data] = [motor_id, 0, position, velocity]
```

#### 速度控制命令（control_mode=2）
```
[data] = [motor_id, 1, velocity]
```

## 5. 示例

### 5.1 使用ROS2命令行发送命令

#### 设置电机1的位置（MIT模式）
```bash
ros2 topic pub /motor_commands std_msgs/msg/Float64MultiArray "{
  data: [1, 3, 100.0, 1.0, 1.57, 0.0, 0.0]
}"
```

#### 设置电机2的速度（速度模式）
```bash
ros2 topic pub /motor_commands std_msgs/msg/Float64MultiArray "{
  data: [2, 1, 0.5]
}"
```

### 5.2 查看电机状态

```bash
ros2 topic echo /joint_states
```

## 6. 故障排除

### 6.1 CAN接口无法打开
- 检查CAN接口名称是否正确
- 检查CAN接口是否已启用
- 检查用户是否有CAN设备访问权限

### 6.2 电机无响应
- 检查电机ID是否正确
- 检查控制模式是否匹配
- 检查CAN总线连接是否正常
- 检查电机是否已正确供电

## 7. 支持的电机型号

- DM3507
- DM4310
- DM4310_48V
- DM4340
- DM4340_48V
- DM6006
- DM6248P
- DM8006
- DM8009
- DM10010L
- DM10010
- DMH3510
- DMH6215
- DMS3519
- DMG6220

## 8. 许可证

TODO