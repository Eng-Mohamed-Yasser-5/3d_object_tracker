#include <memory>

#include "rclcpp/rclcpp.hpp"

#include "geometry_msgs/msg/point.hpp"



class CameraNode : public rclcpp::Node
{
public:

    CameraNode()
    : Node("camera_node")
    {
        // publisher_ = this->create_publisher<geometry_msgs::msg::Point>("/target_prospective", 10);
        subscription_ = this->create_subscription<geometry_msgs::msg::Point>("/target_prospective", 10, std::bind( &CameraNode::imageCallback, this, std::placeholders::_1));
        RCLCPP_INFO(this->get_logger(), "Node main_brain run.");
    }

private:

    void imageCallback(const geometry_msgs::msg::Point msg)
    {
       
        double error_x = msg.x;
        double error_y = msg.y;
        RCLCPP_INFO(this->get_logger(), "error_x : %f , error_y : %f", error_x, error_y);
            
    
    }

    rclcpp::Subscription<geometry_msgs::msg::Point>::SharedPtr subscription_;
    // rclcpp::Publisher<geometry_msgs::msg::Point>::SharedPtr publisher_;
};

int main(int argc,char **argv)
{
    rclcpp::init(argc,argv);

    auto node = std::make_shared<CameraNode>();

    rclcpp::spin(node);

    rclcpp::shutdown();

    return 0;
}