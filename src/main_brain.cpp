#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64_multi_array.hpp"
#include "geometry_msgs/msg/point.hpp"

double current_x = 0.0;
double current_y = 0.0;

class CameraNode : public rclcpp::Node
{
public:

    CameraNode()
    : Node("main_brain_node")
    {
        publisher_ = this->create_publisher<std_msgs::msg::Float64MultiArray>("/joint_position_controller/commands", 10);
        subscription_ = this->create_subscription<geometry_msgs::msg::Point>("/target_prospective", 10, std::bind( &CameraNode::imageCallback, this, std::placeholders::_1));
        RCLCPP_INFO(this->get_logger(), "Node main_brain run.");

        std_msgs::msg::Float64MultiArray start_command;
        start_command.data = {current_x , current_y};
        publisher_->publish(start_command);
    }

private:

    void imageCallback(const geometry_msgs::msg::Point msg)
    {
       
        double error_x = msg.x;
        double error_y = -msg.y;
        // RCLCPP_INFO(this->get_logger(), "error_x : %f , error_y : %f", error_x, error_y);

        double kp = 0.05;

        current_x += kp * error_x;
        current_y += kp * error_y;



        std_msgs::msg::Float64MultiArray command;
        command.data = {current_x, current_y};

        publisher_->publish(command);




            
    
    }

    rclcpp::Subscription<geometry_msgs::msg::Point>::SharedPtr subscription_;
    rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr publisher_;
};

int main(int argc,char **argv)
{
    rclcpp::init(argc,argv);

    auto node = std::make_shared<CameraNode>();

    rclcpp::spin(node);

    rclcpp::shutdown();

    return 0;
}