#include "br_brain/missions/build_sky.h"


#include <iostream>

BuildSky::BuildSky(WorldModel* world_model, SkillLayer* skill_layer, MissionDetails mission_details) :
Mission(world_model, skill_layer, mission_details) {}








void BuildSky::Enter()
{

}










void BuildSky::OnStop()
{

}


void BuildSky::Arb_Interrupt()
{
    this->Is_Mission_Normally = false;
}





Mission::MissionStatus BuildSky::Execute()
{

    return MissionStatus::Done;

}
