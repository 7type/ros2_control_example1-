:github_url: https://github.com/ros-controls/ros2_control_demos/blob/{REPOS_FILE_BRANCH}/example_1/doc/userdoc.rst

.. _ros2_control_demos_example_1_userdoc_cn:

示例 1：RRBot
=====================

【项目简介】

*RRBot*，或称"双旋转关节机械臂机器人"（Revolute-Revolute Manipulator Robot），
是一个简单的3连杆、2关节机械臂，用于演示ros2_control的各种功能。

它本质上是一个双倒立摆结构，在仿真器中展示了一些有趣的控制概念，
最初是为Gazebo教程引入的。

对于 *example_1*，硬件接口插件只实现了一个接口：

* 通信方式：使用专有API与机器人控制箱通信
* 数据交换：所有关节的数据一次性交换
* 实际例子：KUKA RSI（工业机器人通信接口）

*RRBot* 的URDF文件可以在 ``description/urdf`` 文件夹中找到。

.. include:: ../../doc/run_from_docker.rst

教程步骤
--------------------------

【整体流程概览】

步骤1 → 步骤2 → 步骤3 → 步骤4 → 步骤5 → 步骤6 → 步骤7
(查看模型) (启动系统) (检查硬件) (检查控制器) (手动控制) (轨迹控制) (GUI控制)

1. （可选）验证RRBot描述文件是否正常工作

   【目的】仅可视化机器人模型，不启动控制器
   【说明】用于验证URDF模型是否正确加载

   .. tabs::

      .. group-tab:: 本地运行

         .. code-block:: shell

           ros2 launch ros2_control_demo_example_1 view_robot.launch.py

      .. group-tab:: Docker运行

        通过运行以下命令启动docker容器：

        .. code-block:: shell

          docker run -it --rm --name ros2_control_demos --net host ros2_control_demos ros2 launch ros2_control_demo_example_1 view_robot.launch.py gui:=false

        现在，需要在单独的终端中启动 ``joint_state_publisher_gui`` 和 ``rviz2`` 来查看机器人，
        每个终端都需要先source ROS 2环境：

        .. code-block:: shell

          source /opt/ros/${ROS_DISTRO}/setup.bash
          ros2 run joint_state_publisher_gui joint_state_publisher_gui

        *RViz* 设置可以通过以下步骤重新创建：

        * 使用 ``RobotModel`` 显示插件，订阅 ``/robot_description`` 话题
        * 或者手动打开 ``ros2_control_demo_description/rrbot/rviz`` 文件夹中的配置文件，
          也可以直接在另一个终端执行：

        .. code-block:: shell

          source /opt/ros/${ROS_DISTRO}/setup.bash
          rviz2 -d src/ros2_control_demos/ros2_control_demo_description/rrbot/rviz/rrbot.rviz

   .. note::

     【正常现象】如果在终端中看到以下警告是正常的：
     ``Warning: Invalid frame ID "odom" passed to canTransform argument target_frame - frame does not exist``
     
     【原因】这是因为 ``joint_state_publisher_gui`` 节点需要一些时间来启动。
     在节点完全启动前，odom（里程计）坐标系暂时找不到。

   ``joint_state_publisher_gui`` 提供了一个GUI界面来更改RRBot的配置，
   更改会立即显示在 *RViz* 中。

   .. image:: rrbot.png
    :width: 400
    :alt: 双旋转关节机械臂机器人

   正常工作后，可以使用CTRL+C停止rviz，因为下一个启动文件会启动RViz。

