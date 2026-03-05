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
│   │   │   ├── motor_hardware_interface.cpp  # ROS2 Control硬件接口
│   │   │   └── test.cpp        # 测试程序
│   │   ├── CMakeLists.txt      # CMake配置
│   │   ├── package.xml         # ROS2包配置
│   │   └── dmbot_hardware_interface.xml  # 硬件接口插件描述
│   ├── rx_arm_description/     # 机械臂描述包
│   │   ├── meshes/             # 网格模型文件
│   │   │   ├── collision/      # 碰撞模型
│   │   │   └── visual/         # 视觉模型
│   │   ├── launch/             # 启动文件
│   │   ├── TRLC-DK1-Follower.urdf  # URDF模型
│   │   ├── CMakeLists.txt      # CMake配置
│   │   └── package.xml         # ROS包配置
│   └── rx_moveit/              # MoveIt2配置包
│       ├── config/             # 配置文件
│       ├── launch/             # 启动文件
│       ├── CMakeLists.txt      # CMake配置
│       └── package.xml         # ROS包配置
├── install/                    # 安装目录
├── build/                      # 构建目录
└── log/                        # 日志目录
```

## 硬件配置

- Ubuntu 22.04 x86_64 操作系统
- ROS2 Humble 版本
- 6个达妙电机（关节1-3: DM4340，关节4-6: DM4310）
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
colcon build --packages-select dmbot_serial rx_arm_description rx_moveit

# 刷新环境
source install/setup.bash
```

### 3. 启动机器人模型显示

```bash
# 启动RViz显示机器人模型
ros2 launch rx_arm_description display.launch.py

# 如果不需要GUI
ros2 launch rx_arm_description display.launch.py gui:=false
```



### 4. 使用ROS2 Control

#### 4.1 启动硬件接口和控制器

```bash
# 启动完整的ROS2 Control系统
ros2 launch rx_moveit demo.launch.py

# 仅启动机器人状态发布
ros2 launch rx_moveit rsp.launch.py

# 仅启动控制器
ros2 launch rx_moveit spawn_controllers.launch.py
```

#### 5.2 控制器配置

- **关节状态广播器**：发布关节状态信息
- **轨迹控制器**：处理关节轨迹命令（`joint_trajectory_controller/JointTrajectoryController`）

#### 5.3 硬件接口参数

| 参数名 | 类型 | 默认值 | 说明 |
|--------|------|--------|------|
| can_interface | string | can0 | CAN接口名称 |
| motor_ids | vector<int> | [1,2,3,4,5,6] | 电机ID列表 |
| motor_types | vector<string> | ["DM4340","DM4340","DM4340","DM4310","DM4310","DM4310"] | 电机类型列表 |
| control_mode | int | 0 | 控制模式（0: MIT模式, 1: 位置速度模式, 2: 速度模式） |
| use_canfd | bool | true | 是否使用CANFD模式 |

### 6. 使用MoveIt2进行运动规划

```bash
# 启动完整的MoveIt2演示（包含RViz、运动规划等）
ros2 launch rx_moveit demo.launch.py

# 仅启动MoveGroup节点
ros2 launch rx_moveit move_group.launch.py

# 仅启动RViz可视化
ros2 launch rx_moveit moveit_rviz.launch.py

# 配置MoveIt2
ros2 launch moveit_setup_assistant setup_assistant.launch.py
```

## Topic控制接口（电机命令 测试用）
### 4. 运行电机控制节点


### 1. 电机命令接口

```bash
# 运行电机控制节点
ros2 run dmbot_serial motor_controller_node

# 使用参数运行
ros2 run dmbot_serial motor_controller_node --ros-args \
  -p can_interface:=can0 \
  -p motor_ids:=[1,2,3,4,5,6] \
  -p motor_types:=["DM4340","DM4340","DM4340","DM4310","DM4310","DM4310"] \
  -p control_mode:=0 \
  -p use_canfd:=true
```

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
   - 自动重连功能
   - 错误处理机制

