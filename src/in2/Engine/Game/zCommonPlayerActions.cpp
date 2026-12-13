#include "xCommon.h"
#include "zCommonPlayerActions.h"

#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "zCombo.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zNPCMgr.h"
#include "zOneLinerSystem.h"
#include "zScene.h"
#include "zUI.h"
#include "zUICustomHUD.h"

namespace
{

enum eHudPlayerStateEvent
{
    // GUESSED NAMES
    eHudPlayerStateEvent_Active,
    eHudPlayerStateEvent_Follow,
    eHudPlayerStateEvent_Stunned
};

void zPlayerDefeatedChangeUIHUDIconMRIEvent(eHudPlayerStateEvent event);
void zPlayerDefeatedChangeUIHUDIconFROEvent(eHudPlayerStateEvent event);

void zPlayerDefeatedChangeUIHUDIcon(S32 brainID, eHudPlayerStateEvent event, bool otherPlayer)
{
    if (globals.enableHUD && pUICustomHUDManager->IsHUDOn()) {
        if (otherPlayer) {
            if (brainID == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
                zPlayerDefeatedChangeUIHUDIconFROEvent(event);
            } else {
                zPlayerDefeatedChangeUIHUDIconMRIEvent(event);
            }
        } else {
            if (brainID == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
                zPlayerDefeatedChangeUIHUDIconMRIEvent(event);
            } else {
                zPlayerDefeatedChangeUIHUDIconFROEvent(event);
            }
        }
    }
}

void zPlayerDefeatedChangeUIHUDIconMRIEvent(eHudPlayerStateEvent event)
{
    switch (event) {
    case eHudPlayerStateEvent_Active:
        zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIActive);
        if (!CURPLAYERS[1]->Get_defeated()) {
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDRecoveryMRI);
        }
        break;
    case eHudPlayerStateEvent_Follow:
        zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIFollow);
        zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDRecoveryMRI);
        break;
    case eHudPlayerStateEvent_Stunned:
        zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIStunned);
        break;
    }
}

void zPlayerDefeatedChangeUIHUDIconFROEvent(eHudPlayerStateEvent event)
{
    switch (event) {
    case eHudPlayerStateEvent_Active:
        zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROActive);
        if (!CURPLAYERS[0]->Get_defeated()) {
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDRecoveryFRO);
        }
        break;
    case eHudPlayerStateEvent_Follow:
        zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROFollow);
        zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDRecoveryFRO);
        break;
    case eHudPlayerStateEvent_Stunned:
        zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROStunned);
        break;
    }
}

} // namespace

void zCommonPlayerActionsNormalTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* fromState, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    manager->AddTransitionsTo(ezCommonPlayerActions_Idle, table, fromState, priority, blend, flags | AnimTransition_Default, userFlags);
    manager->AddTransitionsTo(ezCommonPlayerActions_Walk, table, fromState, priority, blend, flags | AnimTransition_Default, userFlags);
    manager->AddTransitionsTo(ezCommonPlayerActions_Run, table, fromState, priority, blend, flags | AnimTransition_Default, userFlags);
    manager->AddTransitionsTo(ezCommonPlayerActions_Slip, table, fromState, priority + 100, blend, flags | AnimTransition_Default, userFlags);
}

U32 zCommonPlayerAction::LandCheck(xAnimTransition*, xAnimSingle*)
{
    if (player->GetJump() && !player->GetJump()->State())
        return 0;
    return player->Get_floor_collision() && !player->Get_floor_is_npc();
}

U32 zCommonPlayerAction::FallCheck(xAnimTransition*, xAnimSingle*)
{
    return (!player->Get_floor_collision() || player->Get_floor_is_npc()) && player->GetFallingTime() > 0.2f;
}

U32 zCommonPlayerAction::WalkAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->GetJump() && player->GetSpeed() == 1;
}

U32 zCommonPlayerAction::RunAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->GetJump() && player->GetSpeed() == 2 && player->GetSurfSlickRatio() == 0.0f;
}

void zPlayerIdle::Reset()
{
    xAnimPlaySetState(player->model->Anim->Single, xAnimTableGetState(player->model->Anim->Table, "Idle01"));
    manager->SetCurrentAction(this);
}

void zPlayerIdle::AddStates(xAnimTable* table)
{
    NewStateMany(table, "Idle01", 2, AnimState_EndTranToSelf, 0x2000800, 1.0f, NULL, NULL, 0.0f, NULL, anIdleBeforeHandler12);
    NewState(table, "Idle03", AnimState_EndTransition, 0x2000800, 1.0f, NULL, NULL, 0.0f, NULL, anIdleBeforeHandler3);
    NewState(table, "Idle04", AnimState_EndTransition, 0x2000800, 1.0f, NULL, NULL, 0.0f, NULL, anIdleBeforeHandler4);
    NewState(table, "IdlePlayerHitF01", AnimState_EndTransition, 0x2000800);
    NewState(table, "IdlePlayerHitB01", AnimState_EndTransition, 0x2000800);
    NewState(table, "IdleAILook", AnimState_EndTransition, 0x2000800);
    NewState(table, "IdleAILook2", AnimState_EndTransition, 0x2000800);
}

void zPlayerIdle::Begin()
{
    IdleCB(NULL, NULL);
}

void zPlayerIdle::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Idle01", anIdleNormalCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Idle02", anIdleEnemyCheck, priority, blend, flags, userFlags);
}

void zPlayerIdle::AddRunningLandTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "Idle01", anIdleNormalCheck, 900, 0.08f, 0, 0);
}

void zPlayerIdle::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "Idle01", "Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle02", "Idle02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);

    xAnimTableNewTransition(table, "Idle01", "Idle03", anInactiveCheck, anInactiveIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle02", "Idle04", anInactiveCheck, anInactiveIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle02", "Idle01", anIdleNormalCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle01", "Idle02", anIdleEnemyCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle03", "Idle01", NULL, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle04", "Idle02", NULL, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);

    xAnimTableNewTransition(table, "Idle#", "IdlePlayerHitF01", anFrontPlayerHitCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1010, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle#", "IdlePlayerHitB01", anBackPlayerHitCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1010, 0, 0.15f);
    xAnimTableNewTransition(table, "IdlePlayerHit*", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "IdlePlayerHit*", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);

    xAnimTableNewTransition(table, "Idle01", "IdleAILook", anAIInactiveCheck, anInactiveIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1005, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle02", "IdleAILook", anAIInactiveCheck, anInactiveIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1005, 0, 0.15f);
    xAnimTableNewTransition(table, "IdleAILook", "Idle01", NULL, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zPlayerIdle::AddTransitionsTo(zPlayerActionManager* manager, xAnimTable* table, const char* state)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Nuke, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Fall, table, state);
}

void zPlayerIdle::AddActionTransitions(xAnimTable* table)
{
    AddTransitionsTo(manager, table, GetTransitionString());
}

U32 zPlayerIdle::InactiveIdleCB(xAnimTransition* tran, xAnimSingle* anim)
{
    return IdleCB(tran, anim);
}

U32 zPlayerIdle::IdleCB(xAnimTransition*, xAnimSingle*)
{
    if (player->currentHitType == zCommonPlayer::eHitType_FrontPlayerHit ||
        player->currentHitType == zCommonPlayer::eHitType_BackPlayerHit) {
        player->currentHitType = zCommonPlayer::eHitType_None;
    }

    player->extraIdleTimer = 0.0f;
    return 0;
}

U32 zPlayerIdle::FrontPlayerHitCheck(xAnimTransition*, xAnimSingle*)
{
    return player->currentHitType == zCommonPlayer::eHitType_FrontPlayerHit;
}

U32 zPlayerIdle::BackPlayerHitCheck(xAnimTransition*, xAnimSingle*)
{
    return player->currentHitType == zCommonPlayer::eHitType_BackPlayerHit;
}

U32 zPlayerIdle::IdleAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->GetJump() && player->GetSpeed() == 0;
}

U32 zPlayerIdle::IdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return (IdleAnyCheck(tran, anim) && !player->Get_nearEnemy()) &&
           ((!player->Get_stopping() || player->GetRunTimer() <= player->GetMinimumRunTime()) ||
            player->GetMinimumRunTime() < 0.0f);
}