2. 启动RRBot示例

   【操作】打开终端，source ROS2工作空间，执行启动文件：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 launch ros2_control_demo_example_1 rrbot.launch.py

        【作用】启动文件会加载并启动机器人硬件、控制器，并打开 *RViz*。

      .. group-tab:: Docker运行

        .. code-block:: shell

          docker run -it --rm --name ros2_control_demos --net host ros2_control_demos ros2 launch ros2_control_demo_example_1 rrbot.launch.py gui:=false

        【作用】启动文件会加载并启动机器人硬件和控制器。
        按照上述方法在新的终端中打开 *RViz*。

   【观察】在启动终端中，你会看到来自硬件实现的大量输出，显示其内部状态。
   这只是示例用途，在实际的硬件接口实现中应尽量避免。

   【验证】如果在 *RViz* 中能看到两个橙色和一个黄色矩形，说明一切正常启动。
   为确保无误，在移动RRBot之前，让我们先检查控制系统。

3. 检查硬件接口是否正确加载

   【命令】在另一个终端执行：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control list_hardware_interfaces

      .. group-tab:: Docker运行

        通过以下命令进入正在运行的docker容器：

        .. code-block:: shell

          docker exec -it ros2_control_demos ./entrypoint.sh bash

        然后运行命令：

        .. code-block:: shell

          ros2 control list_hardware_interfaces

   【预期输出】如果一切正常启动，你应该看到：

   .. code-block:: shell

    command interfaces
          joint1/position [available] [claimed]
          joint2/position [available] [claimed]
    state interfaces
          joint1/position
          joint2/position

   【标记说明】
   - ``[available]``: 接口可用
   - ``[claimed]``: 控制器已占用该接口
   
   命令接口上的 ``[claimed]`` 标记表示控制器有权命令RRBot。

4. 检查控制器是否正在运行

   【命令】

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control list_controllers

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 control list_controllers

   【预期输出】你会看到两个控制器处于active状态：

   .. code-block:: shell

    joint_state_broadcaster[joint_state_broadcaster/JointStateBroadcaster] active
    forward_position_controller[forward_command_controller/ForwardCommandController] active

   【控制器说明】
   - ``joint_state_broadcaster``: 关节状态广播器，发布/joint_states话题
   - ``forward_position_controller``: 前向位置控制器，直接接收位置指令
   - ``active``: 控制器处于活动状态

5. 如果上面的输出正常，你可以向前向命令控制器发送指令

   【方法A】使用ROS 2命令行手动发送指令：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 topic pub /forward_position_controller/commands std_msgs/msg/Float64MultiArray "data:
          - 0.5
          - 0.5"

      .. group-tab:: Docker运行

        在上面的docker终端中，运行命令：

        .. code-block:: shell

          ros2 topic pub /forward_position_controller/commands std_msgs/msg/Float64MultiArray "data:
          - 0.5
          - 0.5"

   【命令说明】
   - 话题名：/forward_position_controller/commands
   - 消息类型：std_msgs/msg/Float64MultiArray（浮点数数组）
   - 数据：两个关节的目标位置（0.5 弧度）

   【方法B】启动演示节点，每5秒循环发送两个目标位置：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 launch ros2_control_demo_example_1 test_forward_position_controller.launch.py

      .. group-tab:: Docker运行

        在上面的docker终端中，运行命令：

        .. code-block:: shell

          ros2 launch ros2_control_demo_example_1 test_forward_position_controller.launch.py

   【观察】现在你应该能看到 *RViz* 中的橙色和黄色方块在移动。
   同时，在启动文件的终端中，你会看到变化的状态，例如：

   .. code-block:: shell

    [ros2_control_node-1] [INFO] [1721763082.437870177] [controller_manager.resource_manager.hardware_component.system.RRBot]: Writing commands:
    [ros2_control_node-1]   0.50 for joint 'joint2/position'
    [ros2_control_node-1]   0.50 for joint 'joint1/position'

   【验证】如果echo ``/joint_states`` 或 ``/dynamic_joint_states`` 话题，
   你应该能得到类似的值，即机器人的模拟状态：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 topic echo /joint_states
          ros2 topic echo /dynamic_joint_states

      .. group-tab:: Docker运行

        在上面的docker终端中，运行命令：

        .. code-block:: shell

          ros2 topic echo /joint_states
          ros2 topic echo /dynamic_joint_states

