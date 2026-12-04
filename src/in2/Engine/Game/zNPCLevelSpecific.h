#ifndef ZNPCLEVELSPECIFIC_H
#define ZNPCLEVELSPECIFIC_H

#include "types.h"

enum ezGameLevel
{
    ezGAMELEVEL_UT01,
    ezGAMELEVEL_DD01,
    ezGAMELEVEL_MT01,
    ezGAMELEVEL_BB01,
    ezGAMELEVEL_B101,
    ezGAMELEVEL_MM01,
    ezGAMELEVEL_RF01,
    ezGAMELEVEL_B201,
    ezGAMELEVEL_UW01,
    ezGAMELEVEL_CC01,
    ezGAMELEVEL_B301,
    ezGAMELEVEL_A10x,
    ezGAMELEVEL_A20x,
    ezGAMELEVEL_A30x,
    ezGAMELEVEL_Misc,
    ezGAMELEVEL_Total
};

extern ezGameLevel gNPCGameLevel;

F32 zNPCLevelSpecificGetUpdateDistance();
F32 zNPCLevelSpecificGetSurrenderDistance();
bool zNPCLevelSpecificIsIceLevel();
bool zNPCLevelSpecificIsMetalLevel();
bool zNPCLevelSpecificIsDirtLevel();

#endif
