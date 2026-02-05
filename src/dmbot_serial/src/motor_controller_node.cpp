#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>
#include <sensor_msgs/msg/joint_state.hpp>
#include "dmbot_serial/protocol/damiao.h"
#include <csignal>
#include <vector>
#include <memory>
#include <string>
#include <chrono>
#include <thread>

// 原子标志，用于安全地跨线程修改
std::atomic<bool> running(true);

// Ctrl+C 触发的信号处理函数
void signalHandler(int signum) {
    running = false;
    RCLCPP_INFO(rclcpp::get_logger("motor_controller_node"), "Interrupt signal received. Shutting down...");
}

class MotorControllerNode : public rclcpp::Node {
public:
    MotorControllerNode() : Node("motor_controller_node") {
        // 声明参数
        this->declare_parameter<std::string>("can_interface", "can0");
        this->declare_parameter<std::vector<int>>("motor_ids", {1});
        this->declare_parameter<std::vector<std::string>>("motor_types", {"DM4310"});
        this->declare_parameter<int>("control_mode", 0); // 0: MIT, 1: POS_VEL, 2: VEL
        this->declare_parameter<bool>("use_canfd", true);
        
        // 获取参数
        std::string can_interface = this->get_parameter("can_interface").as_string();
        auto motor_ids_int64 = this->get_parameter("motor_ids").as_integer_array();
        std::vector<int> motor_ids;
        for (const auto& id : motor_ids_int64) {
            motor_ids.push_back(static_cast<int>(id));
        }
        std::vector<std::string> motor_types = this->get_parameter("motor_types").as_string_array();
        int control_mode = this->get_parameter("control_mode").as_int();
        bool use_canfd = this->get_parameter("use_canfd").as_bool();
        
        // 初始化电机数据
        std::vector<damiao::DmActData> init_data;
        for (size_t i = 0; i < motor_ids.size(); ++i) {
            damiao::DmActData data;
            data.can_id = motor_ids[i];
            data.mst_id = motor_ids[i] + 0x10; // 假设反馈ID是控制ID+0x10
            
            // 设置电机类型
            if (motor_types[i] == "DM3507") data.motorType = damiao::DM3507;
            else if (motor_types[i] == "DM4310") data.motorType = damiao::DM4310;
            else if (motor_types[i] == "DM4310_48V") data.motorType = damiao::DM4310_48V;
            else if (motor_types[i] == "DM4340") data.motorType = damiao::DM4340;
            else if (motor_types[i] == "DM4340_48V") data.motorType = damiao::DM4340_48V;
            else if (motor_types[i] == "DM6006") data.motorType = damiao::DM6006;
            else if (motor_types[i] == "DM6248P") data.motorType = damiao::DM6248P;
            else if (motor_types[i] == "DM8006") data.motorType = damiao::DM8006;
            else if (motor_types[i] == "DM8009") data.motorType = damiao::DM8009;
            else if (motor_types[i] == "DM10010L") data.motorType = damiao::DM10010L;
            else if (motor_types[i] == "DM10010") data.motorType = damiao::DM10010;
            else if (motor_types[i] == "DMH3510") data.motorType = damiao::DMH3510;
            else if (motor_types[i] == "DMH6215") data.motorType = damiao::DMH6215;
            else if (motor_types[i] == "DMS3519") data.motorType = damiao::DMS3519;
            else if (motor_types[i] == "DMG6220") data.motorType = damiao::DMG6220;
            else {
                RCLCPP_ERROR(this->get_logger(), "Unknown motor type: %s, using DM4310 as default", motor_types[i].c_str());
                data.motorType = damiao::DM4310;
            }
            
            // 设置控制模式
            if (control_mode == 0) data.mode = damiao::MIT_MODE;
            else if (control_mode == 1) data.mode = damiao::POS_VEL_MODE;
            else if (control_mode == 2) data.mode = damiao::VEL_MODE;
            else if (control_mode == 3) data.mode = damiao::POS_FORCE_MODE;
            else {
                RCLCPP_ERROR(this->get_logger(), "Unknown control mode: %d, using MIT mode as default", control_mode);
                data.mode = damiao::MIT_MODE;
            }
            
            init_data.push_back(data);
        }
        
        // 初始化电机控制器
        damiao::Can_control_Mode can_mode = use_canfd ? damiao::canfd : damiao::can;
        motor_controller_ = std::make_shared<damiao::Motor_Control>(can_interface, &init_data, can_mode);
        
        // 创建发布者和订阅者
        joint_state_publisher_ = this->create_publisher<sensor_msgs::msg::JointState>("joint_states", 10);
        cmd_subscription_ = this->create_subscription<std_msgs::msg::Float64MultiArray>(
            "motor_commands", 10, 
            std::bind(&MotorControllerNode::cmdCallback, this, std::placeholders::_1));
        
        // 创建定时器，定期发布关节状态
        state_timer_ = this->create_wall_timer(
            std::chrono::milliseconds(10), 
            std::bind(&MotorControllerNode::publishJointStates, this));
        
        RCLCPP_INFO(this->get_logger(), "Motor controller node initialized with %zu motors on %s", 
                   motor_ids.size(), can_interface.c_str());
    }
    