U32 zPlayerIdle::IdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return (IdleAnyCheck(tran, anim) && player->Get_nearEnemy()) &&
           ((!player->Get_stopping() || player->GetRunTimer() <= player->GetMinimumRunTime()) ||
            player->GetMinimumRunTime() < 0.0f);
}

U32 zPlayerIdle::InactiveCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->IsBadlyHurt() && player->extraIdleTimer >= xglobals->sceneCur->parameters->extraIdleDelay;
}

U32 zPlayerIdle::AIInactiveCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (player->IsHumanControlled()) {
        return 0;
    }

    if (xrand_RandomChoice(2)) {
        return 0;
    }

    return InactiveCheck(tran, anim);
}

void zPlayerIdle::IdleBeforeHandler12(xAnimPlay*, xAnimState* state)
{
    if (state->MultiFile) {
        U32 ID = player->IsBadlyHurt() ? HASH_HURT : HASH_NORMAL;
        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if (state->MultiFile->Files[i].ID == ID) {
                state->Data = state->MultiFile->Files[i].File;
                return;
            }
        }
    }
}

void zPlayerIdle::IdleBeforeHandler3(xAnimPlay* play, xAnimState* state)
{
    IdleBeforeHandler(play, state, globals.sceneCur->parameters->idle03Extras, globals.sceneCur->parameters->idle03ExtraCount);
}

void zPlayerIdle::IdleBeforeHandler4(xAnimPlay* play, xAnimState* state)
{
    IdleBeforeHandler(play, state, globals.sceneCur->parameters->idle04Extras, globals.sceneCur->parameters->idle04ExtraCount);
}

void zPlayerIdle::IdleBeforeHandler(xAnimPlay*, xAnimState* state, xAnimFile** extras, U32 extraCount)
{
    xAnimFile* idles[32];
    U32 idleCount = 0;

    for (U32 i = 0; i < extraCount; i++)
        idles[idleCount++] = extras[i];

    if (idleCount == 0 && state->MultiFile) {
        for (U32 i = 0; i < state->MultiFile->Count; i++)
            idles[idleCount++] = state->MultiFile->Files[i].File;
    }

    if (idleCount)
        state->Data = idles[xrand_RandomInt32() % idleCount];
}

void zPlayerSkidStop::AddStates(xAnimTable* table)
{
    NewStateMany(table, "SkidStop01", 2, AnimState_EndTransition, 0x809, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zPlayerSkidStop::AddActionTransitions(xAnimTable* table)
{
    manager->AddTransitionsTo(ezCommonPlayerActions_Idle, table, GetTransitionString(), 1000, 0.15f, AnimTransition_Default, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Nuke, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());
}

void zPlayerSkidStop::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "SkidStop01", anIdleNormalStopCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "SkidStop02", anIdleEnemyStopCheck, priority, blend, flags, userFlags);
}

void zPlayerSkidStop::Begin()
{
    player->EmitDust();
}

U32 zPlayerSkidStop::IdleNormalStopCheck(xAnimTransition*, xAnimSingle*)
{
    return ((player->Get_stopping() && !player->Get_nearEnemy()) && player->GetMinimumRunTime() >= 0.0f) &&
           player->GetRunTimer() > player->GetMinimumRunTime();
}

U32 zPlayerSkidStop::IdleEnemyStopCheck(xAnimTransition*, xAnimSingle*)
{
    return ((player->Get_stopping() && player->Get_nearEnemy()) && player->GetMinimumRunTime() >= 0.0f) &&
           player->GetRunTimer() > player->GetMinimumRunTime();
}

void zPlayerWalk::AddStates(xAnimTable* table)
{
    NewStateMany(table, "Walk01", 2, AnimState_EndLoop, 0x812, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zPlayerWalk::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Idle, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SkidStop, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Fall, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Nuke, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddMovingTransitionsFrom(table, GetTransitionString());

    zPlayerRun* run = (zPlayerRun*)manager->GetAction(ezCommonPlayerActions_Run);
    run->AddWalkNormalTransitionsFrom(table, "Walk01");
    run->AddWalkEnemyTransitionsFrom(table, "Walk02");

    AddStandardTransitionsFrom(table, GetTransitionString());
}

void zPlayerWalk::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Walk01", anWalkNormalCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Walk02", anWalkEnemyCheck, priority, blend, flags, userFlags);
}

void zPlayerWalk::AddRunNormalTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    xAnimTableNewTransition(table, fromStates, "Walk01", anWalkNormalCheck, NULL, AnimTransition_TimeKeep, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
}

void zPlayerWalk::AddRunEnemyTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    xAnimTableNewTransition(table, fromStates, "Walk02", anWalkEnemyCheck, NULL, AnimTransition_TimeKeep, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
}

U32 zPlayerWalk::WalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return WalkAnyCheck(tran, anim);
}

U32 zPlayerWalk::WalkEnemyCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

void zPlayerRun::AddStates(xAnimTable* table)
{
    NewStateMany(table, "Run01", 2, AnimState_EndLoop, 0x1013, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zPlayerRun::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Idle, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SkidStop, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Nuke, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());

    zPlayerJumpStart* jumpStart = (zPlayerJumpStart*)manager->GetAction(ezCommonPlayerActions_Jump);
    jumpStart->AddRunningTransitionsFrom(table, GetTransitionString());

    zPlayerFall* fall = (zPlayerFall*)manager->GetAction(ezCommonPlayerActions_Fall);
    fall->AddRunningTransitionsFrom(table, GetTransitionString());

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddMovingTransitionsFrom(table, GetTransitionString());

    zPlayerWalk* walk = (zPlayerWalk*)manager->GetAction(ezCommonPlayerActions_Walk);
    walk->AddRunNormalTransitionsFrom(table, "Run01");
    walk->AddRunEnemyTransitionsFrom(table, "Run02");

    AddStandardTransitionsFrom(table, GetTransitionString());
}

void zPlayerRun::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Run01", anRunNormalCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Run02", anRunEnemyCheck, priority, blend, flags, userFlags);
}

void zPlayerRun::AddWalkNormalTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    xAnimTableNewTransition(table, fromStates, "Run01", anRunNormalCheck, NULL, AnimTransition_TimeKeep, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
}

void zPlayerRun::AddWalkEnemyTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    xAnimTableNewTransition(table, fromStates, "Run02", anRunEnemyCheck, NULL, AnimTransition_TimeKeep, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
}

U32 zPlayerRun::RunNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return RunAnyCheck(tran, anim);
}

U32 zPlayerRun::RunEnemyCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

