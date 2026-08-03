# 3D Object Tracker (`anti_drone`)

A ROS 2 turret-style robot that uses **three cameras** to detect and localize a moving target in 3D space:

- **1 center camera** — locks onto the target and drives a 2-DOF pan/tilt joint (PID position control) to keep it centered, like a targeting turret.
- **2 side cameras** — see the same target from two known, fixed offsets and use triangulation to estimate its **3D position** (x, y, z) relative to the robot.

Built and simulated in **Gazebo** with ROS 2, using `ros2_control` position controllers and OpenCV for vision.

![Robot URDF in RViz](media/photos/robot_urdf_rviz.png)

## What I learned building this

- Simulating and controlling robot **joints** in Gazebo via `ros2_control` (joint state broadcaster + position controller)
- Implementing a **PID controller** to convert a vision error signal into smooth joint commands
- Working with **sensors** (multiple camera feeds) and synchronizing them in ROS 2
- Integrating **computer vision (OpenCV)** with a robot's control loop — going from a pixel-space detection to real-world angles and 3D coordinates

## Demo

![Tracking demo](media/vedios/demo_tracking.gif)

## How it works

### 1. Target locking (center camera → PID → joints)

```
camera_2/image_raw → camera (aim_tracker, OpenCV) → /target_prospective (pixel offset)
                                                            │
                                                            ▼
                                          main_brain (PID controller)
                                                            │
                                                            ▼
                                /joint_position_controller/commands (pan/tilt joints)
```

`aim_tracker` detects the target by color in the center camera's image and returns its offset from the image center. `main_brain` runs this offset through a PID loop and continuously updates the pan/tilt joint positions to keep the target centered — the "lock-on" behavior.

### 2. 3D position estimation (side cameras → triangulation)

```
camera_1/image_raw ─┐
                     ├─► 2_cameras_detector (synchronized, aim_tracker) ─► /target_posetion (x, y, z)
camera_3/image_raw ─┘
```

`2_cameras_detector` subscribes to both side cameras using `message_filters` to synchronize frames, detects the target in each, converts each detection to an angle (using the camera's field of view), and applies triangulation (law of sines) using the known distance between the two cameras to compute the target's real-world **(x, y, z)** position.

![3D position tracking math](media/photos/3d_position_tracking.jpeg)

### 3. Vision as a service (alternative path)

`camera_srv` exposes a `detect_target` **service** that takes an image and returns the detected target's position — `camera_cnt` is a client node that calls it per-frame from `/camera_1/image_raw`. This is an alternate, request/response style of running detection instead of the free-running publisher/subscriber path above.

![Robot TF frames in RViz](media/photos/robot_urdf_rviz_tf.png)

## Nodes

| Node (executable) | Source | Role |
|---|---|---|
| `camera` | `src/camera.cpp` + `aim_tracker.cpp/.h` | Center camera: detects target, publishes pixel-space offset on `/target_prospective`. |
| `main_brain` | `src/main_brain.cpp` | PID controller: converts `/target_prospective` into pan/tilt joint commands on `/joint_position_controller/commands`. |
| `2_cameras_detector` | `src/2_cameras_detector.cpp` | Synchronizes the two side cameras and publishes the triangulated 3D target position on `/target_posetion`. |
| `camera_srv` | `src/camera_srv.cpp` | Vision service server — detects target in a supplied image (`detect_target` service). |
| `camera_cnt` | `src/camera_cnt.cpp` | Vision service client — sends frames from `/camera_1/image_raw` to `detect_target` and logs the result. |

## Topics & services

| Name | Type | Description |
|---|---|---|
| `/camera_1/image_raw`, `/camera_2/image_raw`, `/camera_3/image_raw` | `sensor_msgs/Image` | Raw feeds from the three simulated cameras (bridged from Gazebo). |
| `/target_prospective` | `geometry_msgs/Point` | Pixel-space target offset from the center camera. |
| `/target_posetion` | `geometry_msgs/Point` | Triangulated 3D target position from the two side cameras. |
| `/joint_position_controller/commands` | `std_msgs/Float64MultiArray` | Pan/tilt joint position commands. |
| `/detect_target` | `anti_drone/srv/DetectTarget` | Service: image in → target `geometry_msgs/Point` out. |

## Repository structure

```
3d_object_tracker/
├── urdf/            # Xacro robot description (base + 3 cameras)
├── meshes/          # STL meshes for the robot links
├── launch/          # display.launch.xml — spawns robot in Gazebo + RViz + controllers
├── config/          # controller_manager, joint names, Gazebo <-> ROS 2 topic bridge
├── worlds/          # blue_ball.sdf — simulation world with the tracked target
├── rviz/            # Saved RViz config
├── srv/             # DetectTarget.srv definition
├── src/             # All C++ nodes (see table above)
└── media/           # Photos and demo clip referenced in this README
    ├── photos/
    └── vedios/
```

## Prerequisites

- Ubuntu 24.04
- ROS 2 Jazzy
- Gazebo (`ros_gz_sim`, `ros_gz_bridge`)
- `ros2_control`, `controller_manager`
- OpenCV, `cv_bridge`, `image_transport`
- `message_filters`

## Build

```bash
cd ~/ros2_ws/src
git clone https://github.com/Eng-Mohamed-Yasser-5/3d_object_tracker.git

cd ~/ros2_ws
rosdep install --from-paths src --ignore-src -r -y
colcon build --symlink-install
source install/setup.bash
```

## Run

Launch the full simulation (robot in Gazebo, controllers, RViz):

```bash
ros2 launch anti_drone display.launch.xml
```

In separate terminals, run the vision/control nodes you want to test:

```bash
# Target locking loop (center camera -> PID -> joints)
ros2 run anti_drone camera
ros2 run anti_drone main_brain

# 3D position triangulation (side cameras)
ros2 run anti_drone 2_cameras_detector

# Vision-as-a-service path
ros2 run anti_drone camera_srv
ros2 run anti_drone camera_cnt
```

Manually test the joint controller:
```bash
ros2 topic pub --once /joint_position_controller/commands std_msgs/msg/Float64MultiArray "{data: [1.57, 0.0]}"
```

## Project status / roadmap

- [ ] Replace the simplified proportional term in `main_brain` with the full PID (integral/derivative terms are already stubbed in but not wired to parameters)
- [ ] Tune PID gains (`kp`, `ki`, `kd`) for smoother tracking
- [ ] Fuse the pan/tilt angles from the center camera with the triangulated 3D position for a more robust target estimate
- [ ] Clean up shared `aim_tracker` state between nodes (currently uses global variables)

## License

No license file is currently included — add one (e.g. MIT) if you intend for others to reuse this code.
