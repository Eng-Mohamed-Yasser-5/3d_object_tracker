cmake_minimum_required(VERSION 3.8)
project(anti_drone)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)

install(
  DIRECTORY launch rviz src urdf meshes config worlds
  DESTINATION share/${PROJECT_NAME}/
)


# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)

#cv_bridge image_transport OpenCV
find_package(cv_bridge REQUIRED)
find_package(image_transport REQUIRED)
find_package(OpenCV REQUIRED)


find_package(geometry_msgs REQUIRED)


# src/aim_tracker.cpp
add_executable(camera src/camera.cpp src/aim_tracker.cpp)
ament_target_dependencies(camera cv_bridge rclcpp std_msgs sensor_msgs image_transport OpenCV geometry_msgs)

add_executable(main_brain src/main_brain.cpp)
ament_target_dependencies(main_brain rclcpp std_msgs geometry_msgs)

# add_executable(controller src/control.cpp)
# ament_target_dependencies(controller rclcpp std_msgs geometry_msgs)


install(TARGETS
  camera
  main_brain
  DESTINATION lib/${PROJECT_NAME})

ament_package()
