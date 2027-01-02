cmake_minimum_required(VERSION 3.8)
project(panda_plan)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(moveit_ros_planning_interface REQUIRED)

add_executable(plan_once src/plan_once.cpp)
target_compile_features(plan_once PRIVATE cxx_std_17)
ament_target_dependencies(plan_once rclcpp moveit_ros_planning_interface)
install(TARGETS plan_once DESTINATION lib/${PROJECT_NAME})
ament_package()