6. 切换到关节轨迹控制器 (Joint Trajectory Controller)

   【步骤1】手动加载控制器：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control load_controller joint_trajectory_position_controller $(ros2 pkg prefix ros2_control_demo_example_1 --share)/config/rrbot_jtc.yaml

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 control load_controller joint_trajectory_position_controller $(ros2 pkg prefix ros2_control_demo_example_1 --share)/config/rrbot_jtc.yaml

   【预期结果】应该返回 ``Successfully loaded controller joint_trajectory_position_controller``

   【步骤2】检查状态：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control list_controllers

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 control list_controllers

   【预期输出】显示控制器已加载但未配置：

   .. code-block:: shell

    joint_state_broadcaster[joint_state_broadcaster/JointStateBroadcaster] active
    forward_position_controller[forward_command_controller/ForwardCommandController] active
    joint_trajectory_position_controller[joint_trajectory_controller/JointTrajectoryController] unconfigured

   【步骤3】将控制器配置为inactive状态：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control set_controller_state joint_trajectory_position_controller inactive

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 control set_controller_state joint_trajectory_position_controller inactive

   【预期结果】应该显示 ``Successfully configured joint_trajectory_position_controller``

   【替代方法】加载控制器时直接设置为inactive状态：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control load_controller --set-state inactive joint_trajectory_position_controller $(ros2 pkg prefix ros2_control_demo_example_1 --share)/config/rrbot_jtc.yaml

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 control load_controller --set-state inactive joint_trajectory_position_controller $(ros2 pkg prefix ros2_control_demo_example_1 --share)/config/rrbot_jtc.yaml

   【预期结果】应该显示 ``Successfully loaded controller joint_trajectory_position_controller into state inactive``

   【步骤4】验证加载状态：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control list_controllers

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 control list_controllers

   【预期输出】现在应该返回：

   .. code-block:: shell

    joint_state_broadcaster[joint_state_broadcaster/JointStateBroadcaster] active
    forward_position_controller[forward_command_controller/ForwardCommandController] active
    joint_trajectory_position_controller[joint_trajectory_controller/JointTrajectoryController] inactive

   【注意】控制器已加载但仍为 ``inactive``（非活动）状态。

   【步骤5】切换控制器：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control set_controller_state forward_position_controller inactive
          ros2 control set_controller_state joint_trajectory_position_controller active

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 control set_controller_state forward_position_controller inactive
          ros2 control set_controller_state joint_trajectory_position_controller active

   【简化命令】或者使用单行命令：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control switch_controllers --activate joint_trajectory_position_controller --deactivate forward_position_controller

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 control switch_controllers --activate joint_trajectory_position_controller --deactivate forward_position_controller

   【说明】``ros2 control switch_controllers`` 是原子性操作，同时激活新控制器并停用旧控制器。
   同一时间只能有一个命令控制器处于active状态。

   【步骤6】再次检查状态：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control list_controllers

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 control list_controllers

   【预期输出】现在应该返回：

   .. code-block:: shell

    joint_state_broadcaster[joint_state_broadcaster/JointStateBroadcaster] active
    forward_position_controller[forward_command_controller/ForwardCommandController] inactive
    joint_trajectory_position_controller[joint_trajectory_controller/JointTrajectoryController] active

   【步骤7】使用演示节点发送命令，每6秒循环发送4个目标：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 launch ros2_control_demo_example_1 test_joint_trajectory_controller.launch.py

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 launch ros2_control_demo_example_1 test_joint_trajectory_controller.launch.py

   【配置】可以在 `rrbot_joint_trajectory_publisher` 中调整目标点。

