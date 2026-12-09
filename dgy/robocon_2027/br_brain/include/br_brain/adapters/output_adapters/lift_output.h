#pragma once



/*

Lift动作


*/




#include "br_brain/world_model.h"


#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"



//电控的消息
#include "leg_msgs/action/lift.hpp"




using Lift = leg_msgs::action::Lift;
using GoalHandleLift = rclcpp_action::Client<Lift>::GoalHandle;




class LiftActionAdapter
{
public:
    void Init(rclcpp::Node* node, WorldModel* world_model);
    void Sync();                // 消费 need_send / need_cancel

private:
    void SendGoal(const ROS2ActionInfo::LIFT_CMD_INFO& cmd);

    WorldModel* world_model = nullptr;
    rclcpp_action::Client<Lift>::SharedPtr client;
    GoalHandleLift::SharedPtr goal_handle;
    
};
