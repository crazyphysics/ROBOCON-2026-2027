#pragma once

/*

底盘信息写入ROS2

初始化时不需要worldmodel指针
仅在发送时指定worldmodel


*/



#include "br_brain/world_model.h"


#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"






class ChassisOutputAdapter
{
public:
    void Init(rclcpp::Node* node);
    void Publish(const WorldModel& world_model);

private:
    WorldModel* world_model = nullptr;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_vel_pub;
};
