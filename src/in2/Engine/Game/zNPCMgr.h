#ifndef ZNPCMGR_H
#define ZNPCMGR_H

#include "xRMemData.h"
#include "xVec3.h"
#include "zNPCTypes.h"

struct st_XORDEREDARRAY;
struct xAnimTable;
struct xBase;
struct xDynAsset;
struct xEntAsset;
struct xScene;

namespace zNPC {
class zNPCCommon;
class zNPCInstance;
}

struct zNPCMgr : RyzMemData
{
    xAnimTable* CreateAnimTable(en_npctyp);
    zNPC::zNPCInstance* FindNPC(U32 aid);
};

struct zSurroundedBy
{
    zNPC::zNPCCommon* npc;
    xVec3 moveToPos;
};

zNPCMgr* zNPCMgrSelf();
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
void zNPCMgr_ProjectileCollisionOnAll();
void zNPCMgr_ProjectileCollisionOffAll();
void zNPCMgr_switchedNavmeshes();
void zNPCMgr_sceneRender();
void zNPCMgr_sceneRenderFreezing();
void zNPCMgr_scenePostRender();
void zNPCMgr_scenePostRenderCleanup();
S32 zNPCMgr_preCreateNPCs();
xBase* zNPCMgr_createDynNPCInst(const xEntAsset* assdat, const xDynAsset* dynass, S32 siz_dynass);
void zNPCMgr_findFX();

extern zSurroundedBy gSurroundedBy[32];
extern S32 gSurroundedByTotal;

#endif
