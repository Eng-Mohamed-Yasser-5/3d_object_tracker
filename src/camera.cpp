#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "cv_bridge/cv_bridge.hpp"
#include "opencv2/opencv.hpp"

#include "geometry_msgs/msg/point.hpp"
#include "aim_tracker.h"
// #include "test.h"


// Minimal openCV ros2 node

// To use external camera uncomment these two lines.  -- use droidcam to use your phone camera as a usb/wifi camere
// cv::Mat frame;
// cv::VideoCapture cam(0);

void test_openCV(const sensor_msgs::msg::Image::SharedPtr msg)
{
    // get image from msg from "/camera/image_raw"
    cv::Mat frame = cv_bridge::toCvCopy(msg, "bgr8")->image;

    // To use external camera uncomment this line
    // cam.read(frame);


    // draw a circle
    int center_x = frame.cols/2;
    int center_y = frame.rows/2;
    cv::circle(frame, cv::Point(center_x,center_y), 20, cv::Scalar(0,255,0), 3);

    // show the frames after proccesing
    cv::imshow("camera", frame);

    cv::waitKey(1);

};

class CameraNode : public rclcpp::Node
{
public:

    CameraNode()
    : Node("camera_node")
    {
        publisher_ = this->create_publisher<geometry_msgs::msg::Point>("/target_prospective", 10);
        subscription_ = this->create_subscription<sensor_msgs::msg::Image>("/camera_2/image_raw", 10, std::bind( &CameraNode::imageCallback, this, std::placeholders::_1));
        RCLCPP_INFO(this->get_logger(), "Node camera run.");
    }

private:

    void imageCallback(const sensor_msgs::msg::Image::SharedPtr msg)
    {
        try
        {
            // RCLCPP_INFO(this->get_logger(), "Node camera callback run.");

            // test_openCV(msg);
            // RCLCPP_INFO(this->get_logger(), std::to_string(TEST_H::test(15)).c_str());
            cv::Mat img = cv_bridge::toCvCopy(msg, "bgr8")->image;
            bool isDetected = AIM_TRACKER_H::run(img, true);

            if(isDetected)
            {
                cv::Point2d point = AIM_TRACKER_H::getPoint();
                // RCLCPP_INFO(this->get_logger(),"(%f,%f)",point.x, point.y);


                std::pair<float, float> result = get_Prospective(img, point);
                float x = result.first;
                float y = result.second;
                geometry_msgs::msg::Point point_prospective;
                point_prospective.x = x;
                point_prospective.y = y;
                publisher_->publish(point_prospective);
                
                RCLCPP_INFO(this->get_logger(), "(%f,%f)", x,y);
            }
        }
        catch(cv_bridge::Exception &e)
        {
            RCLCPP_ERROR(this->get_logger(), "Error: %s", e.what());
        }
    }

    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr subscription_;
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