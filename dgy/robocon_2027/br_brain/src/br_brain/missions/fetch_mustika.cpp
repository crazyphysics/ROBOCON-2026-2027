#include "br_brain/missions/fetch_mustika.h"


#include <iostream>

FetchMustika::FetchMustika(WorldModel* world_model, SkillLayer* skill_layer, MissionDetails mission_details) :
Mission(world_model, skill_layer, mission_details) {}








void FetchMustika::Enter()
{

}










void FetchMustika::OnStop()
{

}


void FetchMustika::Arb_Interrupt()
{
    this->Is_Mission_Normally = false;
}





Mission::MissionStatus FetchMustika::Execute()
{

    return MissionStatus::Done;

}
