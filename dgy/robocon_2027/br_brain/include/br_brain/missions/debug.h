#pragma once

#include "br_brain/missions/mission_base.h"

class Debug : public Mission
{
public:
    Debug(WorldModel* world_model, SkillLayer* skill_layer, MissionDetails mission_details);

    void Enter() override;
    MissionStatus Execute() override;

    
    void Arb_Interrupt() override;
    
private:
    //扩展Stop hook
    void OnStop() override;

    
private:
    
    int cnt = 0;



};