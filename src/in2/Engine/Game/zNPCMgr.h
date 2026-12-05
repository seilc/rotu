#ifndef ZNPCMGR_H
#define ZNPCMGR_H

#include "xVec3.h"
#include "zNPCTypes.h"

struct st_XORDEREDARRAY;
struct xBase;
struct xDynAsset;
struct xEnt;
struct xEntAsset;
struct xScene;
struct zCommonPlayer;
struct zNPCMgr;

namespace zNPC {
class zNPCCommon;
}

enum ezNPCRumbleType
{
    ezNPCRT_Tiny,
    ezNPCRT_Small,
    ezNPCRT_Medium,
    ezNPCRT_Large,
    ezNPCRT_Time,
    ezNPCRT_Total
};

#define k_MAX_SURROUNDED_BY 32

struct zNPCMgrGroupTarget
{
    bool valid;
    xVec3 center;
    F32 distance2;
};

struct zSurroundedBy
{
    zNPC::zNPCCommon* npc;
    xVec3 moveToPos;
};

void zNPCSetupFreezeAndThawTimeTable();
zNPCMgr* zNPCMgrSelf();
bool zNPCMgr_isThisScientistInDanger(zNPC::zNPCCommon* npc);
void zNPCMgr_PlayerDefeated(zCommonPlayer* player);
void zNPCMgr_findRumbles();
st_XORDEREDARRAY* zNPCMgr_GetNPCList();
void zNPCMgr_Startup();
void zNPCMgr_Shutdown();
void zNPCMgr_scenePrepare(S32 npccnt);
void zNPCMgr_sceneInit();
void zNPCMgr_sceneSetup();
void zNPCMgr_sceneFinish();
void zNPCMgr_sceneExit();
void zNPCMgr_sceneReset();
void zNPCMgr_scenePostInit();
void zNPCMgr_sceneTimestep(xScene* xscn, F32 dt);
void zNPCMgr_startRumble(ezNPCRumbleType type, xVec3* pos);
void zNPCMgr_startRumbleWithTime(xVec3* pos, F32 inTime);
void zNPCMgr_ProjectileCollisionOnAll();
void zNPCMgr_ProjectileCollisionOffAll();
void zNPCMgr_switchedNavmeshes();
void zNPCMgr_sceneRender();
void zNPCMgr_sceneRenderFreezing();
void zNPCMgr_scenePostRender();
void zNPCMgr_scenePostRenderCleanup();
S32 zNPCMgr_preCreateNPCs();
void zNPCMgrStartNukeMoveVisual(xEnt* ent, xVec3* sourcePos, F32 inTime, F32 inRadius, F32 outRadius);
void zNPCMgrFreezeInRadius(xVec3* pos, F32 radius, F32 intensity);
xBase* zNPCMgr_createDynNPCInst(const xEntAsset* assdat, const xDynAsset* dynass, S32 siz_dynass);
void zNPCMgr_findFX();
void zNPCMgr_SurroundedReset();
void zNPCMgr_SurroundedAdd(zNPC::zNPCCommon* npc, xVec3* pos);
void zNPCMgr_SurroundedUpdate(F32);
void zNPCIncidentalReset();
void zNPCIncidentalUpdate(F32 dt);
S32 zNPCMgr_OrdTest_npcid(const void* vkey, void* vitem);
S32 zNPCMgr_OrdComp_npcid(void* vkey, void* vitem);

extern zNPCMgrGroupTarget gNPCMgrGroupTarget;
extern F32 zNPCFreezeTimeTable[NPC_TYPE_COUNT][2];
extern F32 zNPCThawTimeTable[NPC_TYPE_COUNT][2];
extern zSurroundedBy gSurroundedBy[k_MAX_SURROUNDED_BY];
extern S32 gSurroundedByTotal;

#endif
