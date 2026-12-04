#ifndef ZNPCMGR_H
#define ZNPCMGR_H

#include "xRMemData.h"
#include "xVec3.h"
#include "zNPCTypes.h"

struct xAnimTable;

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
void zNPCMgr_ProjectileCollisionOnAll();
void zNPCMgr_ProjectileCollisionOffAll();
void zNPCMgr_switchedNavmeshes();

extern zSurroundedBy gSurroundedBy[32];
extern S32 gSurroundedByTotal;

#endif