void zPlayerSlip::AddStates(xAnimTable* table)
{
    NewState(table, "Slip01", AnimState_EndLoop, 0x802, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zPlayerSlip::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Idle, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Fall, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Nuke, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddMovingTransitionsFrom(table, GetTransitionString());
}

void zPlayerSlip::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1100, 0.15f, 0, 0);
}

void zPlayerSlip::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Slip01", anSlipCheck, priority, blend, flags, userFlags);
}

U32 zPlayerSlip::SlipCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->GetJump() && player->GetSpeed() > 0 && player->GetSurfSlickRatio() != 0.0f;
}

namespace
{
    const char* JUMP_START_DEFAULT_STATE = "JumpStart01";
}

void zPlayerJumpStart::AddStates(xAnimTable* table)
{
    NewStateMany(table, JUMP_START_DEFAULT_STATE, 2, AnimState_EndTransition, 0x1804, 1.0f, NULL, NULL, 0.0f, NULL, NULL);
}

void zPlayerJumpStart::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, JUMP_START_DEFAULT_STATE, anJumpCheck, priority, blend, flags, userFlags);
}

void zPlayerJumpStart::AddActionTransitions(xAnimTable* table)
{
    zPlayerFall* fall = (zPlayerFall*)manager->GetAction(ezCommonPlayerActions_Fall);
    fall->AddMatchedTransitionsFrom(table, "JumpStart{#}");

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Land, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Ledge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddFallTransitionsFrom(table, GetTransitionString());
}

void zPlayerJumpStart::AddRunningTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "JumpStart02", anJumpCheck, 1000, 0.15f, 0, 0);
}

U32 zPlayerJumpStart::JumpCheck(xAnimTransition*, xAnimSingle*)
{
    bool jumping = player->GetJump() != NULL;
    if (!player->IsHumanControlled() && jumping) {
        jumping = false;
    }

    return !jumping && player->JumpCheck() &&
           (player->Get_floor_collision() || (player->GetFallingTime() < 0.2f && !player->Get_floor_is_npc())) &&
           (!player->GetFloorEntity() || player->GetFloorEntity()->baseType != eBaseTypeNPC);
}

void zPlayerJumpStart::Begin()
{
    if (!player->IsCheating() && &player->helper_ai_jump != player->GetJump()) {
        player->SetJump(&player->normal_jump);
    }
}

void zPlayerFall::AddStates(xAnimTable* table)
{
    NewStateMany(table, "Fall01", 2, AnimState_EndTransition, 0x1804, 1.0f, NULL, NULL, 0.0f, NULL, NULL);
    NewStateMany(table, "FallHigh01", 2, AnimState_EndLoop, 0x1804, 1.0f, NULL, NULL, 0.0f, NULL, NULL);
}

void zPlayerFall::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "Fall{#}", "FallHigh@", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
}

void zPlayerFall::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Ledge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddFallTransitionsFrom(table, GetTransitionString());

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Land, table, "Fall#");
    zPlayerLand* land = (zPlayerLand*)manager->GetAction(ezCommonPlayerActions_Land);
    land->AddHighTransitionsFrom(table, "FallHigh#");
}

void zPlayerFall::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1000, 0.1f, 0, 0);
}

void zPlayerFall::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Fall01", anFallCheck, priority, blend, flags, userFlags);
}

void zPlayerFall::AddRunningTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "Fall02", anFallCheck, 1000, 0.1f, 0, 0);
}

void zPlayerFall::AddMatchedTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "Fall~", NULL, 1000, 0.0f, AnimTransition_Default, 0);
}

void zPlayerLand::AddStates(xAnimTable* table)
{
    NewState(table, "Land01", AnimState_EndTransition, 0x80A, 1.0f, NULL, NULL, 0.0f, NULL, anLandBeforeEnter);
    NewState(table, "Land02", AnimState_EndTransition, 0x100B, 1.0f, NULL, NULL, 0.0f, NULL, anLandBeforeEnter);

    NewState(table, "LandHigh01", AnimState_EndTransition, 0x20);
    NewState(table, "LandHigh02", AnimState_EndTransition, 0x20);
}

void zPlayerLand::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "LandHigh01", "LandHigh02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
}

void zPlayerLand::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, "Land01 LandHigh02");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, "Land01 Land02 LandHigh#");

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, "Land01 LandHigh02");
    manager->AddTransitionsTo(ezCommonPlayerActions_Walk, table, "Land02 LandHigh01", 1000, 0.15f, AnimTransition_Default, 0);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, "Land01 LandHigh02");
    manager->AddTransitionsTo(ezCommonPlayerActions_Run, table, "Land02 LandHigh01", 1000, 0.15f, AnimTransition_Default, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Nuke, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());

    manager->AddTransitionsTo(ezCommonPlayerActions_Run, table, "Land# LandHigh02", 1000, 0.15f, AnimTransition_Default, 0);

    zPlayerIdle* idle = (zPlayerIdle*)manager->GetAction(ezCommonPlayerActions_Idle);
    idle->AddRunningLandTransitionsFrom(table, "Land02");

    zPlayerJumpStart* jumpStart = (zPlayerJumpStart*)manager->GetAction(ezCommonPlayerActions_Jump);
    jumpStart->AddRunningTransitionsFrom(table, "Land02");

    zCommonPlayerActionsNormalTransitions(manager, table, "Land# LandHigh02", 1000, 0.0f);
}

void zPlayerLand::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1000, 0.05f, 0, 0);
}

void zPlayerLand::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Land01", anLandWalkCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Land02", anLandRunCheck, priority, blend, flags, userFlags);
}

void zPlayerLand::AddHighTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "LandHigh01", anLandCheck, 1000, 0.0f, 0, 0);
}

void zPlayerLand::Begin()
{
    player->EmitDust();
    player->Clear_noStandFloorEnts();
}

U32 zPlayerLand::LandWalkCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && player->GetSpeed() < 2;
}

U32 zPlayerLand::LandRunCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && player->GetSpeed() >= 2;
}

void zPlayerLand::LandBeforeEnter(xAnimPlay*, xAnimState* state)
{
    if (state->MultiFile) {
        if (!landHint) {
            landHint = IDTAG('D','F','L','T');
        }

        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if (state->MultiFile->Files[i].ID == landHint)
                state->Data = state->MultiFile->Files[i].File;
        }
    }

    landHint = 0;
}

void zPlayerLand::Reset()
{
    landHint = 0;
}

void zPlayerTriggered::AddStates(xAnimTable* table)
{
    triggeredAnims[0] = NewState(table, "Triggered01", AnimState_EndTransition, 0x20);
    triggeredAnims[1] = NewState(table, "Triggered02", AnimState_EndTransition, 0x20);
    triggeredAnims[2] = NewState(table, "Triggered03", AnimState_EndTransition, 0x20);
    triggeredAnims[3] = NewState(table, "Triggered04", AnimState_EndTransition, 0x20);
}

void zPlayerTriggered::AddActionTransitions(xAnimTable* table)
{
    manager->AddTransitionsTo(ezCommonPlayerActions_Idle, table, "Triggered#", 2000, 0.15f, AnimTransition_Default, 0);
}

void zPlayerTriggered::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Triggered01", anTriggeredAnimCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Triggered02", anTriggeredAnimCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Triggered03", anTriggeredAnimCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Triggered04", anTriggeredAnimCheck, priority, blend, flags, userFlags);
}

void zPlayerTriggered::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 200, 0.15f, 0, 0);
}

U32 zPlayerTriggered::TriggeredAnimCheck(xAnimTransition* tran, xAnimSingle*)
{
    return triggeredAnimIndex < numTriggeredAnims && tran->Dest == triggeredAnims[triggeredAnimIndex];
}

