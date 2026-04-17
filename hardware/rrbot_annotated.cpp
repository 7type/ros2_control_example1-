// Copyright 2020 ros2_control Development Team
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "ros2_control_demo_example_1/rrbot.hpp"

#include <chrono>
#include <cmath>
#include <iomanip>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "hardware_interface/types/hardware_interface_type_values.hpp"
#include "rclcpp/rclcpp.hpp"

namespace ros2_control_demo_example_1
{

// =============================================================================
// 【生命周期回调函数1】on_init - 初始化
// =============================================================================
//
// 【执行流程图】
//
//   开始
//    │
//    ▼
//   调用父类 on_init() ──→ 失败? ──→ 返回 ERROR
//    │                      │
//    │成功                  │
//    ▼                      │
//   读取硬件参数 ◄──────────┘
//    │
//    ▼
//   遍历每个关节
//    │
//    ├─ 检查命令接口数量 ──→ 不等于1? ──→ 记录错误，返回 ERROR
//    │
//    ├─ 检查命令接口类型 ──→ 不是POSITION? ──→ 记录错误，返回 ERROR
//    │
//    ├─ 检查状态接口数量 ──→ 不等于1? ──→ 记录错误，返回 ERROR
//    │
//    └─ 检查状态接口类型 ──→ 不是POSITION? ──→ 记录错误，返回 ERROR
//    │
//    ▼
//   返回 SUCCESS
//
// =============================================================================

hardware_interface::CallbackReturn RRBotSystemPositionOnlyHardware::on_init(
  const hardware_interface::HardwareComponentInterfaceParams & params)
{
  // ===========================================================================
  // 【步骤1】调用父类的 on_init 进行基础初始化
  // ===========================================================================
  // 【为什么需要】父类 SystemInterface::on_init 会:
  //   1. 保存 params 到成员变量
  //   2. 解析 HardwareInfo 信息
  //   3. 初始化状态和命令接口映射
  //   4. 设置日志记录器
  //
  // 【注意】必须首先调用父类方法，否则后续操作会因缺少基础数据而失败
  // ===========================================================================
  if (
    hardware_interface::SystemInterface::on_init(params) !=
    hardware_interface::CallbackReturn::SUCCESS)
  {
    return hardware_interface::CallbackReturn::ERROR;
  }

  // ===========================================================================
  // 【步骤2】读取硬件参数（仅示例用途）
  // ===========================================================================
  // 【参数来源】这些参数从URDF的 <ros2_control> 标签中的 <param> 元素读取
  //
  // 【info_ 对象说明】
  //   info_ 是 HardwareInfo 类型的成员变量，从父类继承
  //   它包含了从URDF解析的所有硬件配置信息:
  //     - info_.name: 硬件名称
  //     - info_.type: 硬件类型 ("system", "sensor", "actuator")
  //     - info_.joints: 关节列表
  //     - info_.hardware_parameters: 参数字典 <string, string>
  //     - info_.rw_rate: 读写频率 (Hz)
  //
  // 【stod 函数】string to double，将字符串参数转换为 double 类型
  // ===========================================================================

  // BEGIN: This part here is for exemplary purposes - Please do not copy to your production code
  // 【翻译】以下部分仅用于示例目的 - 请不要复制到你的生产代码中

  // 读取启动延迟参数（模拟硬件启动时间）
  // 【URDF配置】<param name="example_param_hw_start_duration_sec">2.0</param>
  hw_start_sec_ = stod(info_.hardware_parameters["example_param_hw_start_duration_sec"]);

  // 读取停止延迟参数（模拟硬件停止时间）
  // 【URDF配置】<param name="example_param_hw_stop_duration_sec">2.0</param>
  hw_stop_sec_ = stod(info_.hardware_parameters["example_param_hw_stop_duration_sec"]);

  // 读取减速因子（控制模拟运动速度）
  // 【URDF配置】<param name="example_param_hw_slowdown">10.0</param>
  hw_slowdown_ = stod(info_.hardware_parameters["example_param_hw_slowdown"]);

  // 记录硬件更新频率
  // 【info_.rw_rate】从URDF的 <ros2_control> 标签的 update_rate 属性读取
  RCLCPP_INFO(get_logger(), "Robot hardware_component update_rate is %dHz", info_.rw_rate);

  // END: This part here is for exemplary purposes - Please do not copy to your production code

  // ===========================================================================
  // 【步骤3】验证关节配置
  // ===========================================================================
  // 【验证目的】确保URDF中定义的关节接口与代码实现兼容
  //
  // 【RRBotSystemPositionOnly 的设计约束】
  //   1. 每个关节必须有且只有1个命令接口
  //   2. 命令接口必须是位置控制 (HW_IF_POSITION)
  //   3. 每个关节必须有且只有1个状态接口
  //   4. 状态接口必须是位置反馈 (HW_IF_POSITION)
  //
  // 【info_.joints 结构】
  //   info_.joints 是 vector<ComponentInfo> 类型
  //   每个 ComponentInfo 包含:
  //     - name: 关节名称 (如 "joint1", "joint2")
  //     - command_interfaces: 命令接口列表
  //     - state_interfaces: 状态接口列表
  // ===========================================================================

  for (const hardware_interface::ComponentInfo & joint : info_.joints)
  {
    // -------------------------------------------------------------------------
    // 【验证1】检查命令接口数量
    // -------------------------------------------------------------------------
    // 【期望】每个关节有且只有1个命令接口
    // 【实际应用】如果是位置-速度-力矩全控制，这里应该是3
    // -------------------------------------------------------------------------
    if (joint.command_interfaces.size() != 1)
    {
      RCLCPP_FATAL(
        get_logger(), "Joint '%s' has %zu command interfaces found. 1 expected.",
        joint.name.c_str(), joint.command_interfaces.size());
      return hardware_interface::CallbackReturn::ERROR;
    }

    // -------------------------------------------------------------------------
    // 【验证2】检查命令接口类型
    // -------------------------------------------------------------------------
    // 【期望】命令接口必须是位置控制
    // 【hardware_interface::HW_IF_POSITION】常量字符串 "position"
    // -------------------------------------------------------------------------
    if (joint.command_interfaces[0].name != hardware_interface::HW_IF_POSITION)
    {
      RCLCPP_FATAL(
        get_logger(), "Joint '%s' have %s command interfaces found. '%s' expected.",
        joint.name.c_str(), joint.command_interfaces[0].name.c_str(),
        hardware_interface::HW_IF_POSITION);
      return hardware_interface::CallbackReturn::ERROR;
    }

    // -------------------------------------------------------------------------
    // 【验证3】检查状态接口数量
    // -------------------------------------------------------------------------
    // 【期望】每个关节有且只有1个状态接口
    // -------------------------------------------------------------------------
    if (joint.state_interfaces.size() != 1)
    {
      RCLCPP_FATAL(
        get_logger(), "Joint '%s' has %zu state interface. 1 expected.", joint.name.c_str(),
        joint.state_interfaces.size());
      return hardware_interface::CallbackReturn::ERROR;
    }

    // -------------------------------------------------------------------------
    // 【验证4】检查状态接口类型
    // -------------------------------------------------------------------------
    // 【期望】状态接口必须是位置反馈
    // -------------------------------------------------------------------------
    if (joint.state_interfaces[0].name != hardware_interface::HW_IF_POSITION)
    {
      RCLCPP_FATAL(
        get_logger(), "Joint '%s' have %s state interface. '%s' expected.", joint.name.c_str(),
        joint.state_interfaces[0].name.c_str(), hardware_interface::HW_IF_POSITION);
      return hardware_interface::CallbackReturn::ERROR;
    }
  }

  // 所有验证通过，返回成功
  return hardware_interface::CallbackReturn::SUCCESS;
}

// =============================================================================
// 【生命周期回调函数2】on_configure - 配置
// =============================================================================
//
// 【状态转换】Unconfigured → Inactive
//
// 【执行流程图】
//
//   开始 (Unconfigured状态)
//    │
//    ▼
//   记录日志 "Configuring ..."
//    │
//    ▼
//   模拟启动延迟 (hw_start_sec_ 秒)
//    │
//    ▼
//   重置所有状态接口值为0.0
//    │
//    ▼
//   重置所有命令接口值为0.0
//    │
//    ▼
//   记录日志 "Successfully configured!"
//    │
//    ▼
//   返回 SUCCESS → 进入 Inactive 状态
//
// 【实际应用中的典型操作】
//   1. 建立与硬件的通信连接（打开串口、Socket连接等）
//   2. 发送初始化命令到硬件
//   3. 读取硬件固件版本进行验证
//   4. 配置硬件参数（如PID增益、限位等）
// =============================================================================

hardware_interface::CallbackReturn RRBotSystemPositionOnlyHardware::on_configure(
  const rclcpp_lifecycle::State & /*previous_state*/)
{
  // ===========================================================================
  // 【示例代码】模拟配置过程的延迟
  // ===========================================================================
  // 【说明】这部分仅用于演示，实际应用中应替换为真实的硬件初始化代码
  //
  // 【rclcpp::sleep_for】ROS2提供的跨平台睡眠函数
  // 【std::chrono::seconds(1)】表示1秒的时长
  // ===========================================================================

  // BEGIN: This part here is for exemplary purposes - Please do not copy to your production code
  RCLCPP_INFO(get_logger(), "Configuring ...please wait...");

  // 模拟硬件配置过程中的等待
  for (int i = 0; i < hw_start_sec_; i++)
  {
    rclcpp::sleep_for(std::chrono::seconds(1));
    RCLCPP_INFO(get_logger(), "%.1f seconds left...", hw_start_sec_ - i);
  }
  // END: This part here is for exemplary purposes - Please do not copy to your production code

  // ===========================================================================
  // 【标准操作】重置所有接口值
  // ===========================================================================
  // 【为什么需要】配置时将所有值重置为安全状态（通常是0）
  //
  // 【joint_state_interfaces_ 说明】
  //   从父类 SystemInterface 继承的 unordered_map
  //   键: 接口名称（如 "joint1/position", "joint2/position"）
  //   值: StateInterface 对象
  //
  // 【结构化绑定 (C++17)】
  //   const auto & [name, descr] : joint_state_interfaces_
  //   等价于:
  //     for (const auto & pair : joint_state_interfaces_) {
  //       const auto & name = pair.first;
  //       const auto & descr = pair.second;
  //     }
  //
  // 【set_state(name, 0.0)】
  //   父类提供的辅助函数，设置指定状态接口的值
  // ===========================================================================

  // 重置所有状态接口值为0.0
  for (const auto & [name, descr] : joint_state_interfaces_)
  {
    set_state(name, 0.0);
  }

  // 重置所有命令接口值为0.0
  for (const auto & [name, descr] : joint_command_interfaces_)
  {
    set_command(name, 0.0);
  }

  RCLCPP_INFO(get_logger(), "Successfully configured!");

  return hardware_interface::CallbackReturn::SUCCESS;
}

// =============================================================================
// 【生命周期回调函数3】on_activate - 激活
// =============================================================================
//
// 【状态转换】Inactive → Active
//
// 【执行流程图】
//
//   开始 (Inactive状态)
//    │
//    ▼
//   记录日志 "Activating ..."
//    │
//    ▼
//   模拟激活延迟 (hw_start_sec_ 秒)
//    │
//    ▼
//   同步命令值与状态值
//    │   （避免激活时的位置突变）
//    ▼
//   记录日志 "Successfully activated!"
//    │
//    ▼
//   返回 SUCCESS → 进入 Active 状态
//    │
//    ▼
//   开始周期性调用 read() / write()
//
// 【实际应用中的典型操作】
//   1. 使能电机驱动器（servo on）
//   2. 清除错误状态
//   3. 将当前位置设为命令位置（避免突变）
//   4. 启动控制循环定时器
// =============================================================================

hardware_interface::CallbackReturn RRBotSystemPositionOnlyHardware::on_activate(
  const rclcpp_lifecycle::State & /*previous_state*/)
{
  // BEGIN: This part here is for exemplary purposes - Please do not copy to your production code
  RCLCPP_INFO(get_logger(), "Activating ...please wait...");

  // 模拟硬件激活过程中的等待
  for (int i = 0; i < hw_start_sec_; i++)
  {
    rclcpp::sleep_for(std::chrono::seconds(1));
    RCLCPP_INFO(get_logger(), "%.1f seconds left...", hw_start_sec_ - i);
  }
  // END: This part here is for exemplary purposes - Please do not copy to your production code

  // ===========================================================================
  // 【关键操作】命令与状态同步
  // ===========================================================================
  // 【为什么重要】
  //   激活时，命令值可能来自之前的操作或默认值，
  //   而状态值是硬件当前实际位置。
  //   如果两者不一致，激活瞬间会产生突变（jerk），可能损坏机械结构。
  //
  // 【操作】将命令值设置为当前状态值
  //   这样控制器开始运行时，命令=状态，不会产生突变
  //
  // 【get_state(name)】
  //   父类提供的辅助函数，获取指定状态接口的当前值
  //
  // 【set_command(name, value)】
  //   父类提供的辅助函数，设置指定命令接口的值
  // ===========================================================================

  for (const auto & [name, descr] : joint_state_interfaces_)
  {
    set_command(name, get_state(name));
  }

  RCLCPP_INFO(get_logger(), "Successfully activated!");

  return hardware_interface::CallbackReturn::SUCCESS;
}

// =============================================================================
// 【生命周期回调函数4】on_deactivate - 停用
// =============================================================================
//
// 【状态转换】Active → Inactive
//
// 【执行流程图】
//
//   开始 (Active状态)
//    │
//    ▼
//   停止 read() / write() 调用
//    │
//    ▼
//   记录日志 "Deactivating ..."
//    │
//    ▼
//   模拟停用延迟 (hw_stop_sec_ 秒)
//    │
//    ▼
//   记录日志 "Successfully deactivated!"
//    │
//    ▼
//   返回 SUCCESS → 进入 Inactive 状态
//
// 【实际应用中的典型操作】
//   1. 禁用电机驱动器（servo off）
//   2. 停止发送PWM/电流命令
//   3. 保持当前位置（如果支持）或进入自由状态
//   4. 停止控制循环定时器
// =============================================================================

hardware_interface::CallbackReturn RRBotSystemPositionOnlyHardware::on_deactivate(
  const rclcpp_lifecycle::State & /*previous_state*/)
{
  // BEGIN: This part here is for exemplary purposes - Please do not copy to your production code
  RCLCPP_INFO(get_logger(), "Deactivating ...please wait...");

  // 模拟硬件停用过程中的等待
  for (int i = 0; i < hw_stop_sec_; i++)
  {
    rclcpp::sleep_for(std::chrono::seconds(1));
    RCLCPP_INFO(get_logger(), "%.1f seconds left...", hw_stop_sec_ - i);
  }

  RCLCPP_INFO(get_logger(), "Successfully deactivated!");
  // END: This part here is for exemplary purposes - Please do not copy to your production code

  return hardware_interface::CallbackReturn::SUCCESS;
}

// =============================================================================
// 【控制循环函数1】read - 从硬件读取状态
// =============================================================================
//
// 【调用条件】仅在 Active 状态下被周期性调用
// 【调用频率】由 Controller Manager 控制（通常在配置文件中设置，如100Hz）
//
// 【执行流程图】
//
//   开始
//    │
//    ▼
//   遍历每个状态接口
//    │
//    ├─ 从硬件读取实际状态（实际应用）
//    │   或
//    └─ 模拟运动计算（本示例）
//    │
//    ▼
//   更新状态接口值
//    │
//    ▼
//   记录日志（调试用）
//    │
//    ▼
//   返回 OK
//
// 【实际应用中的典型操作】
//   1. 通过通信协议读取编码器值（如EtherCAT、CAN、Modbus等）
//   2. 将原始值转换为工程单位（如tick → 弧度）
//   3. 应用滤波（如低通滤波去除噪声）
//   4. 更新状态接口值
// =============================================================================

hardware_interface::return_type RRBotSystemPositionOnlyHardware::read(
  const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
  // BEGIN: This part here is for exemplary purposes - Please do not copy to your production code

  // 创建字符串流用于格式化输出
  std::stringstream ss;
  ss << "Reading states:";

  // 遍历所有状态接口
  for (const auto & [name, descr] : joint_state_interfaces_)
  {
    // =========================================================================
    // 【RRBot运动模拟算法】
    // =========================================================================
    // 【物理意义】模拟一个简单的位置跟踪系统
    //
    // 【公式】
    //   new_position = current_position + (target_position - current_position) / slowdown
    //
    // 【参数说明】
    //   - get_state(name): 获取当前位置（状态接口值）
    //   - get_command(name): 获取目标位置（命令接口值）
    //   - hw_slowdown_: 减速因子，值越大运动越慢
    //
    // 【示例】
    //   当前位置 = 0.0，目标位置 = 1.0，减速因子 = 10
    //   新位置 = 0.0 + (1.0 - 0.0) / 10 = 0.1
    //   下一周期: 新位置 = 0.1 + (1.0 - 0.1) / 10 = 0.19
    //   逐渐逼近目标位置...
    //
    // 【实际应用】这里应该替换为从真实硬件读取编码器值
    // =========================================================================

    auto new_value = get_state(name) + (get_command(name) - get_state(name)) / hw_slowdown_;
    set_state(name, new_value);

    // 格式化输出: 保留2位小数
    ss << std::fixed << std::setprecision(2) << std::endl
       << "\t" << get_state(name) << " for joint '" << name << "'";
  }

  // 以500ms的间隔记录日志（避免日志过多）
  // RCLCPP_INFO_THROTTLE(日志器, 时钟, 周期_ms, 格式, 参数...)
  RCLCPP_INFO_THROTTLE(get_logger(), *get_clock(), 500, "%s", ss.str().c_str());

  // END: This part here is for exemplary purposes - Please do not copy to your production code

  return hardware_interface::return_type::OK;
}

// =============================================================================
// 【控制循环函数2】write - 向硬件写入命令
// =============================================================================
//
// 【调用条件】仅在 Active 状态下被周期性调用，在 read() 之后执行
// 【调用频率】与 read() 相同
//
// 【执行流程图】
//
//   开始
//    │
//    ▼
//   遍历每个命令接口
//    │
//    ├─ 获取控制器计算的命令值
//    │
//    ├─ 应用限制（位置/速度/力矩限幅）
//    │
//    └─ 发送到硬件（实际应用）
//    │   或
//    └─ 仅记录（本示例）
//    │
//    ▼
//   记录日志（调试用）
//    │
//    ▼
//   返回 OK
//
// 【实际应用中的典型操作】
//   1. 获取控制器计算的命令值
//   2. 应用安全限制（位置限位、速度限制、力矩限制）
//   3. 转换为硬件原始单位（如弧度 → tick）
//   4. 通过通信协议发送到驱动器（如EtherCAT PDO、CAN帧等）
// =============================================================================

hardware_interface::return_type RRBotSystemPositionOnlyHardware::write(
  const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
  // BEGIN: This part here is for exemplary purposes - Please do not copy to your production code

  // 创建字符串流用于格式化输出
  std::stringstream ss;
  ss << "Writing commands:";

  // 遍历所有命令接口
  for (const auto & [name, descr] : joint_command_interfaces_)
  {
    // =========================================================================
    // 【模拟发送命令到硬件】
    // =========================================================================
    // 【本示例】仅记录命令值，不执行实际硬件操作
    // 【实际应用】这里应该替换为向真实硬件发送命令的代码
    //
    // 【示例代码】
    //   // 1. 获取命令值
    //   double position_cmd = get_command(name);
    //
    //   // 2. 应用位置限制
    //   position_cmd = clamp(position_cmd, min_limit, max_limit);
    //
    //   // 3. 转换为硬件单位
    //   int32_t position_ticks = position_cmd * TICKS_PER_RADIAN;
    //
    //   // 4. 通过EtherCAT发送
    //   ecrt_slave_config_sdo8(slave_config, 0x6064, 0x00, position_ticks);
    //
    // 【get_command(name)】
    //   父类提供的辅助函数，获取指定命令接口的当前值
    //   这个值由控制器（如JointTrajectoryController）计算并设置
    // =========================================================================

    ss << std::fixed << std::setprecision(2) << std::endl
       << "\t" << get_command(name) << " for joint '" << name << "'";
  }

  // 以500ms的间隔记录日志
  RCLCPP_INFO_THROTTLE(get_logger(), *get_clock(), 500, "%s", ss.str().c_str());

  // END: This part here is for exemplary purposes - Please do not copy to your production code

  return hardware_interface::return_type::OK;
}

}  // namespace ros2_control_demo_example_1

// =============================================================================
// 【插件导出宏】
// =============================================================================
//
// 【pluginlib/class_list_macros.hpp】
//   ROS2的插件库，用于动态加载类
//
// 【PLUGINLIB_EXPORT_CLASS(类名, 基类名)】
//   宏展开后注册该类为可加载插件
//   这使得 Controller Manager 可以通过插件名称动态创建此类实例
//
// 【配置要求】
//   需要在XML配置文件中声明此插件，例如：
//
//   <library path="librrbot_hardware_interface">
//     <class name="ros2_control_demo_example_1/RRBotSystemPositionOnlyHardware"
//            type="ros2_control_demo_example_1::RRBotSystemPositionOnlyHardware"
//            base_class_type="hardware_interface::SystemInterface">
//       <description>
//         RRBot hardware interface plugin.
//       </description>
//     </class>
//   </library>
//
// 【加载过程】
//   1. Controller Manager 解析URDF中的 <ros2_control> 标签
//   2. 根据 type 属性查找对应的插件
//   3. 使用 pluginlib 动态加载并创建实例
//   4. 调用 on_init() 进行初始化
// =============================================================================

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(
  ros2_control_demo_example_1::RRBotSystemPositionOnlyHardware, hardware_interface::SystemInterface)
