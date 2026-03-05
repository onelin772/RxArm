#include "dmbot_serial/motor_hardware_interface.hpp"
#include <rclcpp/rclcpp.hpp>
#include <algorithm>
#include <string>
#include <vector>

namespace dmbot_serial_hardware {

DmbotHardwareInterface::~DmbotHardwareInterface() {
  if (motor_controller_) {
    motor_controller_->disable_all();
  }
}

hardware_interface::CallbackReturn DmbotHardwareInterface::on_init(const hardware_interface::HardwareInfo &info) {
  if (hardware_interface::SystemInterface::on_init(info) != hardware_interface::CallbackReturn::SUCCESS) {
    return hardware_interface::CallbackReturn::ERROR;
  }

  // Initialize joint data
  joint_positions_.resize(info_.joints.size(), 0.0);
  joint_velocities_.resize(info_.joints.size(), 0.0);
  joint_efforts_.resize(info_.joints.size(), 0.0);
  joint_position_commands_.resize(info_.joints.size(), 0.0);
  joint_velocity_commands_.resize(info_.joints.size(), 0.0);
  joint_effort_commands_.resize(info_.joints.size(), 0.0);

  // Get configuration parameters from hardware info
  for (const auto &parameter : info_.hardware_parameters) {
    if (parameter.first == "can_interface") {
      can_interface_ = parameter.second;
    } else if (parameter.first == "control_mode") {
      control_mode_ = std::stoi(parameter.second);
    } else if (parameter.first == "use_canfd") {
      use_canfd_ = (parameter.second == "true" || parameter.second == "1");
    } else if (parameter.first == "motor_ids") {
      // Parse motor_ids from JSON array format or comma-separated string
      std::string ids_str = parameter.second;
      
      // Remove brackets if present (JSON array format)
      if (ids_str.front() == '[' && ids_str.back() == ']') {
        ids_str = ids_str.substr(1, ids_str.size() - 2);
      }
      
      // Parse as comma-separated string
      size_t pos = 0;
      while ((pos = ids_str.find(",")) != std::string::npos) {
        // Remove whitespace and convert to integer
        std::string id_str = ids_str.substr(0, pos);
        id_str.erase(std::remove_if(id_str.begin(), id_str.end(), isspace), id_str.end());
        motor_ids_.push_back(std::stoi(id_str));
        ids_str.erase(0, pos + 1);
      }
      
      // Process the last ID
      ids_str.erase(std::remove_if(ids_str.begin(), ids_str.end(), isspace), ids_str.end());
      if (!ids_str.empty()) {
        motor_ids_.push_back(std::stoi(ids_str));
      }
    } else if (parameter.first == "motor_types") {
      // Parse motor_types from JSON array format or comma-separated string
      std::string types_str = parameter.second;
      
      // Remove brackets if present (JSON array format)
      if (types_str.front() == '[' && types_str.back() == ']') {
        types_str = types_str.substr(1, types_str.size() - 2);
      }
      
      // Remove quotes if present
      types_str.erase(std::remove(types_str.begin(), types_str.end(), '"'), types_str.end());
      
      // Parse as comma-separated string
      size_t pos = 0;
      while ((pos = types_str.find(",")) != std::string::npos) {
        // Remove whitespace and add to vector
        std::string type_str = types_str.substr(0, pos);
        type_str.erase(std::remove_if(type_str.begin(), type_str.end(), isspace), type_str.end());
        motor_types_.push_back(type_str);
        types_str.erase(0, pos + 1);
      }
      
      // Process the last type
      types_str.erase(std::remove_if(types_str.begin(), types_str.end(), isspace), types_str.end());
      if (!types_str.empty()) {
        motor_types_.push_back(types_str);
      }
    }
  }

  // Validate configuration
  if (motor_ids_.size() != info_.joints.size()) {
    RCLCPP_ERROR(rclcpp::get_logger("DmbotHardwareInterface"),
                "Number of motor_ids (%zu) doesn't match number of joints (%zu)",
                motor_ids_.size(), info_.joints.size());
    return hardware_interface::CallbackReturn::ERROR;
  }

  if (motor_types_.empty()) {
    // Default to DM4310 if no types specified
    motor_types_.resize(motor_ids_.size(), "DM4310");
  } else if (motor_types_.size() != motor_ids_.size()) {
    RCLCPP_ERROR(rclcpp::get_logger("DmbotHardwareInterface"),
                "Number of motor_types (%zu) doesn't match number of joints (%zu)",
                motor_types_.size(), info_.joints.size());
    return hardware_interface::CallbackReturn::ERROR;
  }

  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn DmbotHardwareInterface::on_configure(const rclcpp_lifecycle::State &previous_state) {
  RCLCPP_INFO(rclcpp::get_logger("DmbotHardwareInterface"), "Configuring hardware interface");

  // Initialize motor data
  std::vector<damiao::DmActData> init_data;
  for (size_t i = 0; i < motor_ids_.size(); ++i) {
    damiao::DmActData data;
    data.can_id = motor_ids_[i];
    data.mst_id = motor_ids_[i] + 0x10; // Feedback ID is control ID + 0x10

    // Set motor type
    const std::string &motor_type = motor_types_[i];
    if (motor_type == "DM3507") data.motorType = damiao::DM3507;
    else if (motor_type == "DM4310") data.motorType = damiao::DM4310;
    else if (motor_type == "DM4310_48V") data.motorType = damiao::DM4310_48V;
    else if (motor_type == "DM4340") data.motorType = damiao::DM4340;
    else if (motor_type == "DM4340_48V") data.motorType = damiao::DM4340_48V;
    else if (motor_type == "DM6006") data.motorType = damiao::DM6006;
    else if (motor_type == "DM6248P") data.motorType = damiao::DM6248P;
    else if (motor_type == "DM8006") data.motorType = damiao::DM8006;
    else if (motor_type == "DM8009") data.motorType = damiao::DM8009;
    else if (motor_type == "DM10010L") data.motorType = damiao::DM10010L;
    else if (motor_type == "DM10010") data.motorType = damiao::DM10010;
    else if (motor_type == "DMH3510") data.motorType = damiao::DMH3510;
    else if (motor_type == "DMH6215") data.motorType = damiao::DMH6215;
    else if (motor_type == "DMS3519") data.motorType = damiao::DMS3519;
    else if (motor_type == "DMG6220") data.motorType = damiao::DMG6220;
    else {
      RCLCPP_ERROR(rclcpp::get_logger("DmbotHardwareInterface"),
                  "Unknown motor type: %s, using DM4310 as default", motor_type.c_str());
      data.motorType = damiao::DM4310;
    }

    // Set control mode
    if (control_mode_ == 0) data.mode = damiao::MIT_MODE;
    else if (control_mode_ == 1) data.mode = damiao::POS_VEL_MODE;
    else if (control_mode_ == 2) data.mode = damiao::VEL_MODE;
    else if (control_mode_ == 3) data.mode = damiao::POS_FORCE_MODE;
    else {
      RCLCPP_ERROR(rclcpp::get_logger("DmbotHardwareInterface"),
                  "Unknown control mode: %d, using MIT mode as default", control_mode_);
      data.mode = damiao::MIT_MODE;
    }

    init_data.push_back(data);
  }

  // Initialize motor controller
  damiao::Can_control_Mode can_mode = use_canfd_ ? damiao::canfd : damiao::can;
  motor_controller_ = std::make_shared<damiao::Motor_Control>(can_interface_, &init_data, can_mode);

  RCLCPP_INFO(rclcpp::get_logger("DmbotHardwareInterface"),
              "Initialized motor controller with %zu motors on %s",
              motor_ids_.size(), can_interface_.c_str());

  return hardware_interface::CallbackReturn::SUCCESS;
}

std::vector<hardware_interface::StateInterface> DmbotHardwareInterface::export_state_interfaces() {
  std::vector<hardware_interface::StateInterface> state_interfaces;

  // Export position, velocity, and effort state interfaces for each joint
  for (size_t i = 0; i < info_.joints.size(); ++i) {
    state_interfaces.emplace_back(
      hardware_interface::StateInterface(
        info_.joints[i].name,
        "position",
        &joint_positions_[i]
      )
    );
    state_interfaces.emplace_back(
      hardware_interface::StateInterface(
        info_.joints[i].name,
        "velocity",
        &joint_velocities_[i]
      )
    );
    state_interfaces.emplace_back(
      hardware_interface::StateInterface(
        info_.joints[i].name,
        "effort",
        &joint_efforts_[i]
      )
    );
  }

  return state_interfaces;
}

std::vector<hardware_interface::CommandInterface> DmbotHardwareInterface::export_command_interfaces() {
  std::vector<hardware_interface::CommandInterface> command_interfaces;

  // Export position, velocity, and effort command interfaces for each joint
  for (size_t i = 0; i < info_.joints.size(); ++i) {
    command_interfaces.emplace_back(
      hardware_interface::CommandInterface(
        info_.joints[i].name,
        "position",
        &joint_position_commands_[i]
      )
    );
    command_interfaces.emplace_back(
      hardware_interface::CommandInterface(
        info_.joints[i].name,
        "velocity",
        &joint_velocity_commands_[i]
      )
    );
    command_interfaces.emplace_back(
      hardware_interface::CommandInterface(
        info_.joints[i].name,
        "effort",
        &joint_effort_commands_[i]
      )
    );
  }

  return command_interfaces;
}

hardware_interface::CallbackReturn DmbotHardwareInterface::on_activate(const rclcpp_lifecycle::State &previous_state) {
  RCLCPP_INFO(rclcpp::get_logger("DmbotHardwareInterface"), "Activating hardware interface");
  
  // Enable motors with the configured control mode
  if (motor_controller_) {
    motor_controller_->enable_all(control_mode_);
  }

  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn DmbotHardwareInterface::on_deactivate(const rclcpp_lifecycle::State &previous_state) {
  RCLCPP_INFO(rclcpp::get_logger("DmbotHardwareInterface"), "Deactivating hardware interface");
  
  // Disable motors
  if (motor_controller_) {
    motor_controller_->disable_all();
  }

  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::return_type DmbotHardwareInterface::read(const rclcpp::Time &time, const rclcpp::Duration &period) {
  // Read motor states from hardware
  for (size_t i = 0; i < info_.joints.size(); ++i) {
    int motor_id = motor_ids_[i];
    auto motor = motor_controller_->getMotor(motor_id);
    
    if (motor) {
      joint_positions_[i] = motor->Get_Position();
      joint_velocities_[i] = motor->Get_Velocity();
      joint_efforts_[i] = motor->Get_tau();
    }
  }

  return hardware_interface::return_type::OK;
}

hardware_interface::return_type DmbotHardwareInterface::write(const rclcpp::Time &time, const rclcpp::Duration &period) {
  // Write commands to hardware
  for (size_t i = 0; i < info_.joints.size(); ++i) {
    int motor_id = motor_ids_[i];
    auto motor = motor_controller_->getMotor(motor_id);
    
    if (!motor) {
      RCLCPP_ERROR(rclcpp::get_logger("DmbotHardwareInterface"), "Motor with id %d not found", motor_id);
      continue;
    }

    // Determine control mode from joint interface
    bool position_cmd = false;
    bool velocity_cmd = false;
    bool effort_cmd = false;
    
    for (const auto &interface : info_.joints[i].command_interfaces) {
      if (interface.name == "position") position_cmd = true;
      else if (interface.name == "velocity") velocity_cmd = true;
      else if (interface.name == "effort") effort_cmd = true;
    }

    // Send appropriate command based on control mode
    if (control_mode_ == 0) { // MIT mode
      // Use kp=100, kd=1 as default gains
      motor_controller_->control_mit(*motor, 100.0, 1.0, 
                                    joint_position_commands_[i], 
                                    joint_velocity_commands_[i], 
                                    joint_effort_commands_[i]);
    } else if (control_mode_ == 1) { // POS_VEL mode
      motor_controller_->control_pos_vel(*motor, 
                                        joint_position_commands_[i], 
                                        joint_velocity_commands_[i]);
    } else if (control_mode_ == 2) { // VEL mode
      motor_controller_->control_vel(*motor, joint_velocity_commands_[i]);
    }
  }

  return hardware_interface::return_type::OK;
}

} // namespace dmbot_serial_hardware

// Export hardware interface plugin
#include <pluginlib/class_list_macros.hpp>
PLUGINLIB_EXPORT_CLASS(dmbot_serial_hardware::DmbotHardwareInterface, hardware_interface::SystemInterface)