void zPlayerTriggered::End()
{
    F32 parms[4] = { triggeredAnimIndex };
    zEntEvent(triggeredAnimSender, player, eEventTriggeredAnimDone, parms);
    triggeredAnimIndex = numTriggeredAnims;
}

void zPlayerTriggered::Reset()
{
    triggeredAnimIndex = numTriggeredAnims;
}

void zPlayerTriggered::TriggerAnim(S32 index, xBase* sender)
{
    triggeredAnimIndex = index;
    triggeredAnimSender = sender;
}

F32 zPlayerDodge_delay = 0.4f;

namespace
{
    xTWEAKABLE F32 CROUCHCOMBODELAY = 0.4f;
    xTWEAKABLE F32 DODGE_BLUR_ALPHA = 0.2f;
    xTWEAKABLE F32 DODGE_BLUR_LIFE = 0.07f;
    xTWEAKABLE F32 DODGE_BLUR_FADE_IN_TIME = 0.1f;
    xTWEAKABLE F32 DODGE_BLUR_FADE_OUT_TIME = 0.1f;

    void InitializeDodgeAttack(zCombatAttack* attack, U32 stateID, U16 dodgeBone, zCombatAttack::hitCallback hitCB)
    {
        attack->state = stateID;
        attack->attackStart = 0.0f;
        attack->attackEnd = 3.0f;
        attack->attackRadius = 1.3f;
        attack->hitBones[0].bone = dodgeBone;
        attack->source = zHS_DODGE_ROLL_LEVEL1;
        attack->damage = 5;

        attack->hitCB = hitCB;
    }
}

void zPlayerDodge::AddStates(xAnimTable* table)
{
    NewState(table, "DodgeLeft01", AnimState_EndTransition, 0x4000026);
    NewState(table, "DodgeRight01", AnimState_EndTransition, 0x4000026);
    NewState(table, "DodgeBack01", AnimState_EndTransition, 0x4000026);
    NewState(table, "DodgeFront01", AnimState_EndTransition, 0x4000026);
}

void zPlayerDodge::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "Dodge*", 1000, 0.15f);
    AddActionTransition(table, "Dodge*", JUMP_START_DEFAULT_STATE, anDodgeJumpCheck, 1000, 0.1f, 0, 0);
    AddActionTransition(table, "Dodge*", "Walk01", anDodgeWalk1Check, 1000, 0.2f, 0, 0);
    AddActionTransition(table, "Dodge*", "Walk02", anDodgeWalk2Check, 1000, 0.2f, 0, 0);
    AddActionTransition(table, "Dodge*", "Run01", anDodgeRun1Check, 1000, 0.2f, 0, 0);
    AddActionTransition(table, "Dodge*", "Run02", anDodgeRun2Check, 1000, 0.2f, 0, 0);
    AddActionTransition(table, "Dodge*", "AttackPunch1L01", anDodgePunchCheck, 1000, 0.1f, 0, 0);
    AddActionTransition(table, "Dodge*", "NukeMove01", anDodgeNukeCheck, 1000, 0.1f, 0, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "Dodge*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, "Dodge*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "Dodge*");
}

void zPlayerDodge::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1100, 0.0f, 0, 0);
}

void zPlayerDodge::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "DodgeFront01", anDodgeFrontCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "DodgeBack01", anDodgeBackCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "DodgeRight01", anDodgeRightCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "DodgeLeft01", anDodgeLeftCheck, priority, blend, flags, userFlags);
}

void zPlayerDodge::AddAttacks(zCombatAttack* attackStates, U16 dodgeBone, zCombatAttack::hitCallback hitCB)
{
    InitializeDodgeAttack(&attackStates[8], HASH_DodgeFront01, dodgeBone, hitCB);
    InitializeDodgeAttack(&attackStates[9], HASH_DodgeBack01, dodgeBone, hitCB);
    InitializeDodgeAttack(&attackStates[10], HASH_DodgeLeft01, dodgeBone, hitCB);
    InitializeDodgeAttack(&attackStates[11], HASH_DodgeRight01, dodgeBone, hitCB);
}

void zPlayerDodge::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    if (dodgeState == DODGE_EXECUTE) {
        frame->drot.angle = dodgeDRot;
        frame->mode |= k_XENT_SET_DROT;

        dodgeState = DODGE_NONE;
    }

    player->DefaultMove(s, dt, frame);
}

U32 zPlayerDodge::DodgeFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return dodgeState == DODGE_START && dodgeDir == DODGE_FRONT;
}

U32 zPlayerDodge::DodgeLeftCheck(xAnimTransition*, xAnimSingle*)
{
    return dodgeState == DODGE_START && dodgeDir == DODGE_LEFT;
}

U32 zPlayerDodge::DodgeBackCheck(xAnimTransition*, xAnimSingle*)
{
    return dodgeState == DODGE_START && dodgeDir == DODGE_BACK;
}

U32 zPlayerDodge::DodgeRightCheck(xAnimTransition*, xAnimSingle*)
{
    return dodgeState == DODGE_START && dodgeDir == DODGE_RIGHT;
}

void zPlayerDodge::Begin()
{
    dodgeState = DODGE_EXECUTE;
    StartDodgeBlur();
    zCombo_Add(0.0f, eComboType_CrouchRoll);

    xAnimState* astate = player->model->Anim->Single->State;
    dodgeTimer = astate->Data->Duration * player->model->Anim->Single->CurrentSpeed;
    zOneLinerSystemPlay(player, (zOneLinerTypes)4);
}

void zPlayerDodge::End()
{
    StopDodgeBlur();
}

void zPlayerDodge::Timestep(F32 dt)
{
    if (dodgeState == DODGE_START) {
        dodgeState = DODGE_NONE;
    }

    if (dodgeTimer > 0.0f) {
        dodgeTimer -= dt;
        if (dodgeTimer < 0.0f) {
            dodgeTimer = 0.0f;
        }
    }

    if (dodgeTimer == 0.0f) {
        F32 x, y, angle, mag;
        player->GetPlayerInput().GetAnalog2(x, y, angle, mag);
        if (mag > 0.5f) {
            xMat4x3* mat = player->GetAbsMat();
            angle -= xatan2(mat->right.z, mat->right.x);
            angle = xClampAngle0_2PI(angle);

            F32 facing = xatan2(player->frame->mat.at.x, player->frame->mat.at.z);
            F32 rel = xClampAngle0_2PI(angle - player->GetFacingAngle());

            dodgeState = DODGE_START;
            if (rel <= M_PI_4 || rel > 7 * M_PI / 4) {
                dodgeDir = DODGE_FRONT;
                dodgeDRot = rel;
            } else if (rel <= 3 * M_PI / 4) {
                dodgeDir = DODGE_LEFT;
                dodgeDRot = rel - M_PI_2;
            } else if (rel <= 5 * M_PI / 4) {
                dodgeDir = DODGE_BACK;
                dodgeDRot = rel - M_PI;
            } else {
                dodgeDir = DODGE_RIGHT;
                dodgeDRot = rel - 3 * M_PI / 2;
            }
        }
    }
}

void zPlayerDodge::Reset()
{
    dodgeBlurring = false;
}

