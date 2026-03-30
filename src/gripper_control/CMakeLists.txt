cmake_minimum_required(VERSION 3.8)
project(gripper_control)

# 强制使用 C++17 标准 (解决底层模板编译报错的核心)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

# 单节点综合控制
add_executable(all_in_one_gripper src/all_in_one_node.cpp)
ament_target_dependencies(all_in_one_gripper rclcpp)
target_link_libraries(all_in_one_gripper serial pthread)

# 夹爪底层驱动
add_executable(hiwonder_gripper_driver src/gripper_node.cpp)
ament_target_dependencies(hiwonder_gripper_driver rclcpp std_msgs)
target_link_libraries(hiwonder_gripper_driver serial)

# 键盘控制端
add_executable(gripper_keyboard_ctrl src/keyboard_node.cpp)
ament_target_dependencies(gripper_keyboard_ctrl rclcpp std_msgs)

install(TARGETS
  all_in_one_gripper
  hiwonder_gripper_driver
  gripper_keyboard_ctrl
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()