2. **ROS2 Control集成**
   - 硬件接口实现（SystemInterface）
   - 支持位置、速度、力矩控制接口
   - 控制器管理器配置
   - 关节状态广播
   - 碰撞检测配置

3. **MoveIt2集成**
   - 运动规划配置
   - 控制器配置
   - RViz可视化界面
   - 逆运动学求解
   - 轨迹执行

4. **机械臂模型**
   - URDF模型创建
   - 网格模型加载
   - RViz可视化配置
   - 碰撞模型配置

5. **机器人状态发布**
   - 关节状态发布
   - TF变换发布

### 待实现功能

1. 末端执行器（夹爪）控制
2. 相机功能
3. 视觉引导功能
4. 路径规划优化

## 注意事项

1. 在使用前，请确保USB转CANFD设备已正确连接，并设置了正确的设备序列号
2. 确保所有电机都已正确接线，并在末端电机接一个120欧的终端电阻
3. 首次使用前，建议先运行电机测试程序，确保每个电机都能正常工作
4. 在实际应用中，请根据需要调整控制参数和限位值
5. 启动RViz前，请确保已启用CAN接口
6. 确保URDF文件中的网格路径使用 `package://rx_arm_description/meshes/` 格式

## 故障排除

### 电机控制问题

1. **电机无法使能**：
   - 检查CAN接口是否正确配置
   - 检查电机ID是否正确
   - 检查设备权限（是否需要sudo）
   - 检查CAN总线是否有终端电阻

2. **CAN通信错误**：
   - 检查USB转CANFD设备是否正确连接
   - 检查CAN接口波特率设置
   - 检查电机接线是否正确
   - 检查是否有其他设备占用CAN接口

### ROS2 Control问题

3. **硬件接口初始化失败**：
   - 检查CAN接口是否可用
   - 检查电机ID配置是否正确
   - 检查电机类型配置是否与实际电机匹配
   - 查看日志获取详细错误信息

4. **控制器加载失败**：
   - 检查控制器配置文件是否正确
   - 确保硬件接口已正确实现所需的控制模式
   - 检查控制器依赖是否已安装
   - 查看日志获取详细错误信息
   - 确保控制器类型正确设置（如 `joint_trajectory_controller/JointTrajectoryController`）

5. **编译错误**：
   - **依赖问题**：确保所有ROS2 Control依赖已正确安装
   - **包名拼写错误**：确保使用正确的包名 `rx_arm_description`
   - **语法错误**：检查代码中的语法错误，如多余的 `#include` 语句

### MoveIt2问题

6. **运动规划失败**：
   - 检查关节限位和碰撞检测设置
   - 确保机器人处于安全起始位置
   - 检查逆运动学求解器配置
   - 检查机器人状态是否正确发布

7. **RViz可视化问题**：
   - 检查URDF文件中的网格资源路径是否正确
   - 确保已构建并安装了rx_arm_description包
   - 检查rviz配置文件是否正确
   - 检查TF变换是否正确发布

### 通用问题

8. **夹爪无法正常工作**：
   - 检查夹爪控制器的配置
   - 确保夹爪电机已正确接线

9. **节点启动失败**：
   - 检查ROS2环境是否正确设置
   - 确保所有依赖包已安装
   - 查看日志获取详细错误信息

10. **网格路径错误**：
    - 确保URDF文件中的网格路径使用 `package://rx_arm_description/meshes/` 格式
    - 确保网格文件已正确放置在对应目录

11. **CAN缓冲区满**：
    - 检查CAN总线负载
    - 确保电机ID配置正确
    - 检查是否有不必要的电机ID被配置

12. **包名错误**：
    - 确保所有配置文件中使用正确的包名 `rx_arm_description`（注意拼写）

## 联系方式

如有问题或建议，请联系项目维护人员。