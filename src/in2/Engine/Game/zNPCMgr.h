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
st_XORDEREDARRAY* zNPCMgr_GetNPCList();
void zNPCMgr_Startup();
void zNPCMgr_Shutdown();
void zNPCMgr_ProjectileCollisionOnAll();
void zNPCMgr_ProjectileCollisionOffAll();
void zNPCMgr_switchedNavmeshes();
xBase* zNPCMgr_createDynNPCInst(const xEntAsset* assdat, const xDynAsset* dynass, S32 siz_dynass);

extern zSurroundedBy gSurroundedBy[32];
extern S32 gSurroundedByTotal;

#endif
