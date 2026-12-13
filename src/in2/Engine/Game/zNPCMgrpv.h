#ifndef ZNPCMGRPV_H
#define ZNPCMGRPV_H

#include "xBase.h"
#include "xordarray.h"
#include "xRMemData.h"
#include "zNPCMgr.h"
#include "zNPCSquad.h"
#include "zNPCTypes.h"

struct xAnimTable;
struct xEnt;
struct xScene;
struct zCommonPlayer;

namespace xRumble {
struct sphericalEmitter;
}

namespace zNPC {
class zNPCBase;
class zNPCInstance;
}

#define k_MAX_RUMBLE_PER_TYPE 5 // GUESSED NAME
#define k_POSSIBLE_ACTOR_MAX 16

struct zNPCRumble
{
    xRumble::sphericalEmitter* emitter;
};

struct zNPCMgr : RyzMemData
{
    st_XORDEREDARRAY npclist;
    xBase selfbase;
    zNPCSquadMeleeAttack meleeAttackSquad[4];
    void* npcPool[NPC_TYPE_COUNT];
    S32 poolCount[NPC_TYPE_COUNT];
    void* instanceList[NPC_TYPE_COUNT];
    S32 instanceCount[NPC_TYPE_COUNT];
    F32 npcOutOfRangeTimer;
    zNPCRumble rumblePool[ezNPCRT_Total][k_MAX_RUMBLE_PER_TYPE];

    zNPCMgr() {}
    ~zNPCMgr() {}

    void SwitchedNavmeshes();
    void Startup();
    void Shutdown();
    xAnimTable* CreateAnimTable(en_npctyp type);
    void FindRumbleFx();
    zNPCRumble* GetFreeRumble(ezNPCRumbleType type);
    void StartRumble(ezNPCRumbleType type, xVec3* pos);
    void StartRumbleWithTime(xVec3* pos, F32 inTime);
    void SceneInit();
    void ScenePrepare(S32 cnt);
    void SceneFinish();
    void SceneExit();
    void SceneReset();
    void FillInAllocOrder(zNPC::zNPCInstance** array, en_npctyp type);
    void StartNukeMoveVisual(xEnt* ent, xVec3* sourcePos, F32 inTime, F32 inRadius, F32 outRadius);
    void FreezeInRadiusOfType(en_npctyp type, xVec3* pos, F32 radius2, F32 intensity);
    void FreezeInRadius(xVec3* pos, F32 radius, F32 intensity);
    void ScenePostInit();
    void SceneSetup();
    void ScenePostRender();
    void ScenePostRenderCleanup();
    void SceneRender();
    void SceneRenderFreezing();
    zNPC::zNPCInstance* FindNPC(U32 aid);
    void PreCreate();
    void PostCreate(zNPC::zNPCInstance* npc);
    S32 PreCreateNPCs();
    S32 GetInstanceCount(S32 type) { return instanceCount[type]; }
    zNPC::zNPCInstance* GetInstance(en_npctyp type, S32 index);
    zNPC::zNPCBase* GetData(en_npctyp type, S32 index);
    xBase* CreateDynNPC(const xEntAsset* ent_asset, const xDynAsset* dyn_asset, S32 siz_dynass);
    S32 FindFreeData(zNPC::zNPCBase** array, en_npctyp type, const xVec3& pos);
    void CalculateUsefulInfo(xScene*, F32);
    bool GetFreePoolData(zNPC::zNPCInstance* inst, S32 freeIndex);
    void SceneTimestep(xScene* xscn, F32 dt);
    U8 IsThisScientistInDanger(zNPC::zNPCCommon* npc, en_npctyp type);
    bool IsThisScientistInDanger(zNPC::zNPCCommon* npc);
    void PlayerDefeated(zCommonPlayer* player);
    void NPCProjectileCollisionOnAll();
    void NPCProjectileCollisionOffAll();
};

#endif
