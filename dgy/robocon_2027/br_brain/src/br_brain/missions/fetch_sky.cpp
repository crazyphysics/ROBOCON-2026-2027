#include "br_brain/missions/fetch_sky.h"


#include <iostream>

FetchSky::FetchSky(WorldModel* world_model, SkillLayer* skill_layer, MissionDetails mission_details) :
Mission(world_model, skill_layer, mission_details) {}








void FetchSky::Enter()
{

}










void FetchSky::OnStop()
{

}


void FetchSky::Arb_Interrupt()
{
    this->Is_Mission_Normally = false;
}





Mission::MissionStatus FetchSky::Execute()
{

    return MissionStatus::Done;

}
