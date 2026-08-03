#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "cv_bridge/cv_bridge.hpp"
#include "opencv2/opencv.hpp"
#include "message_filters/subscriber.hpp"
#include "message_filters/synchronizer.hpp"
#include "message_filters/sync_policies/approximate_time.hpp"
#include "geometry_msgs/msg/point.hpp"
#include "aim_tracker.h"

#include <cmath>

geometry_msgs::msg::Point get_degree(double x, double y)
{
    double h_degree = 80;
    double v_degree = 64.3664;

    // get degrees
    double dx = x * (h_degree/2);
    double dy = y * (v_degree/2);

    geometry_msgs::msg::Point point;
    point.x = dx;
    point.y = dy;

    return point;
}


void get_3d_point(geometry_msgs::msg::Point cam_1_degree, geometry_msgs::msg::Point cam_2_degree, geometry_msgs::msg::Point& msg, double space_between_cam1_cam3)
{
    // double space_between_cam1_cam3 = 0.6; // in meters - please change it to your real distance between the two cameras - 600 mm is the real num
    constexpr double DEG2RAD = M_PI / 180.0;

    //               target     d
    //          |      /\c     |
    //          |     /03\     |
    //          |    /    \    |
    //          |dx2/      \dx1|
    //          |  /        \  |
    //          | /02      01\ |
    //      b cam2------------cam1 a
    //                cam0

    double theta_x_1 = 90 + cam_1_degree.x;
    double theta_x_2 = 90 - cam_2_degree.x;
    double theta_target =  180 - (theta_x_1 + theta_x_2);
    theta_x_1 *= DEG2RAD;
    theta_x_2 *= DEG2RAD;
    theta_target *= DEG2RAD;

    double distance_to_target_ac = (space_between_cam1_cam3 * sin(theta_x_2))/(sin(theta_target));

    double ad = distance_to_target_ac * sin(theta_x_1);
    double cd = - distance_to_target_ac * cos(theta_x_1);
    double y = cd + space_between_cam1_cam3 / 2; // Y

    double x = ad; // X

    double dz = ad * sin(cam_1_degree.y * DEG2RAD) / sin(180 - (90 + cam_1_degree.y) * DEG2RAD);
    double z = dz; // Z

    // set msg value 3d point
    msg.x = x;
    msg.y = y;
    msg.z = z;
}


class CameraNode : public rclcpp::Node
{
public:

    CameraNode()
    : Node("camera_node")
    {
        this->declare_parameter("space_between_cams",0.6);
        publisher_ = this->create_publisher<geometry_msgs::msg::Point>("/target_posetion", 10);

        cam1_sub_.subscribe(this, "/camera_1/image_raw");
        cam2_sub_.subscribe(this, "/camera_3/image_raw");

        sync_ = std::make_shared<message_filters::Synchronizer<SyncPolicy>>(SyncPolicy(10), cam1_sub_, cam2_sub_);
        sync_->registerCallback(std::bind(&CameraNode::imageCallback, this, std::placeholders::_1, std::placeholders::_2));

        RCLCPP_INFO(this->get_logger(), "Node camera run.");
    }

private:

    void imageCallback(const sensor_msgs::msg::Image::ConstSharedPtr cam1,const sensor_msgs::msg::Image::ConstSharedPtr cam2)
    {
        cv::Mat img1 = cv_bridge::toCvCopy(cam1,"bgr8")->image;

        cv::Mat img2 = cv_bridge::toCvCopy(cam2,"bgr8")->image;

        //---------------------------------
        // Camera 1
        //---------------------------------

        bool found1 = AIM_TRACKER_H::run(img1, false);

        cv::Point2d p1;

        if(found1)
            p1 = AIM_TRACKER_H::getPoint();

        //---------------------------------
        // Camera 2
        //---------------------------------

        bool found2 = AIM_TRACKER_H::run(img2, false);

        cv::Point2d p2;

        if(found2)
            p2 = AIM_TRACKER_H::getPoint();

        //---------------------------------
        // إذا الكاميرتان وجدتا الهدف
        //---------------------------------

        if(found1 && found2)
        {
            auto result1 = get_Prospective(img1,p1);
            auto result2 = get_Prospective(img2,p2);
            // RCLCPP_INFO(this->get_logger(), "Camera 1: x=%f, y=%f", result1.first, result1.second);
            // RCLCPP_INFO(this->get_logger(), "Camera 2: x=%f, y=%f", result2.first, result2.second);

            geometry_msgs::msg::Point msg;
            geometry_msgs::msg::Point cam_1_degree;
            cam_1_degree = get_degree(result1.first, result1.second);
            geometry_msgs::msg::Point cam_2_degree;
            cam_2_degree = get_degree(result2.first, result2.second);
            // RCLCPP_INFO(this->get_logger(), "X: %f , Y: %f", cam_1_degree.x, cam_1_degree.y);
            // RCLCPP_INFO(this->get_logger(), "X: %f , Y: %f", cam_2_degree.x, cam_2_degree.y);
            get_3d_point(cam_1_degree, cam_2_degree, msg, this->get_parameter("space_between_cams").as_double());

            publisher_->publish(msg);
        }
    }
    message_filters::Subscriber<sensor_msgs::msg::Image> cam1_sub_;
    message_filters::Subscriber<sensor_msgs::msg::Image> cam2_sub_;

    using SyncPolicy =
    message_filters::sync_policies::ApproximateTime<
    sensor_msgs::msg::Image,
    sensor_msgs::msg::Image>;

    std::shared_ptr<
    message_filters::Synchronizer<SyncPolicy>> sync_;
    rclcpp::Publisher<geometry_msgs::msg::Point>::SharedPtr publisher_;
};

int main(int argc,char **argv)
{
    rclcpp::init(argc,argv);

    auto node = std::make_shared<CameraNode>();

    rclcpp::spin(node);

    rclcpp::shutdown();

    return 0;
}