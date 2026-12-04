#include "xCommon.h"
#include "zNPCTypes.h"

#include "xEntMotion.h"
#include "xPad.h"
#include "xPtankPool.h"
#include "zNPCBomber.h"

const zNPCTypeInfo* zNPCTypesGetInfo()
{
    static const zNPCTypeInfo info[] = {
        { 1, NULL, NULL, NULL, NULL, NULL },
        { 2, NULL, NULL, NULL, NULL, NULL },
        { 3, NULL, NULL, NULL, NULL, NULL },
        { 4, NULL, NULL, NULL, NULL, NULL },
        { 5, NULL, NULL, NULL, NULL, NULL },
        { 6, NULL, NULL, zNPC::zNPCBomber::StaticSceneSetup, NULL, zNPC::zNPCBomber::SceneExit },
        { 7, NULL, NULL, NULL, NULL, NULL },
        { 8, NULL, NULL, NULL, NULL, NULL },
        { 9, NULL, NULL, NULL, NULL, NULL },
        { 10, NULL, NULL, NULL, NULL, NULL },
        { 11, NULL, NULL, NULL, NULL, NULL },
        {}
    };

    return info;
}
