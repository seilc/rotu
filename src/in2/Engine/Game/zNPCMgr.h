#ifndef ZNPCMGR_H
#define ZNPCMGR_H

#include "xRMemData.h"
#include "xVec3.h"
#include "zNPCTypes.h"

struct st_XORDEREDARRAY;
struct xAnimTable;
struct xBase;
struct xDynAsset;
struct xEnt;
struct xEntAsset;
struct xScene;
struct zCommonPlayer;

namespace zNPC {
class zNPCCommon;
class zNPCInstance;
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

struct zNPCMgr : RyzMemData
{
    xAnimTable* CreateAnimTable(en_npctyp);
    zNPC::zNPCInstance* FindNPC(U32 aid);
    S32 GetInstanceCount(S32 type);
    zNPC::zNPCInstance* GetInstance(en_npctyp type, S32 index);
};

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
void zNPCMgrStartNukeMoveVisual(xEnt*, xVec3*, F32, F32, F32);
void zNPCMgrFreezeInRadius(xVec3*, F32, F32);
xBase* zNPCMgr_createDynNPCInst(const xEntAsset* assdat, const xDynAsset* dynass, S32 siz_dynass);
void zNPCMgr_SurroundedAdd(zNPC::zNPCCommon* npc, xVec3* pos);
void zNPCMgr_findFX();

extern zNPCMgrGroupTarget gNPCMgrGroupTarget;
extern F32 zNPCFreezeTimeTable[NPC_TYPE_COUNT][2];
extern F32 zNPCThawTimeTable[NPC_TYPE_COUNT][2];
extern zSurroundedBy gSurroundedBy[32];
extern S32 gSurroundedByTotal;

#endif
