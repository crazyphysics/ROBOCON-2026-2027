#include "br_brain/adapters/output_adapters/lift_output.h"




void LiftActionAdapter::Init(rclcpp::Node* node, WorldModel* world_model)
{
    this->world_model = world_model;

    this->client = rclcpp_action::create_client<Lift>(node, "/leg/lift");


}



void LiftActionAdapter::Sync()
{
    ROS2ActionInfo::LIFT_CMD_INFO& c = world_model->lift_cmd_info;

    // 1. 取消优先
    if(c.need_cancel)
    {
        if(this->goal_handle) this->client->async_cancel_goal(this->goal_handle);
        c.need_cancel = false;
    }

    if(!c.need_send || c.is_sent) return;

    // 2. 不要每拍阻塞3秒；零超时探测或缓存可用状态
    if(!client->wait_for_action_server(std::chrono::nanoseconds(0)))
    {
        c.state = ROS2ActionInfo::ActionState::Failed;
        return;
    }


    this->SendGoal(c);

    
}








void LiftActionAdapter::SendGoal(const ROS2ActionInfo::LIFT_CMD_INFO& cmd)
{
    
    Lift::Goal goal;
    uint8_t status = cmd.status_goal;
    goal.status = status;
    goal.speed = 0.5;   //抬腿速度
    rclcpp_action::Client<Lift>::SendGoalOptions opt;
    this->world_model->lift_cmd_info.need_send = false;
    this->world_model->lift_cmd_info.is_sent = true;
    opt.goal_response_callback = [this](const GoalHandleLift::SharedPtr& gh)
    {
        if(!gh)
        { 
            std::cout<<"goal被拒绝\n";
            this->world_model->lift_cmd_info.need_send = false;
            this->world_model->lift_cmd_info.is_sent = false;
            return; 
        }
        this->goal_handle = gh;
        this->world_model->lift_cmd_info.state = ROS2ActionInfo::ActionState::Running;
        
        std::cout<<"goal被接受\n";;

    };


    opt.result_callback = [this, status](const GoalHandleLift::WrappedResult& r)
    {
        if(r.result)
        {
            printf("结束 code=%d message=%s", (int)r.code, r.result->message.c_str());
            
            if(r.result->message == "success")
            this->world_model->lift_cmd_info.state = ROS2ActionInfo::ActionState::Success; 
        }
        else
        {
           std::cout<<"[ROS2Action] 上楼梯中 "<<status<<" status完成\n";
        }
    };
    this->client->async_send_goal(goal, opt);

}