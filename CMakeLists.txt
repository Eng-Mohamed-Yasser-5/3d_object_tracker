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

find_package(rosidl_default_generators REQUIRED)
find_package(message_filters REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "srv/DetectTarget.srv"
  DEPENDENCIES
    sensor_msgs
    geometry_msgs
)

ament_export_dependencies(rosidl_default_runtime)



add_executable(camera_srv src/camera_srv.cpp src/aim_tracker.cpp)
ament_target_dependencies(camera_srv
    rclcpp
    sensor_msgs
    geometry_msgs
    cv_bridge
    OpenCV)

target_link_libraries(camera_srv)

add_executable(camera_cnt src/camera_cnt.cpp)
ament_target_dependencies(camera_cnt
    rclcpp
    sensor_msgs
    geometry_msgs)

target_link_libraries(camera_cnt)

rosidl_get_typesupport_target(cpp_typesupport_target
  ${PROJECT_NAME}
  "rosidl_typesupport_cpp"
)

target_link_libraries(camera_srv "${cpp_typesupport_target}")
target_link_libraries(camera_cnt "${cpp_typesupport_target}")


# src/aim_tracker.cpp
add_executable(camera src/camera.cpp src/aim_tracker.cpp)
ament_target_dependencies(camera cv_bridge rclcpp std_msgs sensor_msgs image_transport OpenCV geometry_msgs)

add_executable(main_brain src/main_brain.cpp)
ament_target_dependencies(main_brain rclcpp std_msgs geometry_msgs)

# add_executable(controller src/control.cpp)
# ament_target_dependencies(controller rclcpp std_msgs geometry_msgs)

add_executable(2_cameras_detector src/2_cameras_detector.cpp src/aim_tracker.cpp)
ament_target_dependencies(2_cameras_detector
    rclcpp
    sensor_msgs
    geometry_msgs
    cv_bridge
    image_transport
    OpenCV
    message_filters
)

install(TARGETS
  camera
  main_brain
  camera_srv
  camera_cnt
  2_cameras_detector
  DESTINATION lib/${PROJECT_NAME})

ament_package()
