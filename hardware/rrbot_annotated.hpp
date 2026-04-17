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

#ifndef ROS2_CONTROL_DEMO_EXAMPLE_1__RRBOT_HPP_
#define ROS2_CONTROL_DEMO_EXAMPLE_1__RRBOT_HPP_

#include <memory>
#include <string>
#include <vector>

// =============================================================================
// 【核心头文件说明】
// =============================================================================

// hardware_interface/handle.hpp
// 【作用】提供对硬件接口（状态/命令）的访问句柄
// 【关键类】StateInterface, CommandInterface
#include "hardware_interface/handle.hpp"

// hardware_interface/hardware_info.hpp
// 【作用】存储从URDF解析的硬件配置信息
// 【关键类】HardwareInfo, ComponentInfo
#include "hardware_interface/hardware_info.hpp"

// hardware_interface/system_interface.hpp
// 【作用】系统接口基类，所有硬件接口必须继承此类
// 【关键类】SystemInterface
#include "hardware_interface/system_interface.hpp"

// hardware_interface/types/hardware_interface_return_values.hpp
// 【作用】定义回调函数的返回值类型
// 【关键枚举】CallbackReturn { SUCCESS, ERROR, FAILURE }
#include "hardware_interface/types/hardware_interface_return_values.hpp"

// rclcpp/macros.hpp
// 【作用】ROS2常用的宏定义
// 【关键宏】RCLCPP_SHARED_PTR_DEFINITIONS - 定义智能指针类型别名
#include "rclcpp/macros.hpp"

// rclcpp_lifecycle 头文件
// 【作用】提供生命周期节点接口，硬件接口使用与ROS2节点相同的生命周期管理
// 【关键概念】生命周期状态机：Unconfigured → Inactive → Active → Finalized
#include "rclcpp_lifecycle/node_interfaces/lifecycle_node_interface.hpp"
#include "rclcpp_lifecycle/state.hpp"

namespace ros2_control_demo_example_1
{

// =============================================================================
// 【类设计说明】
// =============================================================================
//
// 类名: RRBotSystemPositionOnlyHardware
// 含义: RRBot系统硬件接口 - 仅位置控制模式
//
// 继承关系:
//   SystemInterface (基类)
//        ↑
//   RRBotSystemPositionOnlyHardware (本类)
//
// 【SystemInterface 简介】
// SystemInterface 是 ros2_control 中用于管理完整机器人系统的接口类。
// 它负责:
//   1. 管理多个关节的命令接口和状态接口
//   2. 实现生命周期状态转换
//   3. 提供 read() / write() 方法与实际硬件通信
//
// 【与硬件的关系】
// 本类是一个"模拟"硬件接口，通过软件模拟RRBot的运动行为。
// 在实际应用中，write() 会将命令发送到真实硬件（如通过EtherCAT、CAN等），
// read() 会从真实硬件读取状态。

class RRBotSystemPositionOnlyHardware : public hardware_interface::SystemInterface
{
public:
  // ===========================================================================
  // 【宏定义说明】
  // ===========================================================================
  // RCLCPP_SHARED_PTR_DEFINITIONS 宏展开后定义了以下类型别名:
  //   - SharedPtr  = std::shared_ptr<RRBotSystemPositionOnlyHardware>
  //   - ConstSharedPtr = std::shared_ptr<const RRBotSystemPositionOnlyHardware>
  //   - WeakPtr    = std::weak_ptr<RRBotSystemPositionOnlyHardware>
  //   - ConstWeakPtr   = std::weak_ptr<const RRBotSystemPositionOnlyHardware>
  //   - UniquePtr  = std::unique_ptr<RRBotSystemPositionOnlyHardware>
  //
  // 【为什么需要】ROS2组件系统要求使用智能指针管理对象生命周期
  // ===========================================================================
  RCLCPP_SHARED_PTR_DEFINITIONS(RRBotSystemPositionOnlyHardware)