7. 使用RQT图形界面控制机器人

   【步骤1】使用单个命令加载并切换到关节轨迹控制器：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 control load_controller joint_trajectory_position_controller $(ros2 pkg prefix ros2_control_demo_example_1 --share)/config/rrbot_jtc.yaml --set-state inactive && ros2 control switch_controllers --activate joint_trajectory_position_controller --deactivate forward_position_controller

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 control load_controller joint_trajectory_position_controller --set-state inactive && ros2 control switch_controllers --activate joint_trajectory_position_controller --deactivate forward_position_controller

   【步骤2】启动rqt_joint_trajectory_controller GUI：

   .. tabs::

      .. group-tab:: 本地运行

        .. code-block:: shell

          ros2 run rqt_joint_trajectory_controller rqt_joint_trajectory_controller

      .. group-tab:: Docker运行

        （从docker终端，见上文）

        .. code-block:: shell

          ros2 run rqt_joint_trajectory_controller rqt_joint_trajectory_controller

   【GUI功能】这将打开一个图形界面，允许你：

   - 从下拉菜单中选择控制器
   - 使用滑块设置每个关节的目标位置
   - 控制轨迹的执行时间
   - 发送轨迹命令到机器人

   【优点】rqt_joint_trajectory_controller 提供了一种直观的方式来测试不同的关节位置，
   无需手动构造轨迹消息。

本演示使用的文件
-------------------------

【文件清单】

* 启动文件：`rrbot.launch.py <https://github.com/ros-controls/ros2_control_demos/tree/{REPOS_FILE_BRANCH}/example_1/bringup/launch/rrbot.launch.py>`__
  【作用】主启动文件，加载硬件、控制器和RViz

* 控制器配置文件：

  * `rrbot_controllers.yaml <https://github.com/ros-controls/ros2_control_demos/tree/{REPOS_FILE_BRANCH}/example_1/bringup/config/rrbot_controllers.yaml>`__
    【作用】控制器参数配置（如PID增益、更新频率等）
  
  * `rrbot_jtc.yaml <https://github.com/ros-controls/ros2_control_demos/tree/{REPOS_FILE_BRANCH}/example_1/bringup/config/rrbot_jtc.yaml>`__
    【作用】关节轨迹控制器专用配置

* URDF文件：`rrbot.urdf.xacro <https://github.com/ros-controls/ros2_control_demos/tree/{REPOS_FILE_BRANCH}/example_1/description/urdf/rrbot.urdf.xacro>`__
  【说明】Xacro是URDF的宏扩展格式，支持参数化和复用

  * 描述文件：`rrbot_description.urdf.xacro <https://github.com/ros-controls/ros2_control_demos/tree/{REPOS_FILE_BRANCH}/ros2_control_demo_description/rrbot/urdf/rrbot_description.urdf.xacro>`__
    【作用】定义机器人连杆、关节、质量、惯性等物理属性
  
  * ``ros2_control`` 标签：`rrbot.ros2_control.xacro <https://github.com/ros-controls/ros2_control_demos/tree/{REPOS_FILE_BRANCH}/example_1/description/ros2_control/rrbot.ros2_control.xacro>`__
    【作用】定义硬件接口配置（命令接口、状态接口等）

* RViz配置：`rrbot.rviz <https://github.com/ros-controls/ros2_control_demos/tree/{REPOS_FILE_BRANCH}/ros2_control_demo_description/rrbot/rviz/rrbot.rviz>`__
  【作用】可视化界面布局配置

* 测试节点目标配置：

  + `rrbot_forward_position_publisher <https://github.com/ros-controls/ros2_control_demos/tree/{REPOS_FILE_BRANCH}/example_1/bringup/config/rrbot_forward_position_publisher.yaml>`__
    【作用】前向位置控制器测试配置
  
  + `rrbot_joint_trajectory_publisher <https://github.com/ros-controls/ros2_control_demos/tree/{REPOS_FILE_BRANCH}/example_1/bringup/config/rrbot_joint_trajectory_publisher.yaml>`__
    【作用】关节轨迹控制器测试配置