void zPlayerDodge::StartDodgeBlur()
{
    if (DODGE_BLUR_ALPHA <= 0.0f || DODGE_BLUR_LIFE <= 0.0f)
        return;
    if (!player->mblur_active()) {
        if (!player->mblur_activate(0.0f, 0.0f))
            return;
    }

    dodgeBlurring = true;
    player->mblur_set_lifetime(DODGE_BLUR_LIFE, DODGE_BLUR_FADE_IN_TIME);
    player->mblur_set_alpha(DODGE_BLUR_ALPHA, DODGE_BLUR_FADE_IN_TIME);
}

void zPlayerDodge::StopDodgeBlur()
{
    if (dodgeBlurring && player->mblur_active()) {
        player->mblur_set_lifetime(0.0f, DODGE_BLUR_FADE_OUT_TIME);
        player->mblur_set_alpha(0.0f, DODGE_BLUR_FADE_OUT_TIME);
    }

    dodgeBlurring = false;
}

U32 zPlayerDodge::DodgeJumpCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < CROUCHCOMBODELAY) {
        return 0;
    }

    zPlayerJumpStart* jumpStart = (zPlayerJumpStart*)manager->GetAction(ezCommonPlayerActions_Jump);
    return jumpStart->JumpCheck(tran, anim);
}

U32 zPlayerDodge::DodgeWalk1Check(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay) {
        return 0;
    }

    zPlayerWalk* action = (zPlayerWalk*)manager->GetAction(ezCommonPlayerActions_Walk);
    return action->WalkNormalCheck(tran, anim);
}

U32 zPlayerDodge::DodgeWalk2Check(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay) {
        return 0;
    }

    zPlayerWalk* action = (zPlayerWalk*)manager->GetAction(ezCommonPlayerActions_Walk);
    return action->WalkEnemyCheck(tran, anim);
}

U32 zPlayerDodge::DodgeRun1Check(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay) {
        return 0;
    }

    zPlayerRun* action = (zPlayerRun*)manager->GetAction(ezCommonPlayerActions_Run);
    return action->RunNormalCheck(tran, anim);
}

U32 zPlayerDodge::DodgeRun2Check(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay) {
        return 0;
    }

    zPlayerRun* action = (zPlayerRun*)manager->GetAction(ezCommonPlayerActions_Run);
    return action->RunEnemyCheck(tran, anim);
}

U32 zPlayerDodge::DodgePunchCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay) {
        return 0;
    }

    zPlayerPunch* action = (zPlayerPunch*)manager->GetAction(ezCommonPlayerActions_Punch);
    return action->PunchButtonCheck(tran, anim);
}

U32 zPlayerDodge::DodgeNukeCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay) {
        return 0;
    }

    zPlayerNuke* action = (zPlayerNuke*)manager->GetAction(ezCommonPlayerActions_Nuke);
    return action->NukeCheck(tran, anim);
}

void zPlayerLedge::AddStates(xAnimTable* table)
{
    NewState(table, "LedgeGrab01", AnimState_EndTransition, 0x100);
    NewState(table, "LedgeUp01", AnimState_EndTransition, 0x4000120);
    NewState(table, "LedgeLand01", AnimState_EndTransition, 0x20);
}

void zPlayerLedge::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "LedgeGrab01", "LedgeUp01", NULL, anLedgeGrabUpCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1001, 0, 0.1f);
    xAnimTableNewTransition(table, "LedgeUp01", "LedgeLand01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1001, 0, 0.15f);
}

void zPlayerLedge::AddAttacks(zCombatAttack* attackStates, U16 bone, zCombatAttack::hitCallback hitCB)
{
    attackStates[12].state = HASH_LedgeUp01;
    attackStates[12].attackStart = 0.0f;
    attackStates[12].attackEnd = 3.0f;
    attackStates[12].attackRadius = 1.0f;
    attackStates[12].source = zHS_LEDGE_UP;
    attackStates[12].hitBones[0].bone = bone;
    attackStates[12].damage = 5;

    attackStates[12].hitCB = hitCB;
}

void zPlayerLedge::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "Ledge*");

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Nuke, table, GetTransitionString());

    zCommonPlayerActionsNormalTransitions(manager, table, GetTransitionString(), 1000, 0.1f);
}

void zPlayerLedge::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1000, 0.1f, 0, 0);
}

void zPlayerLedge::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "LedgeGrab01", anLedgeGrabCheck, priority, blend, flags, userFlags);
}

U32 zPlayerLedge::LedgeGrabCheck(xAnimTransition*, xAnimSingle*)
{
    return player->ledge.state == zCommonPlayer::LedgeState_Grab;
}

void zPlayerLedge::Begin()
{
    player->SetJump(NULL);
    player->Clear_collisionOn();
    player->Set_gravityDisabled();
    player->frame->vel.assign(0.0f);

    if (!player->ledge.flags.hasGrabbedLedge) {
        zEntEvent(player, eEventFirstLedgeGrab);
    }
}

void zPlayerLedge::End()
{
    player->extraIdleTimer = 0.0f;
    player->ledge.state = zCommonPlayer::LedgeState_None;
    player->Set_collisionOn();
    player->Clear_gravityDisabled();
}

U32 zPlayerLedge::LedgeGrabUpCB(xAnimTransition*, xAnimSingle*)
{
    player->ledge.state = zCommonPlayer::LedgeState_None;
    player->ledge.delay = 1.0f;
    return 0;
}

void zPlayerLedge::Update(F32 dt)
{
    zPlayerAction::Update(dt);
    if (xEntGetAnimFlags(player) & 0x4000000) {
        if (player->model->Anim->Single->Time / player->model->Anim->Single->State->Data->Duration >= 0.85f) {
            player->Set_collisionOn();
            player->Clear_gravityDisabled();
        }
    }
}

void zPlayerHit::AddStates(xAnimTable* table)
{
    NewState(table, "HitFront01", AnimState_EndTransition, 0x10020);
    NewState(table, "HitBack01", AnimState_EndTransition, 0x10020);
}

void zPlayerHit::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "HitBack01", "HitFront01", anHitFrontCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "HitFront01", "HitBack01", anHitBackCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zPlayerHit::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "Hit*", 1000, 0.0f);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, "Hit*");
}

void zPlayerHit::End()
{
    player->currentHitType = zCommonPlayer::eHitType_None;
    player->ResetInvincibilityTimer();
}

void zPlayerHit::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "HitFront01", anHitFrontCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "HitBack01", anHitBackCheck, priority, blend, flags, userFlags);
}

U32 zPlayerHit::HitFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return player->currentHitType == zCommonPlayer::eHitType_FrontGround && !player->IsDead();
}

U32 zPlayerHit::HitBackCheck(xAnimTransition*, xAnimSingle*)
{
    return player->currentHitType == zCommonPlayer::eHitType_BackGround && !player->IsDead();
}

void zPlayerLaunch::AddStates(xAnimTable* table)
{
    NewState(table, "LaunchFront01", AnimState_EndLoop, 0x10020);
    NewState(table, "LaunchBack01", AnimState_EndLoop, 0x10020);
    NewState(table, "LaunchLandFront01", AnimState_EndTransition, 0x10020);
    NewState(table, "LaunchLandBack01", AnimState_EndTransition, 0x10020);
}

void zPlayerLaunch::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "LaunchBack01", "LaunchFront01", anLaunchFrontCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "LaunchFront01", "LaunchBack01", anLaunchBackCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "LaunchFront01", "LaunchLandFront01", anLandCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchBack01", "LaunchLandBack01", anLandCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
}

