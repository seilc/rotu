#include "xCommon.h"
#include "zNPCMgr.h"

#include "xEnt.h"
#include "xModelAsset.h"
#include "xMovePoint.h"
#include "zAssetTypes.h"
#include "zBase.h"
#include "zCombat.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zLOD.h"
#include "zNPC.h"
#include "xCam.h"
#include "xRand.h"
#include "xRumbleEmitter.h"
#include "xString.h"
#include "zNPCAsset.h"
#include "xstransvc.h"
#include "zNPCBlurFX.h"
#include "zNPCBomber.h"
#include "zNPCBossUnderminerDrill.h"
#include "zNPCBossUnderminerUM.h"
#include "zNPCChicken.h"
#include "zNPCDodgeList.h"
#include "zNPCDrillMovementDust.h"
#include "zNPCDriller.h"
#include "zNPCEnforcer.h"
#include "zNPCFireball.h"
#include "zNPCFootsteps.h"
#include "zNPCGroundShooter.h"
#include "zNPCLevelSpecific.h"
#include "zNPCMelee.h"
#include "zNPCMgrpv.h"
#include "zNPCNavigation.h"
#include "zEnt.h"
#include "zNPCOneLiner.h"
#include "zNPCPerception.h"
#include "zOneLinerSystem.h"
#include "zNPCProjectileFrozen.h"
#include "zNPCRat.h"
#include "zNPCRobotTank.h"
#include "zNPCScientist.h"
#include "zNPCTypes.h"
#include "zPlayer.h"
#include "zScene.h"

#include "decomp.h"

#include <alloca.h>
#include <stdio.h>
#include <stdlib.h>

using namespace zNPC;

enum ezIncidentalState
{
    ezINCIDENTALSTATE_Waiting,
    ezINCIDENTALSTATE_Testing,
    ezINCIDENTALSTATE_InProgress,
    ezINCIDENTALSTATE_Completed,
    ezINCIDENTALSTATE_Total
};

#define k_MAX_INCIDENTALS 1 // GUESSED NAME

struct zNPCMgrIncidental
{
    ezIncidentalState state;
    zNPCCommon* actor[1];
    S32 actorTotal;
    F32 waitTime;
    S32 lastTestedIdx;
};

bool gNotSentPoolCreatedEvent = true;
zNPCMgrGroupTarget gNPCMgrGroupTarget;
zNPCMgrIncidental gNPCIncidental[k_MAX_INCIDENTALS];
zSurroundedBy gSurroundedBy[k_MAX_SURROUNDED_BY];
S32 gSurroundedByTotal;
F32 zNPCFreezeTimeTable[NPC_TYPE_COUNT][2];
F32 zNPCThawTimeTable[NPC_TYPE_COUNT][2];