* 硬件接口插件：`rrbot.cpp <https://github.com/ros-controls/ros2_control_demos/tree/{REPOS_FILE_BRANCH}/example_1/hardware/rrbot.cpp>`__
  【作用】硬件接口的实际C++实现代码

本演示使用的控制器
--------------------------

【控制器类型说明】

  * ``Joint State Broadcaster`` (`ros2_controllers仓库 <https://github.com/ros-controls/ros2_controllers/tree/{REPOS_FILE_BRANCH}/joint_state_broadcaster>`__): :ref:`文档 <joint_state_broadcaster_userdoc>`
    【类型】广播器 (Broadcaster)
    【作用】读取硬件状态并发布到/joint_states话题，供RViz等工具使用
    【特点】只发布状态，不发送控制命令

  * ``Forward Command Controller`` (`ros2_controllers仓库 <https://github.com/ros-controls/ros2_controllers/tree/{REPOS_FILE_BRANCH}/forward_command_controller>`__): :ref:`文档 <forward_command_controller_userdoc>`
    【类型】命令控制器 (Command Controller)
    【作用】直接将接收到的命令转发给硬件接口
    【特点】无内部处理，简单直接，适合测试

  * ``Joint Trajectory Controller`` (`ros2_controllers仓库 <https://github.com/ros-controls/ros2_controllers/tree/{REPOS_FILE_BRANCH}/joint_trajectory_controller>`__): :ref:`文档 <joint_trajectory_controller_userdoc>`
    【类型】轨迹控制器 (Trajectory Controller)
    【作用】接收轨迹点，进行插值计算，生成平滑的运动轨迹
    【特点】支持速度、加速度限制，适合实际机器人控制

================================================================================
                              文档框架总结
================================================================================

【整体结构图】

┌─────────────────────────────────────────────────────────────────────────────┐
│                        Example 1: RRBot 中文文档                              │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  1. 项目简介 (Overview)                                                      │
│     ├─ RRBot机器人介绍（双旋转关节机械臂）                                    │
│     ├─ 硬件接口特点（专有API、批量数据交换）                                  │
│     └─ 相关文件位置说明                                                      │
│                                                                             │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  2. Docker运行说明（可选）                                                   │
│     └─ 包含在 ../../doc/run_from_docker.rst 中                               │
│                                                                             │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  3. 教程步骤 (Tutorial Steps) - 核心内容                                     │
│     │                                                                        │
│     ├─ 步骤1: 验证机器人描述文件                                              │
│     │   └─ 命令: view_robot.launch.py                                        │
│     │   └─ 目的: 纯可视化，验证URDF正确性                                     │
│     │                                                                        │
│     ├─ 步骤2: 启动RRBot示例                                                   │
│     │   └─ 命令: rrbot.launch.py                                             │
│     │   └─ 目的: 加载硬件、启动控制器、打开RViz                                │
│     │                                                                        │
│     ├─ 步骤3: 检查硬件接口状态                                                │
│     │   └─ 命令: ros2 control list_hardware_interfaces                       │
│     │   └─ 目的: 验证命令接口和状态接口可用                                   │
│     │                                                                        │
│     ├─ 步骤4: 检查控制器运行状态                                              │
│     │   └─ 命令: ros2 control list_controllers                               │
│     │   └─ 目的: 确认控制器处于active状态                                    │
│     │                                                                        │
│     ├─ 步骤5: 发送指令控制机器人                                              │
│     │   ├─ 方法A: ROS2 CLI手动发送 (ros2 topic pub)                          │
│     │   └─ 方法B: 启动测试节点 (test_forward_position_controller.launch.py)   │
│     │                                                                        │
│     ├─ 步骤6: 切换到关节轨迹控制器 (JTC)                                      │
│     │   ├─ 加载控制器 (load_controller)                                      │
│     │   ├─ 配置状态 (set_controller_state inactive)                          │
│     │   ├─ 切换控制器 (switch_controllers)                                   │
│     │   └─ 发送轨迹命令 (test_joint_trajectory_controller.launch.py)         │
│     │                                                                        │
│     └─ 步骤7: 使用RQT图形界面控制                                             │
│         └─ 命令: rqt_joint_trajectory_controller                             │
│         └─ 功能: 滑块控制、可视化操作                                         │
│                                                                             │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  4. 演示所用文件列表 (Files used for this demo)                              │
│     ├─ 启动文件 (*.launch.py)                                                │
│     ├─ 控制器配置 (*.yaml)                                                   │
│     ├─ URDF/Xacro文件 (*.urdf.xacro)                                         │
│     ├─ RViz配置 (*.rviz)                                                     │
│     └─ 硬件接口源码 (*.cpp)                                                  │
│                                                                             │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  5. 控制器说明 (Controllers from this demo)                                  │
│     ├─ Joint State Broadcaster (广播器)                                      │
│     ├─ Forward Command Controller (前向命令控制器)                           │
│     └─ Joint Trajectory Controller (关节轨迹控制器)                          │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘

