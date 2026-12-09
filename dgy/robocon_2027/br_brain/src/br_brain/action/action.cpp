#include "br_brain/action/action.h"



Action::Action(WorldModel* world_model) : world_model(world_model) {}







// 使用NVI手法 此处调用派生类覆写后的钩子

void Action::StopAction()
{

    //如果动作的状态本身是Idle 不必进行停止动作
    if(this->current_state == ActionState::IDLE) return;

    std::cout<<"[Action] StopAction中 调用派生类OnStop方法\n";
    
    //调用派生类的清理钩子
    this->OnStop();
    
    std::cout<<"[Action] StopAction中 基类清理Skill\n";

    for(auto& skill : this->current_skillpool)
    {
        if(skill)   skill->Stop();
        else        std::cout<<"[Error] 释放技能空指针\n";
    }

    this->current_state = ActionState::IDLE;

    std::cout<<"[Action] StopAction完毕\n";


}