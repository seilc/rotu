#include "xCommon.h"
#include "zNPCTypes.h"

#include "xEntMotion.h"
#include "xPad.h"
#include "xPtankPool.h"
#include "zNPCBomber.h"

const zNPCTypeInfo* zNPCTypesGetInfo()
{
    static const zNPCTypeInfo info[] = {
        { eNPCType_Humanoid, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Rat, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Chicken, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Driller, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Shooter, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Bomber, NULL, NULL, zNPC::zNPCBomber::StaticSceneSetup, NULL, zNPC::zNPCBomber::SceneExit },
        { eNPCType_RobotTank, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Enforcer, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Scientist, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_BossUnderminerDrill, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_BossUnderminerUM, NULL, NULL, NULL, NULL, NULL },
        {}
    };

    return info;
}