void zPlayerLaunch::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "LaunchLand*", 1000, 0.0f);

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddLandFrontTransitionsFrom(table, "LaunchFront01");
    defeated->AddLandBackTransitionsFrom(table, "LaunchBack01");
    defeated->AddFallTransitionsFrom(table, "Launch*");
}

void zPlayerLaunch::End()
{
    xVec3Init(&player->frame->vel, 0.0f, 0.0f, 0.0f);

    player->currentHitType = zCommonPlayer::eHitType_None;
    player->ResetInvincibilityTimer();
}

U32 zPlayerLaunch::HitLandCB(xAnimTransition*, xAnimSingle*)
{
    xVec3Init(&player->frame->vel, 0.0f, 0.0f, 0.0f);
    return 0;
}

void zPlayerLaunch::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1100, 0.15f, 0, 0);
}

void zPlayerLaunch::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "LaunchFront01", anLaunchFrontCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "LaunchBack01", anLaunchBackCheck, priority, blend, flags, userFlags);
}

U32 zPlayerLaunch::LaunchFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return player->currentHitType == zCommonPlayer::eHitType_FrontAir;
}

U32 zPlayerLaunch::LaunchBackCheck(xAnimTransition*, xAnimSingle*)
{
    return player->currentHitType == zCommonPlayer::eHitType_BackAir;
}

void zPlayerDefeated::Begin()
{
    player->GetCombat()->currentHitPoints = 0;
    player->ClearCurrentAction();
    zOneLinerSystemPlay(player, (zOneLinerTypes)6);
    player->playStats.timesDefeated++;
    recoverTimer = 0.0f;
    player->Set_defeated(true);

    if (!player->Get_humanPlayer()) {
        player->GetHelperAI().Reset();
    }

    player->Set_walkingOn(false);

    if (xEntGetAnimFlags(player) & 0x80000) {
        switchTimer = 0.0f;
        SwitchPlayers();
    } else {
        switchTimer = 0.25f;
    }

    zPlayerDefeatedChangeUIHUDIcon(player->brain_id, eHudPlayerStateEvent_Stunned, false);
    pUICustomHUDManager->PlayerEnterDefeated();

    if (player->currentHitType == zCommonPlayer::eHitType_FallInGoo) {
        player->Clear_collisionOn();
    }

    zNPCMgr_PlayerDefeated(player);
}

void zPlayerDefeated::AddStates(xAnimTable* table)
{
    NewState(table, "DefeatedBeginStand01", AnimState_EndTransition, 0x20);
    NewState(table, "DefeatedBeginMove01", AnimState_EndTransition, 0x20);
    NewState(table, "DefeatedBeginLandBack01", AnimState_EndTransition, 0x20);
    NewState(table, "DefeatedBeginLandFront01", AnimState_EndTransition, 0x20);
    NewState(table, "DefeatedInfiniteFall01", AnimState_EndLoop, 0xC0020);
    NewState(table, "DefeatedFallHit01", AnimState_EndTransition, 0x40020);
    NewState(table, "DefeatedFallInGoo01", AnimState_EndStop, 0xC0020);
    NewState(table, "DefeatedCycle01", AnimState_EndLoop, 0x40020);
    NewState(table, "DefeatedEnd01", AnimState_EndTransition, 0x20);
}

U32 zPlayerDefeated::FallHitCheck(xAnimTransition*, xAnimSingle*)
{
    return player->IsFloorColliding();
}

U32 zPlayerDefeated::FallHitCB(xAnimTransition*, xAnimSingle*)
{
    player->StartFadeOut();
    return 0;
}

U32 zPlayerDefeated::DeathCheck(xAnimTransition*, xAnimSingle*)
{
    return player->IsDead();
}

U32 zPlayerDefeated::FallToDeathCheck(xAnimTransition*, xAnimSingle*)
{
    return player->currentHitType == zCommonPlayer::eHitType_InfiniteFall;
}

U32 zPlayerDefeated::FallInGooCheck(xAnimTransition*, xAnimSingle*)
{
    return player->currentHitType == zCommonPlayer::eHitType_FallInGoo;
}

U32 zPlayerDefeated::LandDeadCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && player->IsDead();
}

U32 zPlayerDefeated::StandUpCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetCombat()->currentHitPoints >= 20 && canStandUp;
}

U32 zPlayerDefeated::WalkOnCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetCombat()->currentHitPoints >= 20 && !canStandUp && player->TeleportNearOtherPlayer();
}

void zPlayerDefeated::Update(F32 dt)
{
    if (switchTimer > 0.0f) {
        switchTimer -= dt;
        if (switchTimer <= 0.0f) {
            SwitchPlayers();
        }
    }

    if (xEntGetAnimFlags(player) & 0x40000) {
        if (player->GetCombat()->currentHitPoints < 20) {
            recoverTimer += dt;
            if (recoverTimer >= 1.0f) {
                recoverTimer -= 1.0f;
                player->GetCombat()->currentHitPoints++;
            }
        }

        if (player->GetCombat()->currentHitPoints >= 20) {
            xVec3 camToPlayer;
            xVec3Sub(camToPlayer, player->frame->mat.pos, globals.cam->mat.pos);
            F32 dist = camToPlayer.dot(globals.cam->mat.at);

            canStandUp = player->Get_onMesh() && dist < zPlayer::GetEndFadeDistance() && zPlayerIsOnScreen(player->frame->mat.pos) &&
                         player->currentHitType != zCommonPlayer::eHitType_FallInGoo &&
                         player->currentHitType != zCommonPlayer::eHitType_InfiniteFall;
        }
    }

    player->DefaultUpdate(dt, true);

    if (waitingForWalkOn) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            if (CURPLAYERS[i] != player && CURPLAYERS[i]->Get_walkingOn()) {
                return;
            }
        }

        waitingForWalkOn = false;
        SwitchPlayers();
    }
}

void zPlayerDefeated::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "DefeatedBegin*", "DefeatedCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "DefeatedCycle01", "DefeatedEnd01", anStandUpCheck, anEndCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "DefeatedInfiniteFall01", "DefeatedFallHit01", anFallHitCheck, anFallHitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "DefeatedFallHit01", "DefeatedCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    waitingForWalkOn = false;
}

void zPlayerDefeated::SwitchPlayers()
{
    S32 i;

    switchTimer = 0.0f;

    for (i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i] != player && CURPLAYERS[i]->Get_walkingOn()) {
            waitingForWalkOn = true;
            return;
        }
    }

    waitingForWalkOn = false;
    zPlayerDefeatedChangeUIHUDIcon(player->brain_id, eHudPlayerStateEvent_Active, true);
    player->Set_cameraFocus(false);

    for (i = 0; i < CURPLAYERS.size(); i++) {
        if (!CURPLAYERS[i]->Get_defeated()) {
            if (player->Get_humanPlayer() && !CURPLAYERS[i]->Get_humanPlayer()) {
                CURPLAYERS[i]->Set_cameraFocus(true);
                CURPLAYERS[i]->MakeHumanPlayer(player->TakePad(), true);
                player->MakeAIPlayer();
            }

            goto done;
        }
    }

    zSceneBlastDoorReset();

done:
    zPlayerDefeatedChangeUIHUDIcon(player->brain_id, eHudPlayerStateEvent_Stunned, false);
}

U32 zPlayerDefeated::EndCB(xAnimTransition*, xAnimSingle*)
{
    if (player->Get_defeated()) {
        pUICustomHUDManager->PlayerExitDefeated();
    }

    player->Set_defeated(false);

    if (player->Get_humanPlayer()) {
        player->SetHumanController(player->GetPad());
    }

    return 0;
}