【关键概念速查】

┌────────────────────────┬──────────────────────────────────────────────────────┐
│ 概念                   │ 说明                                                 │
├────────────────────────┼──────────────────────────────────────────────────────┤
│ RRBot                  │ 双旋转关节机械臂，3连杆2关节，双倒立摆结构            │
│ URDF                   │ Unified Robot Description Format，机器人描述格式      │
│ Xacro                  │ XML Macros，URDF的宏扩展，支持参数化和复用            │
│ Hardware Interface     │ 硬件接口，连接ros2_control与实际硬件                  │
│ Command Interface      │ 命令接口，用于向硬件发送控制命令                      │
│ State Interface        │ 状态接口，用于从硬件读取状态                          │
│ Controller             │ 控制器，实现具体控制算法                              │
│ Controller Lifecycle   │ unconfigured → inactive → active                     │
│ Broadcaster            │ 广播器，只发布状态不控制                              │
│ Joint State            │ 关节状态（位置、速度、加速度）                        │
└────────────────────────┴──────────────────────────────────────────────────────┘

【常用命令速查表】

┌──────────────────────────────────────────────────────────────────────────────┐
│ 查看机器人模型                                                               │
│   ros2 launch ros2_control_demo_example_1 view_robot.launch.py               │
├──────────────────────────────────────────────────────────────────────────────┤
│ 启动完整系统                                                                 │
│   ros2 launch ros2_control_demo_example_1 rrbot.launch.py                    │
├──────────────────────────────────────────────────────────────────────────────┤
│ 查看硬件接口                                                                 │
│   ros2 control list_hardware_interfaces                                      │
├──────────────────────────────────────────────────────────────────────────────┤
│ 查看控制器                                                                   │
│   ros2 control list_controllers                                              │
├──────────────────────────────────────────────────────────────────────────────┤
│ 发送位置指令                                                                 │
│   ros2 topic pub /forward_position_controller/commands                       │
│     std_msgs/msg/Float64MultiArray "data: [0.5, 0.5]"                        │
├──────────────────────────────────────────────────────────────────────────────┤
│ 加载控制器                                                                   │
│   ros2 control load_controller <name> <config.yaml> [--set-state inactive]   │
├──────────────────────────────────────────────────────────────────────────────┤
│ 设置控制器状态                                                               │
│   ros2 control set_controller_state <name> <inactive|active>                 │
├──────────────────────────────────────────────────────────────────────────────┤
│ 切换控制器                                                                   │
│   ros2 control switch_controllers --activate <new> --deactivate <old>        │
├──────────────────────────────────────────────────────────────────────────────┤
│ 启动RQT控制界面                                                              │
│   ros2 run rqt_joint_trajectory_controller rqt_joint_trajectory_controller   │
└──────────────────────────────────────────────────────────────────────────────┘

================================================================================