namespace {

struct creationData
{
    void (*createTable)(xAnimTable*);
    void (*initCombatDamage)();
    zNPCInstance* (*createInstance)(void*, const xModelAssetInfo*, U32, zNPCAsset*, S32);
    U32 instanceSize;
    U32 dataSize;
};

template <class T>
inline zNPCInstance* create(void* object, const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
{
    return new (object) T(model_asset, type, npc_asset, npc_asset_size);
}

creationData g_creationData[NPC_TYPE_COUNT] = {
    {},
    {
        zNPCMelee::create_anim_table,
        zNPCMelee::InitCombatAttacks,
        create<zNPCMelee::inst_type>,
        sizeof(zNPCMelee::inst_type),
        sizeof(zNPCMelee),
    },
    {
        zNPCRat::create_anim_table,
        zNPCRat::InitCombatAttacks,
        create<zNPCRat::inst_type>,
        sizeof(zNPCRat::inst_type),
        sizeof(zNPCRat),
    },
    {
        zNPCChicken::create_anim_table,
        zNPCChicken::InitCombatAttacks,
        create<zNPCChicken::inst_type>,
        sizeof(zNPCChicken::inst_type),
        sizeof(zNPCChicken),
    },
    {
        zNPCDriller::create_anim_table,
        zNPCDriller::InitCombatAttacks,
        create<zNPCDriller::inst_type>,
        sizeof(zNPCDriller::inst_type),
        sizeof(zNPCDriller),
    },
    {
        zNPCGroundShooter::create_anim_table,
        zNPCGroundShooter::InitCombatAttacks,
        create<zNPCGroundShooter::inst_type>,
        sizeof(zNPCGroundShooter::inst_type),
        sizeof(zNPCGroundShooter),
    },
    {
        zNPCBomber::create_anim_table,
        zNPCBomber::InitCombatAttacks,
        create<zNPCBomber::inst_type>,
        sizeof(zNPCBomber::inst_type),
        sizeof(zNPCBomber),
    },
    {
        zNPCRobotTank::create_anim_table,
        zNPCRobotTank::InitCombatAttacks,
        create<zNPCRobotTank::inst_type>,
        sizeof(zNPCRobotTank::inst_type),
        sizeof(zNPCRobotTank),
    },
    {
        zNPCEnforcer::create_anim_table,
        zNPCEnforcer::InitCombatAttacks,
        create<zNPCEnforcer::inst_type>,
        sizeof(zNPCEnforcer::inst_type),
        sizeof(zNPCEnforcer),
    },
    {
        zNPCScientist::create_anim_table,
        zNPCScientist::InitCombatAttacks,
        create<zNPCScientist::inst_type>,
        sizeof(zNPCScientist::inst_type),
        sizeof(zNPCScientist),
    },
    {
        zNPCBossUnderminerDrill::create_anim_table,
        zNPCBossUnderminerDrill::InitCombatAttacks,
        create<zNPCBossUnderminerDrill::inst_type>,
        sizeof(zNPCBossUnderminerDrill::inst_type),
        sizeof(zNPCBossUnderminerDrill),
    },
    {
        zNPCBossUnderminerUM::create_anim_table,
        zNPCBossUnderminerUM::InitCombatAttacks,
        create<zNPCBossUnderminerUM::inst_type>,
        sizeof(zNPCBossUnderminerUM::inst_type),
        sizeof(zNPCBossUnderminerUM),
    },
};

S32 g_poolSize[NPC_TYPE_COUNT] = { 0, 20, 10, 10, 20, 20, 10, 5, 10, 10, 1, 1 };
S32 g_modinit;
zNPCMgr* g_npcmgr;
xTWEAKABLE F32 ONE_LINER_NO_ENEMIES_TIME = 10.0f;

} // namespace

void zNPCSetupFreezeAndThawTimeTable()
{
    zNPCFreezeTimeTable[NPC_TYPE_HUMANOID][0] = 0.5f;
    zNPCFreezeTimeTable[NPC_TYPE_HUMANOID][1] = 0.75f;
    zNPCThawTimeTable[NPC_TYPE_HUMANOID][0] = 5.0f;
    zNPCThawTimeTable[NPC_TYPE_HUMANOID][1] = 4.5f;

    zNPCFreezeTimeTable[NPC_TYPE_RAT][0] = 0.0f;
    zNPCFreezeTimeTable[NPC_TYPE_RAT][1] = 0.0f;
    zNPCThawTimeTable[NPC_TYPE_RAT][0] = 0.0f;
    zNPCThawTimeTable[NPC_TYPE_RAT][1] = 0.0f;

    zNPCFreezeTimeTable[NPC_TYPE_CHICKEN][0] = 0.0f;
    zNPCFreezeTimeTable[NPC_TYPE_CHICKEN][1] = 0.0f;
    zNPCThawTimeTable[NPC_TYPE_CHICKEN][0] = 0.0f;
    zNPCThawTimeTable[NPC_TYPE_CHICKEN][1] = 0.0f;

    zNPCFreezeTimeTable[NPC_TYPE_DRILLER][0] = 1.0f;
    zNPCFreezeTimeTable[NPC_TYPE_DRILLER][1] = 1.0f;
    zNPCThawTimeTable[NPC_TYPE_DRILLER][0] = 5.0f;
    zNPCThawTimeTable[NPC_TYPE_DRILLER][1] = 4.5f;

    zNPCFreezeTimeTable[NPC_TYPE_SHOOTER][0] = 0.5f;
    zNPCFreezeTimeTable[NPC_TYPE_SHOOTER][1] = 0.75f;
    zNPCThawTimeTable[NPC_TYPE_SHOOTER][0] = 5.0f;
    zNPCThawTimeTable[NPC_TYPE_SHOOTER][1] = 4.5f;

    zNPCFreezeTimeTable[NPC_TYPE_BOMBER][0] = 1.0f;
    zNPCFreezeTimeTable[NPC_TYPE_BOMBER][1] = 1.0f;
    zNPCThawTimeTable[NPC_TYPE_BOMBER][0] = 2.5f;
    zNPCThawTimeTable[NPC_TYPE_BOMBER][1] = 2.0f;

    zNPCFreezeTimeTable[NPC_TYPE_ROBOTTANK][0] = 5.0f;
    zNPCFreezeTimeTable[NPC_TYPE_ROBOTTANK][1] = 5.0f;
    zNPCThawTimeTable[NPC_TYPE_ROBOTTANK][0] = 10.0f;
    zNPCThawTimeTable[NPC_TYPE_ROBOTTANK][1] = 10.0f;

    zNPCFreezeTimeTable[NPC_TYPE_ENFORCER][0] = 2.0f;
    zNPCFreezeTimeTable[NPC_TYPE_ENFORCER][1] = 2.0f;
    zNPCThawTimeTable[NPC_TYPE_ENFORCER][0] = 2.0f;
    zNPCThawTimeTable[NPC_TYPE_ENFORCER][1] = 2.0f;

    zNPCFreezeTimeTable[NPC_TYPE_SCIENTIST][0] = 0.0f;
    zNPCFreezeTimeTable[NPC_TYPE_SCIENTIST][1] = 0.0f;
    zNPCThawTimeTable[NPC_TYPE_SCIENTIST][0] = 0.0f;
    zNPCThawTimeTable[NPC_TYPE_SCIENTIST][1] = 0.0f;

    zNPCFreezeTimeTable[NPC_TYPE_BOSSUNDERMINERDRILL][0] = 3.0f;
    zNPCFreezeTimeTable[NPC_TYPE_BOSSUNDERMINERDRILL][1] = 3.0f;
    zNPCThawTimeTable[NPC_TYPE_BOSSUNDERMINERDRILL][0] = 7.0f;
    zNPCThawTimeTable[NPC_TYPE_BOSSUNDERMINERDRILL][1] = 7.0f;

    zNPCFreezeTimeTable[NPC_TYPE_BOSSUNDERMINERUM][0] = 0.0f;
    zNPCFreezeTimeTable[NPC_TYPE_BOSSUNDERMINERUM][1] = 0.0f;
    zNPCThawTimeTable[NPC_TYPE_BOSSUNDERMINERUM][0] = 0.0f;
    zNPCThawTimeTable[NPC_TYPE_BOSSUNDERMINERUM][1] = 0.0f;
}

namespace {

template <class T>
inline T* pushTempArray(S32 size)
{
    return (T*)xMEMPUSHTEMP(size * sizeof(T));
}

void event_wrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    zNPCInstance* inst = (zNPCInstance*)to;

