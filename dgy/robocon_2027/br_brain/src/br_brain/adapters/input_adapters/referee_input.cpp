#include "br_brain/adapters/input_adapters/referee_input.h"





void RefereeInputAdapter::Init(rclcpp::Node* node, WorldModel* world_model)
{

    this->world_model = world_model;


    this->debug_sub = node->create_subscription<std_msgs::msg::String>(
            "/debug", 10,
            std::bind(&RefereeInputAdapter::OnDebug, this, std::placeholders::_1)
        );


        //裁判事件订阅 字符串映射为Event
    this->event_sub = node->create_subscription<std_msgs::msg::String>(
        "/event", 10,
        std::bind(&RefereeInputAdapter::OnEvent, this, std::placeholders::_1)
    );
    

    
}





Event RefereeInputAdapter::TakeEvent()
{
    if(this->events.empty())return Event::None;

    Event ev = this->events.front();
    this->events.pop_front();

    return ev;
}




void RefereeInputAdapter::OnEvent(const std_msgs::msg::String::SharedPtr msg)
{

    if(msg->data == "start")        this->events.push_back(Event::Start);
    else if(msg->data == "retry")   this->events.push_back(Event::RefereeRetry);
    else if(msg->data == "buzzer")  this->events.push_back(Event::Buzzer);
    
}

void RefereeInputAdapter::OnDebug(const std_msgs::msg::String::SharedPtr msg)
{

    if(msg->data == "debug")
    {
        this->world_model->debug_require = true;
    }

}