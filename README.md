# RxArm 6-DOF Robot Arm

## 目录结构

```
rx_arm/
├── src/
│   ├── dmbot_serial/           # 达妙电机控制包
│   │   ├── include/            # 头文件
│   │   ├── src/                # 源代码
│   │   │   ├── protocol/       # 通信协议实现
│   │   │   ├── motor_controller_node.cpp  # ROS2电机控制节点
│   │   │   └── test.cpp        # 测试程序
│   │   ├── CMakeLists.txt      # CMake配置
│   │   └── package.ros2.xml    # ROS2包配置
│   └── rx_arm_describtion/     # 机械臂描述包
│       ├── meshes/             # 网格模型文件
│       │   ├── collision/      # 碰撞模型
│       │   └── visual/         # 视觉模型
│       ├── rviz/               # RViz配置文件
│       ├── TRLC-DK1-Follower.urdf  # URDF模型
│       ├── TRLC-DK1-Follower.srdf  # SRDF配置
│       ├── CMakeLists.txt      # CMake配置
│       └── package.xml         # ROS包配置
├── install/                    # 安装目录
├── build/                      # 构建目录
└── log/                        # 日志目录
```

## 硬件配置

- Ubuntu 22.04 x86_64 操作系统
- ROS2 Humble 版本
- 6个达妙DM4310电机
- USB转CANFD设备
- 6轴机械臂结构

## 使用说明

### 1. 配置CAN接口

```bash
# 启用CAN接口
sudo ip link set can0 up type can bitrate 1000000

# 如果使用CANFD
sudo ip link set can0 up type can bitrate 1000000 dbitrate 5000000 fd on
```

### 2. 构建项目

```bash
# 进入工作空间
cd /home/abc/rx_arm

# 构建所有包
colcon build

# 或仅构建特定包
colcon build --packages-select dmbot_serial rx_arm_describtion

# 刷新环境
source install/setup.bash
```

### 3. 启动机器人模型显示

```bash
# 启动RViz显示机器人模型
ros2 launch rx_arm_describtion display.launch.py

# 如果不需要GUI
ros2 launch rx_arm_describtion display.launch.py gui:=false
```

### 4. 运行电机控制节点

```bash
# 运行电机控制节点
ros2 run dmbot_serial motor_controller_node

# 使用参数运行
ros2 run dmbot_serial motor_controller_node --ros-args \
  -p can_interface:=can0 \
  -p motor_ids:=[1,2,3,4,5,6] \
  -p motor_types:=["DM4310","DM4310","DM4310","DM4310","DM4310","DM4310"] \
  -p control_mode:=0 \
  -p use_canfd:=true
```

## 控制接口

### 1. 电机命令接口

#### 话题名称：`motor_commands`
#### 消息类型：`std_msgs/msg/Float64MultiArray`

#### 命令格式

- **MIT模式**（位置、速度、力矩控制）：
  ```
  [motor_id, 3, kp, kd, q, dq, tau]
  ```
  - `motor_id`：电机ID
  - `kp`：位置增益
  - `kd`：速度增益
  - `q`：目标位置（弧度）
  - `dq`：目标速度（弧度/秒）
  - `tau`：目标力矩（牛顿·米）

- **位置速度模式**：
  ```
  [motor_id, 0, pos, vel]
  ```
  - `pos`：目标位置（弧度）
  - `vel`：目标速度（弧度/秒）

- **速度模式**：
  ```
  [motor_id, 1, vel]
  ```
  - `vel`：目标速度（弧度/秒）

#### 示例

```bash
# MIT模式命令：电机1，kp=100，kd=1，位置=0，速度=0，力矩=0
ros2 topic pub /motor_commands std_msgs/msg/Float64MultiArray "{
  data: [1, 3, 100.0, 1.0, 0.0, 0.0, 0.0]
}"

# 速度控制命令：电机2，速度=0.5弧度/秒
ros2 topic pub /motor_commands std_msgs/msg/Float64MultiArray "{
  data: [2, 1, 0.5]
}"
```

### 2. 关节状态接口

#### 话题名称：`joint_states`
#### 消息类型：`sensor_msgs/msg/JointState`

包含机械臂各关节的位置、速度和力矩信息。

## 项目进展

### 已完成功能

1. **达妙电机ROS2集成**
   - 支持CAN/CANFD通信
   - 支持多种控制模式（MIT、位置速度、速度）
   - 实时发布电机状态

2. **机械臂模型**
   - URDF模型创建
   - 网格模型加载
   - RViz可视化配置

3. **机器人状态发布**
   - 关节状态发布
   - TF变换发布

### 待实现功能

1. 逆运动学控制
2. 运动规划
3. 末端执行器控制
4. 碰撞检测

## 注意事项

1. 在使用前，请确保USB转CANFD设备已正确连接，并设置了正确的设备序列号
2. 确保所有电机都已正确接线，并在末端电机接一个120欧的终端电阻
3. 首次使用前，建议先运行电机测试程序，确保每个电机都能正常工作
4. 在实际应用中，请根据需要调整控制参数和限位值
5. 启动RViz前，请确保已启用CAN接口

## 故障排除

1. **电机无法使能**：
   - 检查CAN接口是否正确配置
   - 检查电机ID是否正确
   - 检查设备权限（是否需要sudo）

2. **RViz中看不到机器人模型**：
   - 检查URDF文件中的网格资源路径是否正确
   - 确保已构建并安装了rx_arm_describtion包
   - 检查rviz配置文件是否正确

3. **运动规划失败**：
   - 检查关节限位和碰撞检测设置
   - 确保机器人处于安全起始位置

4. **夹爪无法正常工作**：
   - 检查夹爪控制器的配置
   - 确保夹爪电机已正确接线

## 联系方式

如有问题或建议，请联系项目维护人员。