    switch (toEvent) {
    case eEventVisibilityCullOn:
        inst->set_visibility_cull(true);
        inst->ShouldHaveData();
        return;
    case eEventVisibilityCullOff:
        inst->set_visibility_cull(false);
        if (inst->ShouldHaveData() && inst->get_flags().activated && inst->get_data()) {
            inst->get_data()->activate();
        }
        return;
    case eEventEnable:
        inst->set_living(true);

        if (!inst->get_flags().visibilityCull) {
            if (!inst->get_data()) {
                zNPCMgr* mgr = zNPCMgrSelf();
                mgr->GetFreePoolData(inst, 0);
            }
        }
        return;
    case eEventDisable:
        inst->set_living(false);
        inst->set_activated(false);
        if (inst->get_data()) {
            inst->get_data()->deactivate();
        }
        return;
    case eEventNPCIgnoreAllDamageOn:
        inst->SetIngoreAllDamage(true);
        return;
    case eEventNPCIgnoreAllDamageOff:
        inst->SetIngoreAllDamage(false);
        return;
    case eEventNPCNukeOn:
        inst->SetNuke(true);
        return;
    case eEventNPCNukeOff:
        inst->SetNuke(false);
        return;
    case eEventNPCDetectOn:
        inst->SetDetect(true);
        return;
    case eEventNPCDetectOff:
        inst->SetDetect(false);
        return;
    case eEventNPCChaseOn:
        inst->SetChase(true);
        return;
    case eEventNPCChaseOff:
        inst->SetChase(false);
        return;
    case eEventNPCAttackOn:
        inst->SetAttack(true);
        return;
    case eEventNPCAttackOff:
        inst->SetAttack(false);
        return;
    case eEventNPCNoMovementRadius:
        inst->SetMovementRadius(1000.0f);
        return;
    case eEventNPCSetMovementRadius:
    {
        if (toParamWidget) {
            xVec3* pos;
            if (toParamWidget->baseType == eBaseTypeMovePoint) {
                pos = xMovePointGetPos((xMovePoint*)toParamWidget);
            } else {
                pos = xEntGetPos((xEnt*)toParamWidget);
            }
            inst->SetManualMovementRadiusCenter(pos);
        }

        inst->SetMovementRadius(toParam[0]);
        return;
    }
    case eEventReset:
    case eEventDebugReset:
        inst->reset_last_frame();
        inst->squelch_spawning(false);
        if (!(inst->get_npc_asset()->ent_asset.baseFlags & k_XBASE_IS_ENABLED)) {
            inst->set_living(false);
            inst->set_activated(false);
            if (inst->get_data()) {
                inst->get_data()->reset();
                inst->get_data()->deactivate();
            }
            return;
        } else {
            inst->set_living(true);
            inst->set_activated(true);
            if (!inst->get_data()) {
                zNPCMgr* mgr = zNPCMgrSelf();
                mgr->GetFreePoolData(inst, 0);
            }

            if (inst->get_data()) {
                inst->get_data()->reset();
                inst->get_data()->activate();
            }
        }
        break;
    }

    zNPCBase* data = inst->get_data();
    if (data && inst->ShouldHaveData()) {
        data->systemEvent(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
    }
}

} // namespace

zNPCMgr* zNPCMgrSelf()
{
    return g_npcmgr;
}

bool zNPCMgr_isThisScientistInDanger(zNPCCommon* npc)
{
    return zNPCMgrSelf()->IsThisScientistInDanger(npc);
}

void zNPCMgr_PlayerDefeated(zCommonPlayer* player)
{
    zNPCMgrSelf()->PlayerDefeated(player);
}

void zNPCMgr_findRumbles()
{
    zNPCMgrSelf()->FindRumbleFx();
}

st_XORDEREDARRAY* zNPCMgr_GetNPCList()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    return &mgr->npclist;
}

void zNPCMgr_Startup()
{
    if (g_modinit++ != 0) {
        return;
    }

    g_npcmgr = new (IDTAG('N','P','C','M'), eMemMgrTag_Enemy, NULL) zNPCMgr;

    zNPCBlurFXSetup();

    g_npcmgr->Startup();

    zNPCSetupFreezeAndThawTimeTable();
}

void zNPCMgr_Shutdown()
{
    zNPCMgr* mgr = NULL;
    if (--g_modinit == 0) {
        mgr = zNPCMgrSelf();
        if (mgr) {
            mgr->Shutdown();
            delete mgr;
            g_npcmgr = NULL;
        }

        // BUG: calls itself
        zNPCMgr_Shutdown();
    }
}

void zNPCMgr_scenePrepare(S32 npccnt)
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePrepare(npccnt);
}

void zNPCMgr_sceneInit()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneInit();
}

void zNPCMgr_sceneSetup()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneSetup();
}

void zNPCMgr_sceneFinish()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneFinish();
}

void zNPCMgr_sceneExit()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneExit();
}

void zNPCMgr_sceneReset()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneReset();
}

void zNPCMgr_scenePostInit()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePostInit();
}

void zNPCMgr_sceneTimestep(xScene* xscn, F32 dt)
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneTimestep(xscn, dt);
}

void zNPCMgr_startRumble(ezNPCRumbleType type, xVec3* pos)
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->StartRumble(type, pos);
}

void zNPCMgr_startRumbleWithTime(xVec3* pos, F32 inTime)
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->StartRumbleWithTime(pos, inTime);
}

void zNPCMgr_ProjectileCollisionOnAll()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->NPCProjectileCollisionOnAll();
}

void zNPCMgr_ProjectileCollisionOffAll()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->NPCProjectileCollisionOffAll();
}

void zNPCMgr_switchedNavmeshes()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SwitchedNavmeshes();
}

void zNPCMgr::SwitchedNavmeshes()
{
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* inst = GetInstance(type, i);
            zNPCCommon* data = (zNPCCommon*)inst->get_data();
            if (data) {
                if (data->navigation_behavior) {
                    data->navigation_behavior->findChangedNavMesh();
                }
            }
        }
    }
}

void zNPCMgr_sceneRender()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneRender();
}

void zNPCMgr_sceneRenderFreezing()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneRenderFreezing();
}

void zNPCMgr_scenePostRender()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePostRender();
}

void zNPCMgr_scenePostRenderCleanup()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePostRenderCleanup();
}

S32 zNPCMgr_preCreateNPCs()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    return mgr->PreCreateNPCs();
}

void zNPCMgrStartNukeMoveVisual(xEnt* ent, xVec3* sourcePos, F32 inTime, F32 inRadius, F32 outRadius)
{
    zNPCMgrSelf()->StartNukeMoveVisual(ent, sourcePos, inTime, inRadius, outRadius);
}

void zNPCMgrFreezeInRadius(xVec3* pos, F32 radius, F32 intensity)
{
    zNPCMgrSelf()->FreezeInRadius(pos, radius, intensity);
}

xBase* zNPCMgr_createDynNPCInst(const xEntAsset* assdat, const xDynAsset* dynass, S32 siz_dynass)
{
    zNPCMgr* mgr = zNPCMgrSelf();
    return mgr->CreateDynNPC(assdat, dynass, siz_dynass);
}

void zNPCMgr::Startup()
{
    selfbase.id = IDTAG('N','P','C','M');
    selfbase.baseType = 171;
}

void zNPCMgr::Shutdown()
{
}

