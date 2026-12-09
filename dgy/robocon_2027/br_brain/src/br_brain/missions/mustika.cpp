#include "br_brain/missions/mustika.h"


#include <iostream>

Mustika::Mustika(WorldModel* world_model, SkillLayer* skill_layer, MissionDetails mission_details) :
Mission(world_model, skill_layer, mission_details) {}








void Mustika::Enter()
{

}










void Mustika::OnStop()
{

}


void Mustika::Arb_Interrupt()
{
    this->Is_Mission_Normally = false;
}





Mission::MissionStatus Mustika::Execute()
{

    return MissionStatus::Done;

}