void zPlayerDefeated::End()
{
    player->Set_collisionOn();
    player->frame->vel.assign(0.0f);

    if (player->Get_defeated()) {
        pUICustomHUDManager->PlayerExitDefeated();
    }

    player->Set_defeated(false);

    if (!player->Get_FadeIn() && !player->Get_FadeOut() && player->model->Alpha < 1.0f) {
        player->StartFadeInFromCurrentOpacity();
    }

    zOneLinerSystemPlay(player, (zOneLinerTypes)7);
    player->ResetRespawnTimer();
    player->currentHitType = zCommonPlayer::eHitType_None;

    if (player->Get_humanPlayer()) {
        zPlayerDefeatedChangeUIHUDIcon(player->brain_id, eHudPlayerStateEvent_Active, false);
        player->Set_cameraFocus(true);
    } else {
        zPlayerDefeatedChangeUIHUDIcon(player->brain_id, eHudPlayerStateEvent_Follow, false);
    }
}

void zPlayerDefeated::AddActionTransitions(xAnimTable* table)
{
    AddActionTransition(table, "DefeatedCycle01 DefeatedInfiniteFall01 DefeatedFallInGoo01", "Idle01", anWalkOnCheck, 1000, 0.0f, 0, 0);
    zCommonPlayerActionsNormalTransitions(manager, table, "DefeatedEnd01", 1000, 0.15f);
}

void zPlayerDefeated::AddGooTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddGooTransitionsFrom(table, fromStates, 1000, 0.2f, 0, 0);
}

void zPlayerDefeated::AddGooTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "DefeatedFallInGoo01", anFallInGooCheck, priority + 2, blend, flags, userFlags);
}

void zPlayerDefeated::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "DefeatedBeginStand01", anDeathCheck, priority, blend, flags, userFlags);
    AddGooTransitionsFrom(table, fromStates, priority, blend, flags, userFlags);
}

void zPlayerDefeated::AddMovingTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "DefeatedBeginMove01", anDeathCheck, 1000, 0.0f, 0, 0);
    AddGooTransitionsFrom(table, fromStates);
}

void zPlayerDefeated::AddFallTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "DefeatedInfiniteFall01", anFallToDeathCheck, 1002, 0.2f, 0, 0);
    AddGooTransitionsFrom(table, fromStates);
}

void zPlayerDefeated::AddLandFrontTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "DefeatedBeginLandFront01", anLandDeadCheck, 1001, 0.0f, 0, 0);
    AddGooTransitionsFrom(table, fromStates);
}

void zPlayerDefeated::AddLandBackTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "DefeatedBeginLandBack01", anLandDeadCheck, 1001, 0.0f, 0, 0);
    AddGooTransitionsFrom(table, fromStates);
}

void zPlayerCheat::AddStates(xAnimTable* table)
{
    NewState(table, "Cheat01", AnimState_EndLoop, 0x802, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zPlayerCheat::AddActionTransitions(xAnimTable* table)
{
    AddActionTransition(table, "*", "Cheat01", anCheatBeginCheck, 64000, 0.0f, 0, 0);

    AddActionTransition(table, "Cheat01", "Idle01", anCheatEndCheck, 64000, 0.0f, 0, 0);
}

U32 zPlayerCheat::CheatBeginCheck(xAnimTransition*, xAnimSingle*)
{
    return player->IsCheating();
}

U32 zPlayerCheat::CheatEndCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->IsCheating();
}

xTWEAKABLE F32 zPlayerPunchInterruptTime = 0.24f;
xTWEAKABLE F32 zPlayerPunchStartLerp = 0.7f;

void zPlayerPunch::AddStates(xAnimTable* table)
{
    NewState(table, "AttackPunch1L01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch2L01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch3L01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch4L01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch5L01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch6L01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch1R01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch2R01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch3R01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch4R01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch5R01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch6R01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zPlayerPunch::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, GetTransitionString(), 1000, 0.15f);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
}

void zPlayerPunch::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "AttackPunch1L01", "AttackPunch2R01", anPunchFinishCheck, anPunch2CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch1L01", "AttackPunch1R01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch1R01", "AttackPunch2L01", anPunchFinishCheck, anPunch2CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch1R01", "AttackPunch1L01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch2L01", "AttackPunch3R01", anPunchFinishCheck0, anPunch3CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch2L01", "AttackPunch1R01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch2R01", "AttackPunch3L01", anPunchFinishCheck0, anPunch3CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch2R01", "AttackPunch1L01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch3L01", "AttackPunch4R01", anPunchFinishCheck0, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch3L01", "AttackPunch1R01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch3R01", "AttackPunch4L01", anPunchFinishCheck0, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch3R01", "AttackPunch1L01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch4L01", "AttackPunch4R01", anPunchFinishCheck0, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch4L01", "AttackPunch1R01", anPunchNoFinishCheck0, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch4R01", "AttackPunch4L01", anPunchFinishCheck0, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch4R01", "AttackPunch1L01", anPunchNoFinishCheck0, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch2L01", "AttackPunch4R01", anPunchFinishCheck1, anPunch3CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch2R01", "AttackPunch4L01", anPunchFinishCheck1, anPunch3CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch4L01", "AttackPunch5R01", anPunchFinishCheck1, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch4L01", "AttackPunch1R01", anPunchNoFinishCheck1, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch4R01", "AttackPunch5L01", anPunchFinishCheck1, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch4R01", "AttackPunch1L01", anPunchNoFinishCheck1, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch5L01", "AttackPunch5R01", anPunchFinishCheck1, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch5L01", "AttackPunch1R01", anPunchNoFinishCheck1, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch5R01", "AttackPunch5L01", anPunchFinishCheck1, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch5R01", "AttackPunch1L01", anPunchNoFinishCheck1, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch2L01", "AttackPunch5R01", anPunchFinishCheck2, anPunch3CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch2R01", "AttackPunch5L01", anPunchFinishCheck2, anPunch3CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch5L01", "AttackPunch6R01", anPunchFinishCheck2, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch5L01", "AttackPunch1R01", anPunchNoFinishCheck2, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch5R01", "AttackPunch6L01", anPunchFinishCheck2, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch5R01", "AttackPunch1L01", anPunchNoFinishCheck2, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch6L01", "AttackPunch6R01", anPunchFinishCheck2, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch6L01", "AttackPunch1R01", anPunchNoFinishCheck2, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch6R01", "AttackPunch6L01", anPunchFinishCheck2, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch6R01", "AttackPunch1L01", anPunchNoFinishCheck2, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
}

void zPlayerPunch::Begin()
{
    Punch1CB(NULL, NULL);
    player->lastHitNPC = NULL;
}

void zPlayerPunch::End()
{
}

void zPlayerPunch::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "AttackPunch1L01", anPunchButtonCheck, priority, 0.08f, flags, userFlags);
}

U32 zPlayerPunch::PunchButtonCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().pressed.actionMove;
}

U32 zPlayerPunch::PunchNoFinishCheck(xAnimTransition*, xAnimSingle* anim)
{
    if (anim->Time < zPlayerPunchInterruptTime) {
        return 0;
    }
    if (player->finishingMove) {
        return 0;
    }
    return player->GetPlayerInput().pressed.actionMove;
}