xAnimTable* zNPCMgr::CreateAnimTable(en_npctyp type)
{
    if (type <= NPC_TYPE_UNKNOWN || type >= NPC_TYPE_COUNT || !g_creationData[type].createTable) {
        return NULL;
    }

    xAnimTable* table = xAnimTableNew("AnimTable", 0x2b);
    g_creationData[type].createTable(table);
    g_creationData[type].initCombatDamage();
    return table;
}

static xModelInstance* _findFXFindModel(U32 aid)
{
    xModelInstance* model = NULL;
    RpAtomic* atomic = (RpAtomic*)xSTFindAsset(aid);
    if (atomic) {
        model = xModelInstanceAlloc(atomic, NULL, 0);
        model->modelID = aid;
    }
    return model;
}

void zNPCMgr_findFX()
{
    gBlurFXModelSpinAttack = _findFXFindModel(xStrHash("fx_driller_spin_blur.dff"));
}

void zNPCMgr::FindRumbleFx()
{
    char txt[128];
    U32 rumbleEmitID;
    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        sprintf(txt, "NME_RUMBLE_EMIT_TINY_0%d", i + 1);
        rumbleEmitID = xStrHash(txt);
        rumblePool[ezNPCRT_Tiny][i].emitter = (xRumble::sphericalEmitter*)zSceneFindObject(rumbleEmitID);
    }

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        sprintf(txt, "NME_RUMBLE_EMIT_SMALL_0%d", i + 1);
        rumbleEmitID = xStrHash(txt);
        rumblePool[ezNPCRT_Small][i].emitter = (xRumble::sphericalEmitter*)zSceneFindObject(rumbleEmitID);
    }

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        sprintf(txt, "NME_RUMBLE_EMIT_MEDIUM_0%d", i + 1);
        rumbleEmitID = xStrHash(txt);
        rumblePool[ezNPCRT_Medium][i].emitter = (xRumble::sphericalEmitter*)zSceneFindObject(rumbleEmitID);
    }

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        sprintf(txt, "NME_RUMBLE_EMIT_LARGE_0%d", i + 1);
        rumbleEmitID = xStrHash(txt);
        rumblePool[ezNPCRT_Large][i].emitter = (xRumble::sphericalEmitter*)zSceneFindObject(rumbleEmitID);
    }

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        sprintf(txt, "NME_RUMBLE_EMIT_TIME_0%d", i + 1);
        rumbleEmitID = xStrHash(txt);
        rumblePool[ezNPCRT_Time][i].emitter = (xRumble::sphericalEmitter*)zSceneFindObject(rumbleEmitID);
    }
}

zNPCRumble* zNPCMgr::GetFreeRumble(ezNPCRumbleType type)
{
    S32 lowestTimeLeftIdx = -1;
    F32 lowestTimeLeft = 0.0f;

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        if (rumblePool[type][i].emitter) {
            F32 effectTimeLeft = rumblePool[type][i].emitter->GetTimeLeft();
            if (effectTimeLeft <= 0.0f) {
                return &rumblePool[type][i];
            }

            if (effectTimeLeft <= lowestTimeLeft) {
                lowestTimeLeft = effectTimeLeft;
                lowestTimeLeftIdx = i;
            }
        }
    }

    if (lowestTimeLeftIdx >= 0) {
        return &rumblePool[type][lowestTimeLeftIdx];
    }

    return NULL;
}

void zNPCMgr::StartRumble(ezNPCRumbleType type, xVec3* pos)
{
    zNPCRumble* rumble = GetFreeRumble(type);
    S32 port = 0;
    if (rumble && rumble->emitter) {
        rumble->emitter->pAsset->position = *pos;
        rumble->emitter->pAsset->radius = 10.0f;
        rumble->emitter->radiusSqrd = xsqr(rumble->emitter->pAsset->radius);
        zEntEvent(rumble->emitter, eEventStartRumbleEffect, port);
    }
}

void zNPCMgr::StartRumbleWithTime(xVec3* pos, F32 inTime)
{
    zNPCRumble* rumble = NULL;
    S32 port = 0;

    rumble = GetFreeRumble(ezNPCRT_Time);
    if (rumble && rumble->emitter) {
        rumble->emitter->pAsset->position = *pos;
        rumble->emitter->pAsset->radius = 20.0f;
        rumble->emitter->pEffectAsset->time = inTime;
        rumble->emitter->radiusSqrd = xsqr(rumble->emitter->pAsset->radius);
        zEntEvent(rumble->emitter, eEventStartRumbleEffect, port);
    }
}

void zNPCMgr::SceneInit()
{
    zNPCFootstepsManager::Init();

    zNPCCommon::SceneSetup();

    const zNPCTypeInfo* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->scene_init)
            npctype->scene_init();
    }
}

void zNPCMgr::ScenePrepare(S32 cnt)
{
    gNotSentPoolCreatedEvent = true;

    zNPCLevelSpecificSetup();

    zNPCOneLinerSceneReset();

    gzNPCDrillerMgr.Reset(true);

    XOrdInit(&npclist, cnt, eMemMgrTag_Enemy);

    const zNPCTypeInfo* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->scene_enter)
            npctype->scene_enter();
    }
}

void zNPCMgr::SceneFinish()
{
    S32 i = 0;
    zNPCInstance* npc = NULL;

    for (i = 0; i < npclist.cnt; i++) {
        DECOMP_FORCEVREGS(npc);
    }

    XOrdDone(&npclist);
}

void zNPCMgr::SceneExit()
{
    const zNPCTypeInfo* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->scene_exit)
            npctype->scene_exit();
    }
}

