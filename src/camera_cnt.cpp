#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "anti_drone/srv/detect_target.hpp"

using DetectTarget = anti_drone::srv::DetectTarget;

class VisionClient : public rclcpp::Node
{
public:

    VisionClient() : Node("vision_client")
    {
        client_ = create_client<DetectTarget>("detect_target");

        image_sub_ = create_subscription<sensor_msgs::msg::Image>("/camera_1/image_raw", 10, std::bind(&VisionClient::imageCallback, this, std::placeholders::_1));
    }

private:

    void imageCallback(const sensor_msgs::msg::Image::SharedPtr msg)
    {
        if (!client_->wait_for_service(std::chrono::milliseconds(100)))
            return;

        auto request = std::make_shared<DetectTarget::Request>();

        request->image = *msg;

        auto future = client_->async_send_request(request, std::bind(&VisionClient::responseCallback, this, std::placeholders::_1));
    }

    void responseCallback(rclcpp::Client<DetectTarget>::SharedFuture future)
    {
        auto response = future.get();

        RCLCPP_INFO(get_logger(), "Point = %.1f %.1f", response->target.x, response->target.y);
    }

    rclcpp::Client<DetectTarget>::SharedPtr client_;

    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;
};

int main(int argc,char **argv)
{
    rclcpp::init(argc,argv);
    rclcpp::spin(std::make_shared<VisionClient>());
    rclcpp::shutdown();
}