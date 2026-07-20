#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "anti_drone/srv/detect_target.hpp"
#include "cv_bridge/cv_bridge.hpp"
#include "opencv2/opencv.hpp"

#include "aim_tracker.h"

using DetectTarget = anti_drone::srv::DetectTarget;

class VisionServer : public rclcpp::Node
{
public:
    VisionServer() : Node("vision_server")
    {
        service_ = create_service<DetectTarget>("detect_target", std::bind(&VisionServer::callback, this, std::placeholders::_1, std::placeholders::_2));
    }

private:

    void callback(
        const std::shared_ptr<DetectTarget::Request> request,
        std::shared_ptr<DetectTarget::Response> response)
    {
        try
        {
            cv::Mat img = cv_bridge::toCvCopy(request->image, "bgr8")->image;
            bool isDetected = AIM_TRACKER_H::run(img, true);

            if(isDetected)
            {
                cv::Point2d point = AIM_TRACKER_H::getPoint();
                // RCLCPP_INFO(this->get_logger(),"(%f,%f)",point.x, point.y);


                std::pair<float, float> result = get_Prospective(img, point);
                float x = result.first;
                float y = result.second;

                response->target.x = x;
                response->target.y = y;
                response->target.z = 0.0;
                // publisher_->publish(point_prospective);
                
                // RCLCPP_INFO(this->get_logger(), "(%f,%f)", x,y);
                RCLCPP_INFO(get_logger(),"Target: %.1f %.1f", response->target.x, response->target.y);
            }
        }
        catch(cv_bridge::Exception &e)
        {
            RCLCPP_ERROR(this->get_logger(), "Error: %s", e.what());
        }

    }

    rclcpp::Service<DetectTarget>::SharedPtr service_;
};

int main(int argc,char **argv)
{
    rclcpp::init(argc,argv);
    rclcpp::spin(std::make_shared<VisionServer>());
    rclcpp::shutdown();
}