void zNPCMgr::SceneReset()
{
    gNotSentPoolCreatedEvent = true;
    zNPCIncidentalReset();
    gzNPCDrillerMgr.Reset(true);
    zNPCDodgeListReset();
    zFX::zNPCDrillMovementDust::Reset();

    const zNPCTypeInfo* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->reset)
            npctype->reset();
    }

    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        if (instanceCount[type] > 0) {
            zNPCInstance** instanceArray = (zNPCInstance**)alloca(instanceCount[type] * sizeof(zNPCInstance*));

            for (S32 i = 0; i < instanceCount[type]; i++) {
                GetInstance(type, i)->reset_last_frame();
                GetInstance(type, i)->storedSpawn.valid = FALSE;
            }

            FillInAllocOrder(instanceArray, type);

            for (S32 i = 0; i < poolCount[type]; i++) {
                zNPCBase* data = GetData(type, i);
                data->set_instance(NULL);
            }

            for (S32 i = 0; i < poolCount[type]; i++) {
                zNPCBase* data = GetData(type, i);

                instanceArray[i]->set_data(data);
                instanceArray[i]->Reset();
                data->reset();
                if (instanceArray[i]->get_flags().living && instanceArray[i]->get_flags().activated) {
                    instanceArray[i]->get_data()->activate();
                } else {
                    instanceArray[i]->get_data()->deactivate();
                }
            }

            for (S32 i = poolCount[type]; i < instanceCount[type]; i++) {
                instanceArray[i]->surrender_data();
            }
        } else {
            npcPool[type] = NULL;
        }
    }
}
namespace {
xVec3 sNPCMgrSortCamPosition;
bool instanceCloser(const zNPCInstance* elem1, const zNPCInstance* elem2, const xVec3& pos)
{
    if (elem1->get_flags().living) {
        if (!elem2->get_flags().living) {
            return true;
        }

        return pos.Distance2(elem1->get_last_pos()) < pos.Distance2(elem2->get_last_pos());
    }

    if (elem2->get_flags().living) {
        return false;
    }

    return pos.Distance2(elem1->get_last_pos()) < pos.Distance2(elem2->get_last_pos());
}

S32 instanceClosestFirstSort(const void* elem1, const void* elem2)
{
    S32 icVal = instanceCloser(*(const zNPCInstance**)elem1, *(const zNPCInstance**)elem2, sNPCMgrSortCamPosition);
    if (icVal) {
        return 1;
    }

    return -1;
}

S32 dataFurthestFirstSort(const void* elem1, const void* elem2)
{
    const zNPCBase** elem1Base = (const zNPCBase**)elem1;
    const zNPCBase** elem2Base = (const zNPCBase**)elem2;

    S32 icVal = !instanceCloser((*elem1Base)->get_instance(), (*elem2Base)->get_instance(), sNPCMgrSortCamPosition);
    if (icVal) {
        return 1;
    }

    return -1;
}

} // namespace

void zNPCMgr::FillInAllocOrder(zNPCInstance** array, en_npctyp type)
{
    for (S32 i = 0; i < instanceCount[type]; i++) {
        array[i] = GetInstance(type, i);
    }
    sNPCMgrSortCamPosition = globals.cam->mat.pos;
    qsort(array, instanceCount[type], sizeof(zNPCInstance*), instanceClosestFirstSort);
}

void zNPCMgr::StartNukeMoveVisual(xEnt* ent, xVec3* sourcePos, F32 inTime, F32 inRadius, F32 outRadius)
{
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        if (instanceCount[type] > 0) {
            for (S32 i = 0; i < poolCount[type]; i++) {
                zNPCCommon* data = (zNPCCommon*)GetData(type, i);
                data->manager.nuke(ent, sourcePos, inTime, inRadius, outRadius);
            }
        }
    }
}

void zNPCMgr::FreezeInRadiusOfType(en_npctyp type, xVec3* pos, F32 radius2, F32 intensity)
{
    if (instanceCount[type] > 0) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            zNPCCommon* data = (zNPCCommon*)GetData(type, i);
            if (pos->Distance2(*xEntGetPos(data)) <= radius2) {
                data->Freeze(intensity);
            }
        }
    }
}

void zNPCMgr::FreezeInRadius(xVec3* pos, F32 radius, F32 intensity)
{
    radius = xsqr(radius);
    FreezeInRadiusOfType(NPC_TYPE_HUMANOID, pos, radius, intensity);
    FreezeInRadiusOfType(NPC_TYPE_DRILLER, pos, radius, intensity);
    FreezeInRadiusOfType(NPC_TYPE_SHOOTER, pos, radius, intensity);
    FreezeInRadiusOfType(NPC_TYPE_BOMBER, pos, radius, intensity);
    FreezeInRadiusOfType(NPC_TYPE_ENFORCER, pos, radius, intensity);
}

void zNPCMgr::ScenePostInit()
{
    zNPCProjectileFrozenInit(20);
    zNPCFireballSetup();
    zFX::zNPCDrillMovementDust::setup();

    const zNPCTypeInfo* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->setup)
            npctype->setup();
    }

    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        if (instanceCount[type] > 0) {
            poolCount[type] = g_poolSize[type];
            if (poolCount[type] > instanceCount[type]) {
                poolCount[type] = instanceCount[type];
            }

            npcPool[type] = xMEMALLOC(poolCount[type] * g_creationData[type].dataSize, 0);
            zNPCInstance** instanceArray = (zNPCInstance**)alloca(instanceCount[type] * sizeof(zNPCInstance*));
            FillInAllocOrder(instanceArray, type);

            for (S32 i = 0; i < poolCount[type]; i++) {
                zNPCBase* data = GetData(type, i);

                instanceArray[i]->create_data(data);
                if (instanceArray[i]->get_flags().living && instanceArray[i]->get_flags().activated) {
                    instanceArray[i]->get_data()->activate();
                } else {
                    instanceArray[i]->get_data()->deactivate();
                }
            }
        } else {
            npcPool[type] = NULL;
            poolCount[type] = 0;
        }
    }
}

namespace {

bool render_npc(zNPCBase* npc)
{
    zNPCInstance* inst = npc->get_instance();
    return inst->ShouldHaveData() && inst->get_flags().activated && (!npc->model || !(npc->model->Flags & ModelInstance_NoRender));
}

} // namespace

void zNPCMgr::SceneSetup()
{
    zNPCBase* npc = NULL;
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            npc = GetData(type, i);
            npc->scene_setup();
            zLODTable* lod = zLOD_Get(npc);

            if (lod) {
                if (lod->lodBucket[2]) {
                    npc->entShadow->shadowModel = lod->lodBucket[2][0]->Data;
                } else if (lod->lodBucket[1]) {
                    npc->entShadow->shadowModel = lod->lodBucket[1][0]->Data;
                }
            }
        }
    }
}

