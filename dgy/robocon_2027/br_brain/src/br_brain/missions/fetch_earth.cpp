#include "br_brain/missions/fetch_earth.h"


#include <iostream> 

FetchEarth::FetchEarth(WorldModel* world_model, SkillLayer* skill_layer, MissionDetails mission_details) : 
Mission(world_model, skill_layer, mission_details) {}







void FetchEarth::Enter()
{

}









void FetchEarth::OnStop()
{

}



void FetchEarth::Arb_Interrupt()
{
    this->Is_Mission_Normally = false;
}







Mission::MissionStatus FetchEarth::Execute()
{

    return MissionStatus::Done;

}