  // ===========================================================================
  // 【生命周期回调函数 - 核心方法】
  // ===========================================================================
  //
  // ros2_control 硬件接口使用与 ROS2 Lifecycle Node 相同的状态机模型。
  //
  // 【生命周期状态图】
  //
  //    ┌─────────────┐
  //    │  Unconfigured │ ← 初始状态（构造函数后）
  //    └──────┬──────┘
  //           │ on_init()
  //           ▼
  //    ┌─────────────┐
  //    │  Unconfigured │ ← 初始化完成，等待配置
  //    └──────┬──────┘
  //           │ on_configure()
  //           ▼
  //    ┌─────────────┐
  //    │   Inactive    │ ← 已配置，可以读取状态但不能执行命令
  //    └──────┬──────┘
  //           │ on_activate()
  //           ▼
  //    ┌─────────────┐
  //    │    Active     │ ← 激活状态，可以读写（正常控制循环）
  //    └──────┬──────┘
  //           │ on_deactivate()
  //           ▼
  //    ┌─────────────┐
  //    │   Inactive    │ ← 回到非活动状态
  //    └──────┬──────┘
  //           │ on_cleanup() / on_shutdown()
  //           ▼
  //    ┌─────────────┐
  //    │   Finalized   │ ← 最终状态（析构前）
  //    └─────────────┘
  //
  // 【CallbackReturn 返回值说明】
  //   - SUCCESS: 状态转换成功，进入目标状态
  //   - ERROR:   发生错误，保持在当前状态
  //   - FAILURE: 严重失败，可能进入Finalized状态

  // ---------------------------------------------------------------------------
  // 【回调函数1】on_init - 初始化阶段
  // ---------------------------------------------------------------------------
  // 【调用时机】构造函数之后，第一个被调用的生命周期方法
  // 【主要任务】
  //   1. 调用父类的 on_init 进行基础初始化
  //   2. 从参数中读取硬件配置（如hw_start_sec_, hw_stop_sec_等）
  //   3. 验证关节配置（检查命令/状态接口数量和类型）
  //   4. 分配资源（如创建与硬件通信的连接）
  //
  // 【参数说明】
  //   params: HardwareComponentInterfaceParams 结构体，包含:
  //     - hardware_info: 从URDF解析的硬件信息
  //     - node: 父节点指针（用于日志等）
  //
  // 【返回值】CallbackReturn::SUCCESS 或 CallbackReturn::ERROR
  //
  // 【注意】此时还不能与硬件通信，只是进行配置验证
  // ---------------------------------------------------------------------------
  hardware_interface::CallbackReturn on_init(
    const hardware_interface::HardwareComponentInterfaceParams & params) override;

  // ---------------------------------------------------------------------------
  // 【回调函数2】on_configure - 配置阶段
  // ---------------------------------------------------------------------------
  // 【调用时机】从 Unconfigured → Inactive 状态转换时
  // 【主要任务】
  //   1. 建立与硬件的通信连接（如打开串口、网络连接等）
  //   2. 初始化硬件到安全状态
  //   3. 重置关节状态值
  //   4. 执行启动前的准备工作
  //
  // 【参数说明】
  //   previous_state: rclcpp_lifecycle::State 对象，表示之前的状态
  //     - 可以通过 previous_state.id() 获取状态ID
  //     - 可以通过 previous_state.label() 获取状态名称
  //
  // 【返回值】CallbackReturn::SUCCESS 进入 Inactive 状态
  //
  // 【注意】此时硬件已连接，但控制循环尚未开始
  // ---------------------------------------------------------------------------
  hardware_interface::CallbackReturn on_configure(
    const rclcpp_lifecycle::State & previous_state) override;

  // ---------------------------------------------------------------------------
  // 【回调函数3】on_activate - 激活阶段
  // ---------------------------------------------------------------------------
  // 【调用时机】从 Inactive → Active 状态转换时
  // 【主要任务】
  //   1. 启动控制循环
  //   2. 将命令值与当前状态同步（避免突变）
  //   3. 启用硬件的伺服/使能
  //   4. 开始执行 read() / write() 循环
  //
  // 【参数说明】
  //   previous_state: 之前的状态（通常是 Inactive）
  //
  // 【返回值】CallbackReturn::SUCCESS 进入 Active 状态
  //
  // 【注意】此时开始周期性调用 read() 和 write()
  // ---------------------------------------------------------------------------
  hardware_interface::CallbackReturn on_activate(
    const rclcpp_lifecycle::State & previous_state) override;

