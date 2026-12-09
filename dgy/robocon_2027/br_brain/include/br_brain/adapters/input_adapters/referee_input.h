#pragma once


#include <deque>


#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"


#include "br_brain/world_model.h"




class RefereeInputAdapter
{
public:
    void Init(rclcpp::Node* node, WorldModel* world_model);
    Event TakeEvent();          // 取走并清空
    void OnEvent(const std_msgs::msg::String::SharedPtr msg);
    void OnDebug(const std_msgs::msg::String::SharedPtr msg);

private:
    WorldModel* world_model = nullptr;
    std::deque<Event> events;   //使用双端队列 不会两事件之间被覆盖
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr event_sub;
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr debug_sub;
};