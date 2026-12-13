#ifndef ZNPCTYPES_H
#define ZNPCTYPES_H

#include "types.h"

enum en_npctyp
{
    NPC_TYPE_UNKNOWN,
    NPC_TYPE_HUMANOID,
    NPC_TYPE_RAT,
    NPC_TYPE_CHICKEN,
    NPC_TYPE_DRILLER,
    NPC_TYPE_SHOOTER,
    NPC_TYPE_BOMBER,
    NPC_TYPE_ROBOTTANK,
    NPC_TYPE_ENFORCER,
    NPC_TYPE_SCIENTIST,
    NPC_TYPE_BOSSUNDERMINERDRILL,
    NPC_TYPE_BOSSUNDERMINERUM,
    NPC_TYPE_COUNT,
    PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT,
    PLAYER_TYPE_FROZONE,
    NPC_TYPE_FORCE_INT = FORCEENUMSIZEINT
};

enum eNPCType
{
    eNPCType_None = -1,
    eNPCType_Unknown = -1,
    eNPCType_First = 0,
    // GUESSED NAMES
    eNPCType_Common = 0,
    eNPCType_Humanoid,
    eNPCType_Rat,
    eNPCType_Chicken,
    eNPCType_Driller,
    eNPCType_Shooter,
    eNPCType_Bomber,
    eNPCType_RobotTank,
    eNPCType_Enforcer,
    eNPCType_Scientist,
    eNPCType_BossUnderminerDrill,
    eNPCType_BossUnderminerUM,

    eNPCTypeCount,
    eNPCTypeForceInt = FORCEENUMSIZEINT
};

struct zNPCTypeInfo
{
    U32 id;
    void(*scene_init)();
    void(*scene_enter)();
    void(*setup)();
    void(*reset)();
    void(*scene_exit)(); // GUESSED NAME
};

const zNPCTypeInfo* zNPCTypesGetInfo();

#endif