  // ---------------------------------------------------------------------------
  // 【回调函数4】on_deactivate - 停用阶段
  // ---------------------------------------------------------------------------
  // 【调用时机】从 Active → Inactive 状态转换时
  // 【主要任务】
  //   1. 停止控制循环
  //   2. 将硬件切换到安全状态（如停止电机、保持位置）
  //   3. 禁用硬件的伺服/使能
  //   4. 停止 read() / write() 调用
  //
  // 【参数说明】
  //   previous_state: 之前的状态（Active）
  //
  // 【返回值】CallbackReturn::SUCCESS 进入 Inactive 状态
  //
  // 【注意】此时硬件仍连接，但不再执行控制
  // ---------------------------------------------------------------------------
  hardware_interface::CallbackReturn on_deactivate(
    const rclcpp_lifecycle::State & previous_state) override;

  // ===========================================================================
  // 【控制循环函数 - 核心方法】
  // ===========================================================================
  //
  // 【调用频率】由 Controller Manager 控制，通常在配置文件中设置（如100Hz）
  // 【调用条件】仅在 Active 状态下被调用

  // ---------------------------------------------------------------------------
  // 【函数】read - 从硬件读取状态
  // ---------------------------------------------------------------------------
  // 【调用时机】每个控制周期开始时
  // 【主要任务】
  //   1. 从实际硬件读取关节状态（位置、速度、力矩等）
  //   2. 更新内部状态变量
  //   3. 将状态发布到 ROS2 话题（通过 JointStateBroadcaster）
  //
  // 【参数说明】
  //   time:   rclcpp::Time，当前ROS时间戳
  //   period: rclcpp::Duration，自上次调用以来的时间间隔
  //
  // 【返回值】hardware_interface::return_type::OK 或 ::ERROR
  //
  // 【注意】在本模拟实现中，read() 通过数学公式模拟运动
  // ---------------------------------------------------------------------------
  hardware_interface::return_type read(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

  // ---------------------------------------------------------------------------
  // 【函数】write - 向硬件写入命令
  // ---------------------------------------------------------------------------
  // 【调用时机】每个控制周期结束时（read之后）
  // 【主要任务】
  //   1. 从控制器获取命令值
  //   2. 将命令发送到实际硬件（如电机驱动器）
  //   3. 处理命令限制和安全检查
  //
  // 【参数说明】
  //   time:   rclcpp::Time，当前ROS时间戳
  //   period: rclcpp::Duration，自上次调用以来的时间间隔
  //
  // 【返回值】hardware_interface::return_type::OK 或 ::ERROR
  //
  // 【注意】在本模拟实现中，write() 仅记录命令值用于显示
  // ---------------------------------------------------------------------------
  hardware_interface::return_type write(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

private:
  // ===========================================================================
  // 【成员变量】RRBot模拟参数
  // ===========================================================================
  //
  // 【说明】这些参数从URDF的 <ros2_control> 标签中的 <param> 元素读取
  //
  // 示例URDF配置:
  //   <ros2_control name="RRBot" type="system">
  //     <param name="example_param_hw_start_duration_sec">2.0</param>
  //     <param name="example_param_hw_stop_duration_sec">2.0</param>
  //     <param name="example_param_hw_slowdown">10.0</param>
  //     ...
  //   </ros2_control>

  // 硬件启动时的模拟延迟（秒）
  // 【作用】模拟真实硬件启动所需的时间
  double hw_start_sec_;

  // 硬件停止时的模拟延迟（秒）
  // 【作用】模拟真实硬件安全关闭所需的时间
  double hw_stop_sec_;

  // 运动减速因子
  // 【作用】控制模拟运动的速度，值越大运动越慢
  // 【公式】new_position = current_position + (command - current) / slowdown
  double hw_slowdown_;

  // ===========================================================================
  // 【继承的状态和命令接口】
  // ===========================================================================
  // 以下成员从 SystemInterface 继承，无需在此声明:
  //
  // std::unordered_map<std::string, StateInterface> joint_state_interfaces_;
  //   - 存储所有关节的状态接口（位置、速度、力矩等）
  //   - 通过 get_state(name) / set_state(name, value) 访问
  //
  // std::unordered_map<std::string, CommandInterface> joint_command_interfaces_;
  //   - 存储所有关节的命令接口
  //   - 通过 get_command(name) / set_command(name, value) 访问
  //
  // HardwareInfo info_;
  //   - 存储从URDF解析的硬件配置信息
  //   - 包含关节列表、接口定义、参数等
};

}  // namespace ros2_control_demo_example_1

#endif  // ROS2_CONTROL_DEMO_EXAMPLE_1__RRBOT_HPP_
