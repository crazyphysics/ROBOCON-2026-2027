#pragma once



#include <cstdint>

enum EarthStatus : uint8_t
{
    PLACE = 0,
    PICKUP = 1,
};


//抓取动作的特殊信息
struct EarthRequire
{
    uint8_t status;

};







