#include "br_brain/missions/mission_base.h"

Mission::Mission(WorldModel* world_model, SkillLayer* skill_layer, MissionDetails mission_details) : 
world_model(world_model), skill_layer(skill_layer), mission_details(mission_details) 
{
    this->action_sequnce = std::make_unique<ActionSequence>();

}



MissionID Mission::GetMissionID()
{
    return this->mission_details.mission_id;
}


//Mission的停止
void Mission::Stop()
{
    std::cout<<"[Mission] Stop中\n";
    
    //清理动作
    std::cout<<"[Mission] Stop ActionSequence中\n";
    this->action_sequnce->StopActions();
    std::cout<<"[Mission] Stop ActionSequence成功\n";
    
    //清理技能
    std::cout<<"[Mission] Stop SkillLayer中\n";
    this->skill_layer->StopSkills();
    std::cout<<"[Mission] Stop SkillLayer成功\n";
    
    //派生类钩子清理
    std::cout<<"[Mission] Stop 派生类钩子OnStop\n";
    this->OnStop();
    std::cout<<"[Mission] Stop 派生类钩子OnStop成功\n";


}

