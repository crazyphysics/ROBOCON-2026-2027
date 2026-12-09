#include "br_brain/adapters/output_adapters/chassis_output.h"




void ChassisOutputAdapter::Init(rclcpp::Node* node)
{

    this->cmd_vel_pub = node->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

}



void ChassisOutputAdapter::Publish(const WorldModel& world_model)
{

    geometry_msgs::msg::Twist cmd;
    cmd.linear.x  = world_model.cmd_v;
    cmd.angular.z = world_model.cmd_w;


    this->cmd_vel_pub->publish(cmd);


}