void zNPCMgr::ScenePostRender()
{
    zNPCBase* npc = NULL;
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            npc = GetData(type, i);

            if (render_npc(npc)) {
                npc->render_extra();

                npc->post_render_cleanup();
            }
        }
    }
}

void zNPCMgr::ScenePostRenderCleanup()
{
    zNPCBase* npc = NULL;
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            npc = GetData(type, i);

            if (render_npc(npc)) {
                npc->post_render_cleanup();
            }
        }
    }
}

void zNPCMgr::SceneRender()
{
    zNPCBase* npc = NULL;
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            npc = GetData(type, i);

            if (render_npc(npc)) {
                npc->render_npc();
            }
        }
    }
}

void zNPCMgr::SceneRenderFreezing()
{
    zNPCBase* npc = NULL;
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            npc = GetData(type, i);

            if (render_npc(npc)) {
                npc->render_npc_freezing();
            }
        }
    }
}

zNPCInstance* zNPCMgr::FindNPC(U32 aid)
{
    S32 idx = -1;

    idx = XOrdLookup(&npclist, (void*)aid, zNPCMgr_OrdTest_npcid);
    if (idx < 0) {
        return NULL;
    }

    return (zNPCInstance*)npclist.list[idx];
}

void zNPCMgr::PreCreate()
{
}

void zNPCMgr::PostCreate(zNPCInstance* npc)
{
    npc->eventFunc = event_wrapper;

    XOrdAppend(&npclist, npc);

    if (npclist.cnt == npclist.max) {
        XOrdSort(&npclist, zNPCMgr_OrdComp_npcid);
    }
}

S32 zNPCMgr::PreCreateNPCs()
{
    S32 count = zNPCAsset_CountNPCs(instanceCount);
    for (S32 i = 0; i < NPC_TYPE_COUNT; i++) {
        if (instanceCount[i] > 0) {
            instanceList[i] = xMEMALLOC(instanceCount[i] * g_creationData[i].instanceSize, 0);
            instanceCount[i] = 0;
        } else {
            instanceList[i] = NULL;
        }
    }
    return count;
}

zNPCInstance* zNPCMgr::GetInstance(en_npctyp type, S32 index)
{
    return (zNPCInstance*)((U8*)instanceList[type] + index * g_creationData[type].instanceSize);
}

zNPCBase* zNPCMgr::GetData(en_npctyp type, S32 index)
{
    return (zNPCBase*)((U8*)npcPool[type] + index * g_creationData[type].dataSize);
}

xBase* zNPCMgr::CreateDynNPC(const xEntAsset* ent_asset, const xDynAsset* dyn_asset, S32 siz_dynass)
{
    PreCreate();

    U32 size;
    U32 aid_minf = xStrHashCat(ent_asset->modelInfoID, ".MINF");
    void* thing = xSTFindAsset(aid_minf, &size);
    const xModelAssetInfo* modelInfoAsset = (const xModelAssetInfo*)thing;

    xEntAsset* hackiness = (xEntAsset*)ent_asset;
    hackiness->modelInfoID = aid_minf;

    en_npctyp nt = GetBrainID(modelInfoAsset->BrainID, dyn_asset->id);

    S32 prevCount = instanceCount[nt];
    instanceCount[nt]++;
    zNPCInstance* npc = GetInstance(nt, prevCount);
    g_creationData[nt].createInstance(npc, modelInfoAsset, nt, (zNPCAsset*)dyn_asset, siz_dynass);

    PostCreate(npc);
    return npc;
}

S32 zNPCMgr::FindFreeData(zNPCBase** array, en_npctyp type, const xVec3& pos)
{
    S32 count = 0;
    for (S32 i = 0; i < poolCount[type]; i++) {
        zNPCBase* data = GetData(type, i);
        zNPCInstance* inst = data->get_instance();
        if (inst->ShouldHaveData()) {
            F32 dist2 = pos.Distance2(inst->get_last_pos());
            if (inst->get_surrender_dist2() < dist2) {
                array[count] = data;
                count++;
            }
        } else {
            array[count] = data;
            count++;
        }
    }
    return count;
}

void zNPCMgr::CalculateUsefulInfo(xScene*, F32)
{
    gNPCMgrGroupTarget.valid = false;

    if (CURPLAYERS.size() == 2) {
        xVec3 pos0 = *xEntGetPos(CURPLAYERS[0]);
        xVec3 pos1 = *xEntGetPos(CURPLAYERS[1]);
        F32 dist2 = pos0.Distance2(pos1);
        if (dist2 <= xsqr(5.5f)) {
            gNPCMgrGroupTarget.distance2 = dist2;
            gNPCMgrGroupTarget.valid = true;

            gNPCMgrGroupTarget.center.Average(pos0, pos1);
        }
    }
}

bool zNPCMgr::GetFreePoolData(zNPCInstance* inst, S32 freeIndex)
{
    sNPCMgrSortCamPosition = globals.cam->mat.pos;
    const xVec3& centerPos = globals.cam->mat.pos;

    S32 freeCount = -1;
    zNPCBase** freeArray = NULL;
    for (S32 i = 0; i < instanceCount[inst->get_type()]; i++) {
        F32 update_dist = inst->get_update_dist2();
        F32 dist = centerPos.Distance2(inst->get_last_pos());
        if (inst->ShouldHaveData() && dist < update_dist) {
            if (!inst->get_data()) {
                if (!freeArray) {
                    freeArray = pushTempArray<zNPCBase*>(instanceCount[inst->get_type()]);
                    freeCount = FindFreeData(freeArray, (en_npctyp)inst->get_type(), centerPos);

                    qsort(freeArray, freeCount, sizeof(zNPCBase*), dataFurthestFirstSort);
                }

                if (freeIndex < freeCount) {
                    inst->set_data(freeArray[freeIndex]);

                    if (inst->ShouldHaveData() && inst->get_flags().activated) {
                        inst->get_data()->activate();
                    } else {
                        inst->get_data()->deactivate();
                    }
                } else {
                    if (freeArray) {
                        xMEMPOPTEMP(freeArray);
                    }
                    return false;
                }
            }

            zNPCBase* data = inst->get_data();
        }
    }
    if (freeArray) {
        xMEMPOPTEMP(freeArray);
    }
    return true;
}