U32 zPlayerPunch::PunchInterruptCheck(xAnimTransition*, xAnimSingle* anim)
{
    return anim->Time >= zPlayerPunchInterruptTime;
}

U32 zPlayerPunch::PunchFinishCheck(xAnimTransition*, xAnimSingle* anim)
{
    if (anim->Time < zPlayerPunchInterruptTime) {
        return 0;
    }

    return player->GetPlayerInput().pressed.actionMove && player->finishingMove;
}

U32 zPlayerPunch::PunchFinishCheck0(xAnimTransition* tran, xAnimSingle* anim)
{
    if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee) == ezCommonPlayerUpgradeLevel_Normal) {
        return PunchFinishCheck(tran, anim);
    }
    return 0;
}

U32 zPlayerPunch::PunchNoFinishCheck0(xAnimTransition* tran, xAnimSingle* anim)
{
    if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee) == ezCommonPlayerUpgradeLevel_Normal) {
        return PunchNoFinishCheck(tran, anim);
    }
    return 0;
}

U32 zPlayerPunch::PunchFinishCheck1(xAnimTransition* tran, xAnimSingle* anim)
{
    if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee) == ezCommonPlayerUpgradeLevel_Level1) {
        return PunchFinishCheck(tran, anim);
    }
    return 0;
}

U32 zPlayerPunch::PunchNoFinishCheck1(xAnimTransition* tran, xAnimSingle* anim)
{
    if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee) == ezCommonPlayerUpgradeLevel_Level1) {
        return PunchNoFinishCheck(tran, anim);
    }
    return 0;
}

U32 zPlayerPunch::PunchFinishCheck2(xAnimTransition* tran, xAnimSingle* anim)
{
    if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee) == ezCommonPlayerUpgradeLevel_Level2) {
        return PunchFinishCheck(tran, anim);
    }
    return 0;
}

U32 zPlayerPunch::PunchNoFinishCheck2(xAnimTransition* tran, xAnimSingle* anim)
{
    if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee) == ezCommonPlayerUpgradeLevel_Level2) {
        return PunchNoFinishCheck(tran, anim);
    }
    return 0;
}

U32 zPlayerPunch::Punch1CB(xAnimTransition*, xAnimSingle*)
{
    player->finishingMove = FALSE;
    return 0;
}

U32 zPlayerPunch::Punch2CB(xAnimTransition*, xAnimSingle*)
{
    player->finishingMove = FALSE;
    return 0;
}

U32 zPlayerPunch::Punch3CB(xAnimTransition*, xAnimSingle*)
{
    player->finishingMove = FALSE;
    zOneLinerSystemPlay(player, (zOneLinerTypes)1);
    return 0;
}

U32 zPlayerPunch::Punch4CB(xAnimTransition*, xAnimSingle*)
{
    player->finishingMove = FALSE;
    zOneLinerSystemPlay(player, (zOneLinerTypes)2);
    return 0;
}

void zPlayerPunch::Update(F32 dt)
{
    F32 lerp = 0.0f;
    switch (player->GetSpeed()) {
    case 0:
        lerp = 0.0f;
        break;
    case 1:
    case 2:
        lerp = (2.0f - zPlayerPunchStartLerp) * player->walkLerp + zPlayerPunchStartLerp;
        break;
    default:
        break;
    }

    player->model->Anim->Single->BilinearLerp[0] = lerp;
    player->DefaultUpdate(dt, false);
}

void zPlayerNuke::Begin()
{
    player->Set_Invincibility();
    player->TakeNuke(1);
    zOneLinerSystemPlay(player, (zOneLinerTypes)9);
    zEntEvent(player, eEventSuperMoveStarted);
}

void zPlayerNuke::End()
{
    player->Clear_Invincibility();
    zEntEvent(player, eEventSuperMoveFinished);
}

void zPlayerNuke::AddStates(xAnimTable* table)
{
    NewState(table, "NukeMove01", AnimState_EndTransition, 0x20, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zPlayerNuke::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "NukeMove#", 1000, 0.15f);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, "NukeMove#");
    ((zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated))->AddFallTransitionsFrom(table, "NukeMove#");
}

void zPlayerNuke::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "NukeMove01", anNukeCheck, priority, blend, flags, userFlags);
}

U32 zPlayerNuke::NukeCheck(xAnimTransition*, xAnimSingle*)
{
    if (player->GetNukes() == 0 && !globals.UnlimitedNukes) {
        return 0;
    }
    return player->GetPlayerInput().on.bothTriggers;
}

void zPlayerInteraction::Begin()
{
    player->TurnControlOn(CONTROL_OWNER_INTERACTION);
}

void zPlayerInteraction::End()
{
    player->ClearCurrentAction();
}

U32 zPlayerInteraction::NotInteractingCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->IsInteractioning();
}

U32 zPlayerInteraction::StartCheck(zInteractionType type)
{
    if (!player->IsInteractioning())
        return 0;
    if (type != player->currAction->GetType())
        return 0;
    return player->autoMoveMode == zCommonPlayer::eAutoMoveOff;
}

void zPlayerSwitchLever::AddStates(xAnimTable* table)
{
    NewState(table, "SwitchLeverOff01", AnimState_EndTransition, 0x20020);
    NewState(table, "SwitchLeverOn01", AnimState_EndTransition, 0x20020);
    NewState(table, "SwitchLeverOnLand01", AnimState_EndTransition, 0x20020);
}

void zPlayerSwitchLever::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "SwitchLeverOff01", anTurnOffCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "SwitchLeverOn01", anTurnOnCheck, priority, blend, flags, userFlags);
}

void zPlayerSwitchLever::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "SwitchLeverOn01", "SwitchLeverOnLand01", NULL, anLandCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
}

void zPlayerSwitchLever::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "SwitchLeverOff01 SwitchLeverOnLand01", 1000, 0.15f);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "SwitchLever*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "SwitchLever*");

    AddActionTransition(table, "SwitchLever*", "Idle01", anNotInteractingCheck, 1000, 0.15f, 0, 0);
}

U32 zPlayerSwitchLever::LandCB(xAnimTransition*, xAnimSingle*)
{
    player->Clear_Invincibility();
    return 0;
}

U32 zPlayerSwitchLever::TurnCheck(zSwitchLeverState state)
{
    if (StartCheck(eInteractionTypeSwitchLever)) {
        zSwitchLever* switchLever = (zSwitchLever*)player->currAction;
        return switchLever->GetState() == state;
    }

    return 0;
}

U32 zPlayerSwitchLever::TurnOnCheck(xAnimTransition*, xAnimSingle*)
{
    return TurnCheck(eSwitchLeverOff);
}

U32 zPlayerSwitchLever::TurnOffCheck(xAnimTransition*, xAnimSingle*)
{
    return TurnCheck(eSwitchLeverOn);
}

void zPlayerSwitchLever::Update(F32 dt)
{
    player->DefaultUpdate(dt, false);
    if (player->currAction && !started && player->model->Anim->Single->Time >= switchTime) {
        started = true;
        player->Set_Invincibility();
        player->currAction->Ready();
    }
}

void zPlayerSwitchLever::Begin()
{
    zOneLinerSystemPlay(player, (zOneLinerTypes)0xA);
    zPlayerInteraction::Begin();

    started = false;
    xMat4x3Copy((xMat4x3*)player->model->Mat, (xMat4x3*)player->currAction->GetObject()->model->Mat);
}

void zPlayerSwitchLever::End()
{
    zPlayerInteraction::End();
    player->Clear_Invincibility();
}
