#pragma once

#include "br_brain/missions/mission_base.h"

class FetchMustika : public Mission
{
public:
    FetchMustika(WorldModel* world_model, SkillLayer* skill_layer, MissionDetails mission_details);

    void Enter() override;
    MissionStatus Execute() override;

    void Arb_Interrupt() override;

private:
    //扩展Stop hook
    void OnStop() override;


};