void zNPCMgr::SceneTimestep(xScene* xscn, F32 dt)
{
    zNPCPerception::ResetCompleteUpdateCount();

    zNPCOneLinerSystemPreUpdate(dt);

    S32 playerSize = CURPLAYERS.size();
    for (S32 i = 0; i < playerSize; i++) {
        CURPLAYERS[i]->NPCAttackerReset();
    }

    zNPCMgr_SurroundedReset();

    CalculateUsefulInfo(xscn, dt);

    zNPCIncidentalUpdate(dt);

    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* npcinst = GetInstance(type, i);
            zNPCBase* data = npcinst->get_data();
            if (data && npcinst->get_flags().activated && npcinst->ShouldHaveData()) {
                data->preupdate(dt);
            }
        }
    }

    gzNPCDrillerMgr.SceneTimestep(dt);

    sNPCMgrSortCamPosition = globals.cam->mat.pos;
    const xVec3& centerPos = globals.cam->mat.pos;

    bool NPCInUpdateRange = false;

    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        S32 freeIndex = 0;
        S32 freeCount = -1;
        zNPCBase** freeArray = NULL;
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* inst = GetInstance(type, i);

            F32 update_dist = inst->get_update_dist2();
            F32 dist = centerPos.Distance2(inst->get_last_pos());

            if (inst->ShouldHaveData() && dist < update_dist) {
                if (!inst->get_data()) {
                    if (!freeArray) {
                        freeArray = pushTempArray<zNPCBase*>(instanceCount[type]);
                        freeCount = FindFreeData(freeArray, type, centerPos);

                        qsort(freeArray, freeCount, sizeof(zNPCBase*), dataFurthestFirstSort);
                    }

                    if (freeIndex < freeCount) {
                        inst->set_data(freeArray[freeIndex]);

                        if (inst->ShouldHaveData() && inst->get_flags().activated) {
                            inst->get_data()->activate();
                        } else {
                            inst->get_data()->deactivate();
                        }

                        freeIndex++;
                    }
                }
            }
        }
        if (freeArray) {
            xMEMPOPTEMP(freeArray);
        }
    }

    if (gNotSentPoolCreatedEvent) {
        gNotSentPoolCreatedEvent = false;

        zEntEventAll(NULL, 0, eEventNPCPoolCreated);
    }

    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* inst = GetInstance(type, i);

            F32 update_dist = inst->get_update_dist2();
            F32 dist = centerPos.Distance2(inst->get_last_pos());

            if (inst->ShouldHaveData() && dist < update_dist) {
                zNPCBase* data = inst->get_data();
                if (data && inst->ShouldHaveData() && inst->get_flags().activated) {
                    data->timestep(xscn, dt);
                    if (globals.cam->mat.pos.Distance2(inst->get_last_pos()) > inst->get_update_dist2()) {
                        data->PastUpdateDistCleanup();
                    } else {
                        NPCInUpdateRange = true;
                    }
                }
            }
        }
    }

    if (NPCInUpdateRange) {
        npcOutOfRangeTimer = 0.0f;
    } else {
        npcOutOfRangeTimer += dt;
        if (npcOutOfRangeTimer > ONE_LINER_NO_ENEMIES_TIME) {
            zOneLinerSystemPlay(NULL, (zOneLinerTypes)0x36);
            npcOutOfRangeTimer -= ONE_LINER_NO_ENEMIES_TIME;
        }
    }

    zNPCMgr_SurroundedUpdate(dt);

    zNPCOneLinerSystemPostUpdate(dt);
}

U8 zNPCMgr::IsThisScientistInDanger(zNPCCommon* npc, en_npctyp type)
{
    xVec3* pos = xEntGetPos(npc);
    for (S32 i = 0; i < instanceCount[type]; i++) {
        zNPCInstance* inst = GetInstance(type, i);
        zNPCCommon* data = (zNPCCommon*)inst->get_data();
        if (data && inst && xEntIsEnabled(data) && data->alive()) {
            xEnt* target = data->perception.GetPriorityTarget();
            if (target && target == npc && pos->Distance2(*xEntGetPos(data)) <= xsqr(6.0f)) {
                return 1;
            }
        }
    }
    return 0;
}

bool zNPCMgr::IsThisScientistInDanger(zNPCCommon* npc)
{
    if (IsThisScientistInDanger(npc, NPC_TYPE_HUMANOID)) {
        return true;
    }

    if (IsThisScientistInDanger(npc, NPC_TYPE_DRILLER)) {
        return true;
    }

    if (IsThisScientistInDanger(npc, NPC_TYPE_SHOOTER)) {
        return true;
    }

    if (IsThisScientistInDanger(npc, NPC_TYPE_BOMBER)) {
        return true;
    }

    if (IsThisScientistInDanger(npc, NPC_TYPE_ENFORCER)) {
        return true;
    }

    return IsThisScientistInDanger(npc, NPC_TYPE_ROBOTTANK);
}

void zNPCMgr::PlayerDefeated(zCommonPlayer* player)
{
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* npcinst = GetInstance(type, i);
            zNPCCommon* data = (zNPCCommon*)npcinst->get_data();
            if (data) {
                data->perception.PlayerDefeated(player);
            }
        }
    }
}

void zNPCMgr::NPCProjectileCollisionOnAll()
{
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* npcinst = GetInstance(type, i);
            zNPCBase* data = npcinst->get_data();
            if (data && npcinst->get_flags().activated && npcinst->ShouldHaveData()) {
                data->ProjectileCollisionOn();
            }
        }
    }
}

void zNPCMgr::NPCProjectileCollisionOffAll()
{
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* npcinst = GetInstance(type, i);
            zNPCBase* data = npcinst->get_data();
            if (data && npcinst->get_flags().activated && npcinst->ShouldHaveData()) {
                data->ProjectileCollisionOff();
            }
        }
    }
}

void zNPCMgr_SurroundedReset()
{
    gSurroundedByTotal = 0;
}

void zNPCMgr_SurroundedAdd(zNPCCommon* npc, xVec3* pos)
{
    gSurroundedBy[gSurroundedByTotal].npc = npc;
    gSurroundedBy[gSurroundedByTotal].moveToPos = *pos;
    gSurroundedByTotal++;

    npc->surroundedValid = false;
}