    ~MotorControllerNode() {
        RCLCPP_INFO(this->get_logger(), "Shutting down motor controller...");
        motor_controller_->disable_all();
    }
    
    void cmdCallback(const std_msgs::msg::Float64MultiArray::SharedPtr msg) {
        if (msg->data.size() < 3) {
            RCLCPP_ERROR(this->get_logger(), "Invalid command: expected at least 3 values (id, type, value)");
            return;
        }
        
        int motor_id = static_cast<int>(msg->data[0]);
        int cmd_type = static_cast<int>(msg->data[1]); // 0: pos, 1: vel, 2: eff, 3: mit
        
        auto motor = motor_controller_->getMotor(motor_id);
        if (!motor) {
            RCLCPP_ERROR(this->get_logger(), "Motor with id %d not found", motor_id);
            return;
        }
        
        if (cmd_type == 3) { // MIT mode: kp, kd, q, dq, tau
            if (msg->data.size() < 7) {
                RCLCPP_ERROR(this->get_logger(), "Invalid MIT command: expected 7 values (id, type, kp, kd, q, dq, tau)");
                return;
            }
            float kp = static_cast<float>(msg->data[2]);
            float kd = static_cast<float>(msg->data[3]);
            float q = static_cast<float>(msg->data[4]);
            float dq = static_cast<float>(msg->data[5]);
            float tau = static_cast<float>(msg->data[6]);
            motor_controller_->control_mit(*motor, kp, kd, q, dq, tau);
        } else if (cmd_type == 0) { // Position control
            float pos = static_cast<float>(msg->data[2]);
            float vel = 0.0;
            if (msg->data.size() > 3) vel = static_cast<float>(msg->data[3]);
            motor_controller_->control_pos_vel(*motor, pos, vel);
        } else if (cmd_type == 1) { // Velocity control
            float vel = static_cast<float>(msg->data[2]);
            motor_controller_->control_vel(*motor, vel);
        }
    }
    
    void publishJointStates() {
        auto msg = std::make_unique<sensor_msgs::msg::JointState>();
        msg->header.stamp = this->now();
        
        // 假设电机ID从1开始
        for (uint16_t id = 1; id <= 10; ++id) { // 最多10个电机
            auto motor = motor_controller_->getMotor(id);
            if (motor) {
                std::string joint_name = "motor_" + std::to_string(id);
                msg->name.push_back(joint_name);
                msg->position.push_back(motor->Get_Position());
                msg->velocity.push_back(motor->Get_Velocity());
                msg->effort.push_back(motor->Get_tau());
            }
        }
        
        joint_state_publisher_->publish(std::move(msg));
    }
    
private:
    std::shared_ptr<damiao::Motor_Control> motor_controller_;
    rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr joint_state_publisher_;
    rclcpp::Subscription<std_msgs::msg::Float64MultiArray>::SharedPtr cmd_subscription_;
    rclcpp::TimerBase::SharedPtr state_timer_;
};

int main(int argc, char** argv) {
    // 初始化ROS2
    rclcpp::init(argc, argv);
    
    // 设置信号处理
    std::signal(SIGINT, signalHandler);
    
    // 创建节点
    auto node = std::make_shared<MotorControllerNode>();
    
    // 运行节点
    while (running && rclcpp::ok()) {
        rclcpp::spin_some(node);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    
    // 关闭ROS2
    rclcpp::shutdown();
    
    std::cout << "Program exited safely." << std::endl;
    return 0;
}