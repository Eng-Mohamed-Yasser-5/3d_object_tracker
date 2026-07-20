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



class CameraNode : public rclcpp::Node
{
public:

    CameraNode()
    : Node("camera_node")
    {
        publisher_ = this->create_publisher<geometry_msgs::msg::Point>("/target_prospective", 10);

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

            RCLCPP_INFO(this->get_logger(), "Camera 1: x=%f, y=%f", result1.first, result1.second);
            RCLCPP_INFO(this->get_logger(), "Camera 2: x=%f, y=%f", result2.first, result2.second);

            geometry_msgs::msg::Point msg;

            // هنا ضع معادلة الدمج التي تريدها
            msg.x = (result1.first + result2.first)/2.0;

            msg.y = (result1.second + result2.second)/2.0;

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