void zNPCMgr_SurroundedUpdate(F32)
{
    for (S32 a = 0; a < gSurroundedByTotal; a++) {
        zSurroundedBy* npcA = &gSurroundedBy[a];
        for (S32 b = 0; b < gSurroundedByTotal; b++) {
            if (a != b) {
                zSurroundedBy* npcB = &gSurroundedBy[b];

                xVec3 vec;
                vec.Sub(npcB->moveToPos, npcA->moveToPos);
                F32 dist2 = vec.length2();

                if (dist2 <= xsqr(4.0f)) {
                    F32 dist, distHalf = 0.5f;
                    if (dist2 > 0.0f) {
                        dist = vec.normalize();
                        distHalf = 0.5f * dist;
                    } else {
                        vec.assign(1.0f, 0.0f, 0.0f);
                    }

                    xVec3 midPoint = npcA->moveToPos;

                    v3maddto(midPoint., vec., distHalf);
                    npcA->moveToPos = midPoint;
                    v3msubto(npcA->moveToPos., vec., 2.0f);
                    npcB->moveToPos = midPoint;
                    v3maddto(npcB->moveToPos., vec., 2.0f);
                }
            }
        }
    }

    for (S32 i = 0; i < gSurroundedByTotal; i++) {
        gSurroundedBy[i].npc->surroundedMoveTo = gSurroundedBy[i].moveToPos;
        gSurroundedBy[i].npc->surroundedValid = true;
    }
}

void zNPCIncidentalReset()
{
    for (S32 i = 0; i < k_MAX_INCIDENTALS; i++) {
        gNPCIncidental[i].state = ezINCIDENTALSTATE_Waiting;
        gNPCIncidental[i].waitTime = 30.0f * (i + 1);
        gNPCIncidental[i].lastTestedIdx = 0;
    }
}

static void zNPCIncidentalAddPossibleFromType(en_npctyp npcType, zNPCCommon** possibleActor, S32* totalPossible)
{
    S32 instanceCount = zNPCMgrSelf()->GetInstanceCount(npcType);
    for (S32 idx = 0; idx < instanceCount; idx++) {
        zNPCInstance* inst = zNPCMgrSelf()->GetInstance(npcType, idx);
        zNPCCommon* data = (zNPCCommon*)inst->get_data();
        if (data && inst->ShouldHaveData() && inst->get_flags().activated) {
            zCombat* combat = data->get_combat();
            if (combat && combat->currentHitPoints >= combat->maximumHitPoints / 2 && data->CanBeInterruptedForIncidental()) {
                possibleActor[(*totalPossible)++] = data;
            }
        }
    }
}

void zNPCIncidentalUpdate(F32 dt)
{
    zNPCMgrIncidental* incidental = gNPCIncidental;
    for (S32 idx = 0; idx < k_MAX_INCIDENTALS; idx++) {
        switch (incidental->state) {
        case ezINCIDENTALSTATE_Waiting:
            incidental->waitTime -= dt;
            if (incidental->waitTime <= 0.0f) {
                incidental->state = ezINCIDENTALSTATE_Testing;
            }
            break;
        case ezINCIDENTALSTATE_Testing:
        {
            zNPCCommon* possibleActor[k_POSSIBLE_ACTOR_MAX];
            S32 totalPossible = 0;

            zNPCIncidentalAddPossibleFromType(NPC_TYPE_HUMANOID, possibleActor, &totalPossible);
            zNPCIncidentalAddPossibleFromType(NPC_TYPE_DRILLER, possibleActor, &totalPossible);

            if (totalPossible > 1) {
                incidental->lastTestedIdx++;
                if (incidental->lastTestedIdx >= totalPossible) {
                    incidental->lastTestedIdx = 0;
                }

                F32 closestDist2 = xsqr(1000.0f);
                S32 closestIdx = -1;
                xVec3* pos = xEntGetPos(possibleActor[incidental->lastTestedIdx]);
                for (S32 i = 0; i < totalPossible; i++) {
                    if (i != incidental->lastTestedIdx) {
                        F32 dist2 = xEntGetPos(possibleActor[i])->Distance2(*pos);
                        if (dist2 <= closestDist2) {
                            closestDist2 = dist2;
                            closestIdx = i;
                        }
                    }
                }

                if (closestIdx >= 0 && closestDist2 <= xsqr(4.0f)) {
                    zNPCMelee* actorA = (zNPCMelee*)possibleActor[closestIdx];
                    zNPCMelee* actorB = (zNPCMelee*)possibleActor[incidental->lastTestedIdx];

                    actorA->SetIncidentalPartner(actorB);
                    actorB->SetIncidentalPartner(actorA);
                    actorA->SetIncidentalActionTimer(5.0f);
                    actorB->SetIncidentalActionTimer(5.0f);
                    actorA->manager.setBehavior((behavior*)actorA->incidentalMoveToState);
                    actorB->manager.setBehavior((behavior*)actorB->incidentalMoveToState);
                }
            } else {
                incidental->state = ezINCIDENTALSTATE_Completed;
            }
            break;
        }
        case ezINCIDENTALSTATE_InProgress:
            break;
        case ezINCIDENTALSTATE_Completed:
            incidental->waitTime = xrand_RandomFloatRange(30.0f, 60.0f);
            incidental->state = ezINCIDENTALSTATE_Waiting;
            break;
        }

        incidental++;
    }
}

S32 zNPCMgr_OrdTest_npcid(const void* vkey, void* vitem)
{
    S32 rc = 0;
    U32 key = (U32)vkey;
    zNPCInstance* item = (zNPCInstance*)vitem;

    if (key < item->id) {
        rc = -1;
    } else if (key > item->id) {
        rc = 1;
    } else {
        rc = 0;
    }

    return rc;
}

S32 zNPCMgr_OrdComp_npcid(void* vkey, void* vitem)
{
    S32 rc = 0;
    zNPCInstance* key = (zNPCInstance*)vkey;
    zNPCInstance* item = (zNPCInstance*)vitem;

    if (key->id < item->id) rc = -1;
    else if (key->id > item->id) rc = 1;
    else rc = 0;

    return rc;
}
