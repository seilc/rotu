#include "xCommon.h"
#include "zNPCBossUnderminerDrill.h"

#include "xAnim.h"
#include "xSpacePartitionTree.h"
#include "xString.h"
#include "zCommonPlayer.h"
#include "zConversation.h"
#include "zEvent.h"
#include "zFXFreezeNPC.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zHitParameters.h"
#include "zMeshPosition.h"
#include "zNPC.h"
#include "zNPCBlurFX.h"
#include "zNPCBossUnderminerUM.h"
#include "zNPCCombat.h"
#include "zNPCDrillMovementDust.h"
#include "zNPCMgr.h"
#include "zNPCMgrpv.h"
#include "zNPCNavigation.h"
#include "zNPCProjectileExplodingGrub.h"
#include "zNPCProjectileGrub.h"
#include "zParticleCustom.h"
#include "zParticleSystemEarthDust.h"
#include "zScene.h"
#include "zShrapnelAsset.h"
#include "zUICustomGenericHUD.h"

#include <cmath>

namespace tweak {
namespace stats {
namespace positions {

static const xVec3 overbot_pos1 = { 0.0f, 8.5f, -25.0f };
static const xVec3 overbot_pos1_back = { 0.0f, 8.5f, -25.0f };
static const xVec3 overbot_pos2 = { 0.0f, 1.5f, -25.0f };
static const xVec3 overbot_pos2_back = { 0.0f, 0.0f, -25.0f };
static const xVec3 overbot_pos3 = { 0.0f, 0.0f, -36.0f };
static const xVec3 arena_pos = { -2.5f, 0.0f, -6.0f };
static const xVec3 center = { 0.0f, 0.0f, 7.0f };

} // namespace positions
} // namespace stats
} // namespace tweak

static zFX::zNPCDrillMovementDust::config sNPCBossUnderminerDrillMovementDirtConfig;
static zFX::zNPCDrillMovementDust::config sNPCBossUnderminerDrillMovementClodsConfig;

xModelInstance* sDamageModelInstances[eDamageCount] = {};
zNPCBossUnderminerDrill* boss;

static xHierarchyBoundInitData sNPCUnderminerDrillCharacterBoundsInternal[8] = {
    { 14, 1.5f, zHT_LEFT },
    { 27, 1.5f, zHT_RIGHT },
    { 38, 2.0f, zHT_LEFT },
    { 39, 2.0f, zHT_RIGHT },
    { 2, 2.0f, zHT_FRONT },
    { 33, 2.0f, zHT_FRONT },
    { 2, 7.0f, zHT_FRONT },
    { -2, 0.0f, 0 },
};

static xHierarchyBoundInitData sNPCUnderminerDrillCharacterBounds[2] = {
    { 2, 1.5f, zHT_FRONT },
    { -2, 0.0f, 0 },
};

static zCombatAttack sUnderminerDrillCombatAttackBasic;

static zNPCCombatInitData sUnderminerDrillCombatInitDataBasic = {
    sNPCUnderminerDrillCharacterBounds, 2.5f, &sUnderminerDrillCombatAttackBasic, 1
};

bool zNPCBossUnderminerDrill::ShouldBeInvincible()
{
    bool invincible = false;

    if (manager.getCurrentBehavior() != &frozenState &&
        !manager.getCurrentBehavior()->inAnimState(xStrHash("UM_SLASH_LOOP"), 0.0f, NULL) &&
        !manager.getCurrentBehavior()->inAnimState(xStrHash("UM_SWING_DIZZY"), 0.0f, NULL) &&
        !manager.getCurrentBehavior()->inAnimState(xStrHash("UM_SWING_STOP"), 0.0f, NULL)) {
        invincible = true;
    }

    return invincible;
}

zNPCCombatInitData* zNPCBossUnderminerDrill::GetCombatData()
{
    return &sUnderminerDrillCombatInitDataBasic;
}

bool zNPCBossUnderminerDrill::CanHelperAITarget()
{
    if (zNPCCommon::CanHelperAITarget()) {
        return !ShouldBeInvincible();
    }

    return false;
}

F32 zNPCBossUnderminerDrill::GetAIHelperHintSafeDistance()
{
    if (manager.getCurrentBehavior() == &frozenState) {
        return 0.0f;
    }

    if (manager.getCurrentBehavior()->inAnimState(xStrHash("UM_SWING_DIZZY"), 0.0f, NULL)) {
        return 0.0f;
    }

    return 7.0f;
}

static bool zNPCBossUnderminerDrillIdleToCommandTest(xEnt*, behavior*, behavior*)
{
    return !boss->stageEnded;
}

void zNPCBossUnderminerDrillIdle::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "UM_IDLE", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_IDLE_ALERT", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_IDLE_NUKE", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_TAUNT_LOOP_01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_TAUNT_LOOP_02", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_TAUNT_LOOP_03", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_JUMP", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_RAM_READY", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_RAM_LOOP", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_RAM_STOP", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_COMMAND_TROOPS", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_MONO_HIT_LIGHT", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_MONO_HIT_HARD", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCBossUnderminerDrillIdle::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState("UM_IDLE", 0.0f, NULL)) {
        setAnimState("UM_IDLE", 0.3f, NULL);
    }

    owner->navigation_behavior->dont_apply_dpos();
    boss->idleNext = 0;
}

void zNPCBossUnderminerDrillIdle::updateBehavior(F32 dt)
{
    owner->navigation_behavior->dont_apply_dpos();

    if (boss->currentStage == eUMBossStageE && xEntIsVisible(owner) && boss->um == NULL) {
        zNPCMgr* mgr = zNPCMgrSelf();
        const char* name = "UM";
        boss->um = (zNPCBossUnderminerUM*)mgr->FindNPC(xStrHash(name))->get_data();
    }

    xMat4x3* mat = xModelGetFrame(boss->model);
    xVec3 pos = mat->pos;
    xVec3 platformPos = boss->platform->frame->mat.pos;
    xVec3 delta;
    delta.Sub(platformPos, boss->platformPos);
    boss->platformPos = platformPos;
    pos.y += delta.y;
    mat->pos = pos;
    xMat4x3Copy(&boss->frame->mat, mat);

    xVec3 toCenter, facing;
    xVec3 center = tweak::stats::positions::center;
    toCenter.Sub(center, owner->frame->mat.pos);
    toCenter.normalize();
    xVec3Copy(&facing, &owner->frame->mat.at);
    F32 angle = boss->get_angle_difference(&facing, &toCenter);
    if (xabs(angle) >= EPSILON) {
        boss->apply_angle_diff(angle, dt, DEG2RAD(240.0f));
    }
}

static bool zNPCBossUnderminerDrillCommandToJumpToArenaTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCBossUnderminerDrillCommand*)current)->done;
}

static bool zNPCBossUnderminerDrillCommandToMissileTest(xEnt*, behavior*, behavior*)
{
    return boss->missileNext;
}

void zNPCBossUnderminerDrillCommand::create_anim_table(xAnimTable*)
{
}

void zNPCBossUnderminerDrillCommand::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState("UM_COMMAND_TROOPS", 0.3f, NULL);
    dialogHandle = boss->SoundPlayDialog(eSoundCommand);
    owner->navigation_behavior->dont_apply_dpos();
    unk55 = false;

    if (boss->currentStage == eUMBossStageC) {
        done = 1;
    } else {
        done = 0;
    }
}

void zNPCBossUnderminerDrillCommand::updateBehavior(F32 dt)
{
    owner->navigation_behavior->dont_apply_dpos();

    U32 animID = boss->model->Anim->Single->State->ID;
    if (animID == xStrHash("UM_COMMAND_TROOPS") && isAnimStateStopped(animID, NULL)) {
        setAnimState("UM_IDLE", 0.3f, NULL);
    }

    xVec3 toCenter, facing;
    xVec3 center = tweak::stats::positions::center;
    toCenter.Sub(center, owner->frame->mat.pos);
    toCenter.normalize();
    xVec3Copy(&facing, &owner->frame->mat.at);
    F32 angle = get_angle_difference(&facing, &toCenter);
    if (xabs(angle) >= EPSILON) {
        apply_angle_diff(angle, dt, DEG2RAD(240.0f));
    }

    xMat4x3* mat = xModelGetFrame(boss->model);
    xVec3 pos = mat->pos;
    xVec3 platformPos = boss->platform->frame->mat.pos;
    xVec3 delta;
    delta.Sub(platformPos, boss->platformPos);
    boss->platformPos = platformPos;
    pos.y += delta.y;
    mat->pos = pos;
    boss->frame->mat.pos = pos;

    if (boss->minionsDead) {
        done = 1;
    }
}

static bool zNPCBossUnderminerDrillTauntToSlashTest(xEnt*, behavior*, behavior*)
{
    return boss->slashNext;
}

static bool zNPCBossUnderminerDrillTauntToRunTest(xEnt*, behavior*, behavior*)
{
    return boss->runNext;
}

static bool zNPCBossUnderminerDrillTauntToSwingTest(xEnt*, behavior*, behavior*)
{
    return boss->swingNext;
}

void zNPCBossUnderminerDrillTaunt::create_anim_table(xAnimTable*)
{
}

void zNPCBossUnderminerDrillTaunt::enterBehavior(const zNPCCommonBehavior*)
{
    tauntIndex = rand() % 3;

    switch (tauntIndex) {
    case 0:
        setAnimState("UM_TAUNT_LOOP_01", 0.3f, NULL);
        break;
    case 1:
        setAnimState("UM_TAUNT_LOOP_02", 0.3f, NULL);
        break;
    case 2:
        setAnimState("UM_TAUNT_LOOP_03", 0.3f, NULL);
        break;
    }

    owner->navigation_behavior->dont_apply_dpos();
    dialogHandle = boss->SoundPlayDialog(eSoundTaunt);
    boss->runNext = 0;
    boss->slashNext = 0;
    boss->unkF96 = 0;
    boss->swingNext = 0;
    boss->tauntNext = 0;
}

void zNPCBossUnderminerDrillTaunt::updateBehavior(F32 dt)
{
    xVec3 toPlayer, facing;
    xVec3 playerPos = xEntGetFrame(CURPLAYERS[boss->targettedPlayer])->pos;
    toPlayer.Sub(playerPos, owner->frame->mat.pos);
    toPlayer.normalize();
    xVec3Copy(&facing, &owner->frame->mat.at);
    F32 angle = get_angle_difference(&facing, &toPlayer);
    if (xabs(angle) >= EPSILON) {
        apply_angle_diff(angle, dt, DEG2RAD(240.0f));
    }

    owner->navigation_behavior->dont_apply_dpos();

    if (!xSndMgrIsPlaying(boss->tauntSound)) {
        boss->goToNextAttack();
    }
}

static bool zNPCBossUnderminerDrillJumpToArenaToRunTest(xEnt*, behavior*, behavior*)
{
    return boss->runNext;
}

static bool zNPCBossUnderminerDrillJumpToArenaToSlashTest(xEnt*, behavior*, behavior*)
{
    return boss->slashNext;
}

static bool zNPCBossUnderminerDrillJumpToArenaToMissileTest(xEnt*, behavior*, behavior*)
{
    return boss->missileNext;
}

void zNPCBossUnderminerDrillJumpToArena::create_anim_table(xAnimTable*)
{
}

void zNPCBossUnderminerDrillJumpToArena::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState("UM_JUMP", 0.3f, NULL);
    owner->model->Anim->Single->CurrentSpeed = 2.0f;
    jumpSound = boss->SoundPlayEffect(eSoundJumpLoop);
    owner->navigation_behavior->dont_apply_dpos();
    boss->runNext = 0;
    target = tweak::stats::positions::arena_pos;
    dir.Sub(target, owner->frame->mat.pos);
    boss->CalcJump(target, 32.0f, 1.0f);
    boss->jumpToArenaNext = 0;
}

void zNPCBossUnderminerDrillJumpToArena::updateBehavior(F32 dt)
{
    U32 animID = boss->model->Anim->Single->State->ID;
    bool hitPlayer0 = false, hitPlayer1 = false;

    if (AttackHit(&hitPlayer0, &hitPlayer1)) {
        if (hitPlayer0) {
            boss->DoDamageAndKnockback(0, false, 24);
        }

        if (hitPlayer1) {
            boss->DoDamageAndKnockback(1, false, 24);
        }

        boss->SoundPlayEffect(eSoundSlashHit);
    }

    S32 landed = boss->EvalJump(dt, 1.0f, false);
    owner->navigation_behavior->dont_apply_dpos();

    if (landed) {
        isAnimStateStopped(animID, NULL);
        getAnimDuration();
        getAnimTime();
        owner->navigation_behavior->reset();
        boss->SoundStop(jumpSound);
        boss->SoundPlayEffect(eSoundJumpStop);
        setAnimState("UM_IDLE", 0.5f, NULL);

        if (boss->currentStage == eUMBossStageA) {
            boss->slashNext = 1;
        } else if (boss->currentStage == eUMBossStageC) {
            boss->missileNext = 1;
        } else {
            boss->runNext = 1;
        }
    } else if (isAnimStateStopped(animID, NULL)) {
        setAnimState("UM_IDLE", 0.5f, NULL);
    }
}

bool zNPCBossUnderminerDrillJumpToArena::AttackHit(bool* hitPlayer0, bool* hitPlayer1)
{
    bool hit = false;

    for (S32 i = 0; i < 2; i++) {
        if (CURPLAYERS[i]->IsDead()) {
            continue;
        }

#if PAL
        if (!CURPLAYERS[i]->CanTakeDamage() || ((zCommonPlayer*)CURPLAYERS[i])->Get_Invincibility()) {
            continue;
        }
#endif

        for (S32 j = 0; j < 5; j++) {
            xHierarchyBoundInitData& bound = sNPCUnderminerDrillCharacterBoundsInternal[j];
            F32 radius = bound.radius;
            xMat4x3* mat = (xMat4x3*)owner->model->Mat;
            xVec3 delta, pos;
            xVec3 offset = (mat + 1)[bound.bone].pos;
            xMat3x3RMulVec(&pos, mat, &offset);
            xVec3Add(&pos, &pos, &mat->pos);

            xVec3 playerPos = *xEntGetPos(CURPLAYERS[i]);
            playerPos.y += 0.5f;
            delta.Sub(playerPos, pos);

            if (delta.dot(delta) < xsqr(radius)) {
                hit = true;

                if (i == 0) {
                    *hitPlayer0 = true;
                } else {
                    *hitPlayer1 = true;
                }
            }
        }
    }

    return hit;
}

static bool zNPCBossUnderminerDrillJumpFromArenaToIdleTest(xEnt*, behavior*, behavior*)
{
    return boss->idleNext;
}

static bool zNPCBossUnderminerDrillJumpFromArenaToMissileTest(xEnt*, behavior*, behavior*)
{
    return boss->missileNext;
}

static bool zNPCBossUnderminerDrillJumpFromArenaToLaserTest(xEnt*, behavior*, behavior*)
{
    return boss->laserNext;
}

void zNPCBossUnderminerDrillJumpFromArena::create_anim_table(xAnimTable*)
{
}

void zNPCBossUnderminerDrillJumpFromArena::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState("UM_JUMP", 0.3f, NULL);
    jumpSound = boss->SoundPlayEffect(eSoundJumpLoop);
    owner->navigation_behavior->dont_apply_dpos();
    boss->idleNext = 0;
    boss->missileNext = 0;
    boss->jumpFromArenaNext = 0;

    zCombat* combat = boss->get_combat();

    if (boss->currentStage == eUMBossStageA) {
        target = tweak::stats::positions::overbot_pos1_back;
    } else if (boss->currentStage == eUMBossStageB) {
        target = tweak::stats::positions::overbot_pos2_back;
    } else {
        target = tweak::stats::positions::overbot_pos3;
    }

    dir.Sub(target, owner->frame->mat.pos);

    F32 height = 32.0f;
    jumpTime = 1.0f;

    if (boss->currentStage == eUMBossStageC && combat->currentHitPoints <= 0) {
        height = 10.0f;
        jumpTime = 5.0f;
        boss->EndCurrentStage();
    }

    boss->CalcJump(target, height, jumpTime);
}

void zNPCBossUnderminerDrillJumpFromArena::updateBehavior(F32 dt)
{
    zCombat* combat = boss->get_combat();
    S32 landed = boss->EvalJump(dt, jumpTime, false);
    owner->navigation_behavior->dont_apply_dpos();

    if (boss->currentStage == eUMBossStageC && combat->currentHitPoints <= 0 && boss->jumpTime > 1.0f) {
        boss->FaceCenter();
    }

    if (boss->currentStage != eUMBossStageF && landed) {
        if (boss->currentStage == eUMBossStageC) {
            boss->currentStage = eUMBossStageF;
        }

        boss->SoundStop(jumpSound);
        boss->SoundPlayEffect(eSoundJumpStop);

        if (boss->currentStage == eUMBossStageB || boss->unkD85) {
            boss->laserNext = 1;
            zEntEvent(boss, eEventBossStageEndedB1);
        } else if (boss->currentStage == eUMBossStageA || boss->currentStage == eUMBossStageB) {
            boss->idleNext = 1;
            boss->stageEnded = true;
            boss->EndCurrentStage();
        }
    }
}

U8 zNPCBossUnderminerDrillFrozenToTauntTest(xEnt*, behavior*, behavior*)
{
    return boss->tauntNext;
}

U8 zNPCBossUnderminerDrillFrozenToSwingTest(xEnt*, behavior*, behavior*)
{
    return boss->swingNext;
}

U8 zNPCBossUnderminerDrillFrozenToRunTest(xEnt*, behavior*, behavior*)
{
    return boss->runNext;
}

U8 zNPCBossUnderminerDrillFrozenToSlashTest(xEnt*, behavior*, behavior*)
{
    return boss->slashNext;
}

void zNPCBossUnderminerDrillFrozen::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "UM_FREEZE_STOP", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCBossUnderminerDrillFrozen::setup()
{
    thawTime = owner->GetThawTime();
    thawShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash("ice_thaw_tank"), NULL);
}

void zNPCBossUnderminerDrillFrozen::enterBehavior(const zNPCCommonBehavior* prev_behavior)
{
    if (prev_behavior != owner->manager.getFrozenDamageBehavior()) {
        state = 0;
        boss->SetReturnToThis(this);
        zFXFreezeNPC::Freeze(owner, 0.0f, 1);
        timer = 0.0f;
        shaking = false;
    }

    owner->shakeModelDisp.assign(0.0f);
    shakeDir = 1.0f;
    boss->unkF80 = 0.0f;
    hitShakeTimer = 0.0f;
    wasHit = false;
    boss->tauntNext = 0;
    boss->swingNext = 0;
    boss->runNext = 0;
}

void zNPCBossUnderminerDrillFrozen::updateBehavior(F32 dt)
{
    timer += dt;
    owner->navigation_behavior->dont_apply_dpos();

    zCombat* combat = owner->get_combat();

    if (boss->damaged) {
        wasHit = true;
        xVec3 velocity;
        velocity = boss->hitDirection.normalize(); // BUG: assigns the length, not the direction

        if (boss->iceShrapnel) {
            boss->iceShrapnel->initCB(boss->iceShrapnel, boss->model, NULL, &velocity, NULL);
        }

        boss->damaged = false;
        hitShakeTimer = 0.5f;

        if (combat->currentHitPoints <= 0) {
            boss->unkD7C = true;
            boss->runNext = 1;
            state = 2;
            setAnimState("UM_FREEZE_STOP", 0.3f, NULL);
            boss->thawing = true;
            owner->StartRumble(ezNPCRT_Small, &owner->frame->mat.pos);
            zFXFreezeNPC::Thaw(owner, 1);
            boss->ShatterBodyIce();
            return;
        }
    }

    if (hitShakeTimer > 0.0f) {
        hitShakeTimer -= dt;
        owner->shakeModelDisp.y += dt * (50.0f * shakeDir);

        if (owner->shakeModelDisp.y <= -0.06f || owner->shakeModelDisp.y >= 0.06f) {
            shakeDir = -shakeDir;
        }

        if (owner->shakeModelDisp.y < -0.06f) {
            owner->shakeModelDisp.y = -0.06f;
        } else if (owner->shakeModelDisp.y > 0.06f) {
            owner->shakeModelDisp.y = 0.06f;
        }
    }

    switch (state) {
    case 0:
        owner->model->Anim->Single->CurrentSpeed = 0.0f;

        if (timer >= 0.75f) {
            SetStateFrozen();
        }

        if (timer >= 1.0f) {
            zFXFreezeNPC::Thaw(owner, 1);
        } else {
            zFXFreezeNPC::Freeze(owner, 1.0f, 1);
        }
        break;
    case 1:
        if (timer >= thawTime) {
            state = 2;
            setAnimState("UM_FREEZE_STOP", 0.3f, NULL);
            boss->thawing = true;
            owner->StartRumble(ezNPCRT_Small, &owner->frame->mat.pos);
            zFXFreezeNPC::Thaw(owner, 1);
            boss->ShatterBodyIce();
        } else {
            owner->model->Anim->Single->CurrentSpeed = 0.0f;

            if (thawTime - timer <= 2.5f && thawShrapnel) {
                thawShrapnel->initCB(thawShrapnel, owner->model, NULL, NULL, NULL);
            }

            if (thawTime - timer <= 2.0f) {
                shaking = true;
                owner->shakeModelDisp.x += dt * (50.0f * shakeDir);

                if (owner->shakeModelDisp.x <= -0.06f || owner->shakeModelDisp.x >= 0.06f) {
                    shakeDir = -shakeDir;
                }

                if (owner->shakeModelDisp.x < -0.06f) {
                    owner->shakeModelDisp.x = -0.06f;
                } else if (owner->shakeModelDisp.x > 0.06f) {
                    owner->shakeModelDisp.x = 0.06f;
                }
            }
        }
        break;
    case 2:
        if (hasAnimEnded(NULL)) {
            state = 3;
            boss->SetReturnToThis(NULL);

            if (wasHit) {
                if (combat->currentHitPoints <= 0) {
                    boss->runNext = 1;
                    boss->unkD7C = true;
                } else {
                    boss->tauntNext = 1;
                    boss->unkD80 = 5;
                }
            } else {
                boss->goToNextAttack();
            }
        }
        break;
    case 3:
        break;
    }
}

void zNPCBossUnderminerDrillFrozen::exitBehavior()
{
    if (state == 3) {
        boss->shakeModelDisp.assign(0.0f);
    }
}

bool zNPCBossUnderminerDrillFrozen::SetStateFrozen()
{
    state = 1;
    owner->StartRumble(ezNPCRT_Large, &owner->frame->mat.pos);
    timer = 0.0f;
    return false;
}

static bool zNPCBossUnderminerDrillMissileToTauntTest(xEnt*, behavior*, behavior*)
{
    if (boss->tauntNext) {
        boss->unkD86 = false;
        return true;
    }

    return false;
}

static bool zNPCBossUnderminerDrillMissileToSlashTest(xEnt*, behavior*, behavior*)
{
    if (boss->slashNext) {
        boss->unkD86 = false;
        return true;
    }

    return false;
}

static bool zNPCBossUnderminerDrillMissileToSwingTest(xEnt*, behavior*, behavior*)
{
    if (boss->swingNext) {
        boss->unkD86 = false;
        return true;
    }

    return false;
}

void zNPCBossUnderminerDrillMissile::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "UM_MISSILE_IDLE", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_MISSILE_READY", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_MISSILE_SHOOT_L", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_MISSILE_SHOOT_R", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_MISSILE_STOP", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCBossUnderminerDrillMissile::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState("UM_IDLE", 0.3f, NULL);
    owner->navigation_behavior->dont_apply_dpos();
    boss->tauntNext = 0;
    boss->jumpToArenaNext = 0;
    boss->missileNext = 0;
    timer = 25.0f;
    boss->targettedPlayer = 0;
    boss->unkD84 = false;
    boss->unkD7C = false;
    boss->unkD80 = 3;
    boss->attackPhase = 1;
    dialogHandle = XSNDMGR_INVALID_SND_HANDLE;
    boss->dialogTimer = 15.0f;
    shotsLeft = 1;
}

void zNPCBossUnderminerDrillMissile::updateBehavior(F32 dt)
{
    U32 animID = boss->model->Anim->Single->State->ID;

    timer -= dt;
    shotTimer -= dt;
    lastDt = dt;
    boss->dialogTimer -= dt;
    boss->unkD86 = false;

    if (boss->attackPhase == 8) {
        xMat4x3Copy(&launchMat, (xMat4x3*)&owner->model->Mat[32]);
        xMat4x3Mul(&launchMat, &launchMat, (xMat4x3*)owner->model->Mat);
        Aim(dt, true);
    } else if (boss->attackPhase == 7) {
        xMat4x3Copy(&launchMat, (xMat4x3*)&owner->model->Mat[19]);
        xMat4x3Mul(&launchMat, &launchMat, (xMat4x3*)owner->model->Mat);
        Aim(dt, false);
    }

    if (boss->dialogTimer < 0.0f) {
        dialogHandle = boss->SoundPlayDialog(eSoundMissile3);
        boss->dialogTimer = 15.0f;
    }

    if (boss->attackPhase == 1) {
        xVec3 toCenter, facing;
        xVec3 center = tweak::stats::positions::center;
        toCenter.Sub(center, owner->frame->mat.pos);
        toCenter.normalize();
        xVec3Copy(&facing, &owner->frame->mat.at);
        F32 angle = get_angle_difference(&facing, &toCenter);
        if (xabs(angle) >= EPSILON) {
            apply_angle_diff(angle, dt, DEG2RAD(240.0f));
        } else {
            setAnimState("UM_MISSILE_READY", 0.3f, NULL);
            boss->attackPhase = 2;
            boss->SoundPlayEffect(eSoundMissileReady);
        }
    }

    if (animID == xStrHash("UM_MISSILE_READY") && isAnimStateStopped(animID, NULL)) {
        shotTimer = 2.0f;
        setAnimState("UM_MISSILE_SHOOT_R", 0.3f, NULL);
        boss->attackPhase = 8;
        boss->SoundPlayEffect(eSoundMissileLock);
        shotsLeft = 1;
    } else if (animID == xStrHash("UM_MISSILE_SHOOT_R") && isAnimStateStopped(animID, NULL)) {
        if (timer <= 0.0f) {
            setAnimState("UM_MISSILE_STOP", 0.3f, NULL);
            boss->SoundPlayEffect(eSoundMissileReady);
        } else {
            shotsLeft--;
            FireProjectile(true);
            shotTimer = 2.0f;

            if (shotsLeft < 1) {
                setAnimState("UM_MISSILE_IDLE", 0.3f, NULL);
            } else {
                setAnimState("UM_MISSILE_SHOOT_R", 0.3f, NULL);
            }
        }
    } else if (animID == xStrHash("UM_MISSILE_SHOOT_L") && isAnimStateStopped(animID, NULL)) {
        if (timer <= 0.0f) {
            setAnimState("UM_MISSILE_STOP", 0.3f, NULL);
            boss->SoundPlayEffect(eSoundMissileReady);
        } else {
            shotsLeft--;
            FireProjectile(false);
            shotTimer = 2.0f;

            if (shotsLeft < 1) {
                setAnimState("UM_MISSILE_IDLE", 0.3f, NULL);
            } else {
                setAnimState("UM_MISSILE_SHOOT_L", 0.3f, NULL);
            }
        }
    } else if (animID == xStrHash("UM_MISSILE_IDLE") && shotTimer < 0.0f) {
        boss->ChangeTargettedPlayer();

        if (boss->attackPhase == 7) {
            boss->attackPhase = 8;
            setAnimState("UM_MISSILE_SHOOT_R", 0.3f, NULL);
            boss->SoundPlayEffect(eSoundMissileLock);
            shotsLeft = 1;
        } else {
            boss->attackPhase = 7;
            setAnimState("UM_MISSILE_SHOOT_L", 0.3f, NULL);
            boss->SoundPlayEffect(eSoundMissileLock);
            shotsLeft = 1;
        }
    } else if (animID == xStrHash("UM_MISSILE_STOP") && isAnimStateStopped(animID, NULL)) {
        if (boss->unkFA1) {
            boss->swingNext = 1;
        } else {
            boss->slashNext = 1;
        }
    }
}

void zNPCBossUnderminerDrillMissile::Aim(F32 dt, bool left)
{
    xMat4x3 mat = launchMat;

    aiming = false;
    boss->unkD86 = true;

    if (left) {
        boss->aimLeft = true;
    } else {
        boss->aimLeft = false;
    }

    boss->VerifyTargettedPlayer();

    xVec3 targetPos = CURPLAYERS[boss->targettedPlayer]->bound.sph.center;
    xVec3 local;
    xMat4x3ToLocal(&local, &mat, &targetPos);

    if (left) {
        local.Negate();
    }

    xVec3 dir;
    dir = local;
    dir.normalize();

    xVec3 axisX = xVec3::m_UnitAxisX;
    const xVec3* from = &axisX;
    const xVec3* to = &dir;
    F32 dot = xVec3Dot(from, to);

    if (dot >= 0.98f) {
        boss->aimRot = g_I3;
    } else {
        xVec3 axis;
        xVec3Cross(&axis, from, to);
        xVec3Normalize(&axis, &axis);

        F32 angle = xacos(dot);
        if (angle > 8.0f * M_PI * dt) {
            angle = 8.0f * M_PI * dt;
        }

        xMat3x3Rot(&boss->aimRot, &axis, angle);
    }

    xMat3x3Mul(&launchMat, &boss->aimRot, &mat);
}

void zNPCBossUnderminerDrillMissile::FireProjectile(bool left)
{
    GrubConfig config;
    memset(&config, 0, sizeof(config));
    config.owner = owner;
    config.damage = 30;
    xVec3Copy(&config.startPos, &launchMat.pos);

    xVec3 dir = launchMat.right;
    if (left) {
        dir.Negate();
    }

    xVec3Copy(&config.dir, &dir);
    config.startPos.AddScale(config.dir, 2.0f);
    zNPCProjectileExplodingGrub::GetSystem()->CreateProjectile(&config);
    owner->StartRumble(ezNPCRT_Small, NULL);
    boss->SoundPlayEffect(eSoundMissileLaunch);
}

static bool zNPCBossUnderminerDrillSlashToTauntTest(xEnt*, behavior*, behavior*)
{
    return boss->tauntNext;
}

static bool zNPCBossUnderminerDrillSlashToRunTest(xEnt*, behavior*, behavior*)
{
    return boss->runNext;
}

static bool zNPCBossUnderminerDrillSlashToSwingTest(xEnt*, behavior*, behavior*)
{
    return boss->swingNext;
}

static bool zNPCBossUnderminerDrillSlashToSpinTest(xEnt*, behavior*, behavior*)
{
    return boss->spinNext;
}

static bool zNPCBossUnderminerDrillSlashToHitReactTest(xEnt*, behavior*, behavior*)
{
    return boss->hitReactNext;
}

void zNPCBossUnderminerDrillSlash::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "UM_SLASH_HIT", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_SLASH_LOOP", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_SLASH_READY", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_SLASH_STOP", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCBossUnderminerDrillSlash::enterBehavior(const zNPCCommonBehavior*)
{
    U32 animID = boss->model->Anim->Single->State->ID;

    if (boss->playerTooClose() && !boss->unkFA0) {
        boss->spinNext = 1;
        return;
    }

    if (boss->currentStage == eUMBossStageA && !boss->unkFA0) {
        boss->attackPhase = 1;

        if (animID != xStrHash("UM_IDLE")) {
            setAnimState("UM_IDLE", 0.3f, NULL);
        }
    } else {
        boss->attackPhase = 2;
        setAnimState("UM_SLASH_READY", 0.3f, NULL);
        boss->SoundPlayEffect(eSoundSlashStart);
    }

    owner->navigation_behavior->dont_apply_dpos();
    boss->runNext = 0;
    boss->unkF96 = 0;
    boss->tauntNext = 0;
    boss->slashNext = 0;
    boss->spinNext = 0;
    boss->targettedPlayer = 1;
    maxSpeed = 4.0f;
    speed = 0.0f;

    if (boss->unkFA0) {
        timer = 3.0f;
        boss->unkFA0 = false;
    } else {
        timer = 10.0f;
    }

    loopSound = XSNDMGR_INVALID_SND_HANDLE;
    boss->unkFC8 = boss->frame->mat.pos;
    boss->unkFD4 = 0.0f;
    boss->unkFD8 = boss->frame->mat.pos;
    boss->unkFE4 = 0.0f;
    boss->unkFA8 = 0.0f;
    boss->unkFAC = 0.0f;
    boss->unkFB0 = 0.0f;
    boss->unkFB4 = 0.0f;
    targetPos = xEntGetFrame(CURPLAYERS[boss->targettedPlayer])->pos;
}

void zNPCBossUnderminerDrillSlash::updateBehavior(F32 dt)
{
    U32 animID = boss->model->Anim->Single->State->ID;
    boss->VerifyTargettedPlayer();

    if (animID == xStrHash("UM_SLASH_HIT") || animID == xStrHash("UM_MONO_HIT_LIGHT") ||
        animID == xStrHash("UM_MONO_HIT_HARD")) {
        if (isAnimStateStopped(animID, NULL)) {
            if (owner->get_combat()->currentHitPoints <= 0) {
                boss->unkD7C = true;
                boss->runNext = 1;
            } else if (boss->damageType == 1) {
                boss->attackPhase = 4;
                setAnimState("UM_SLASH_LOOP", 0.3f, NULL);
                owner->model->Anim->Single->CurrentSpeed = 2.0f;
            }
        }
        return;
    }

    zCombat* combat = owner->get_combat();

    if (boss->damaged) {
        boss->SoundPlayDialog(eSoundIsHit);
        boss->SoundStop(loopSound);

        if (boss->damageType == 1) {
            if (combat->currentHitPoints > 0) {
                if (rand() % 2 == 0) {
                    setAnimState("UM_SLASH_HIT", 0.3f, NULL);
                } else {
                    setAnimState("UM_MONO_HIT_LIGHT", 0.0f, NULL);
                }
            } else if (boss->currentStage == eUMBossStageC) {
                boss->hitReactNext = 1;
                boss->unkD80 = 1;
            } else {
                setAnimState("UM_MONO_HIT_HARD", 0.0f, NULL);
            }
        } else {
            boss->hitReactNext = 1;
            boss->unkD80 = 1;
        }

        boss->damaged = false;
        return;
    }

    timer -= dt;

    bool hitPlayer0 = false, hitPlayer1 = false;

    if (boss->attackPhase != 1) {
        targetPos = xEntGetFrame(CURPLAYERS[boss->targettedPlayer])->pos;
    }

    xVec3 toTarget, facing, dir;
    toTarget.Sub(targetPos, owner->frame->mat.pos);
    toTarget.normalize();
    dir = toTarget;

    if (boss->kneePlayerTooClose()) {
        targetPos = xEntGetFrame(CURPLAYERS[CURPLAYERS[0]->IsDead() ? 0 : 1])->pos;
        toTarget.Sub(owner->frame->mat.pos, targetPos);
        toTarget.normalize();
        dir = toTarget;
    }

    xVec3Copy(&facing, &owner->frame->mat.at);
    F32 angle = get_angle_difference(&facing, &toTarget);
    if (xabs(angle) >= EPSILON) {
        apply_angle_diff(angle, dt, DEG2RAD(240.0f));
    }

    switch (boss->attackPhase) {
    case 1:
        if (xabs(angle) < EPSILON) {
            boss->attackPhase = 2;
            setAnimState("UM_SLASH_READY", 0.3f, NULL);
            boss->SoundPlayEffect(eSoundSlashStart);
        }

        owner->navigation_behavior->dont_apply_dpos();
        break;
    case 2:
        if (AttackHit(&hitPlayer0, &hitPlayer1)) {
            if (hitPlayer0) {
                boss->DoDamageAndKnockback(0, true, 24);
            }

            if (hitPlayer1) {
                boss->DoDamageAndKnockback(1, true, 24);
            }

            boss->SoundPlayEffect(eSoundSlashHit);
            boss->unkD6C = true;
            boss->unkD80 = 1;
        } else if (isAnimStateStopped(animID, NULL)) {
            boss->attackPhase = 4;
            setAnimState("UM_SLASH_LOOP", 0.3f, NULL);
            owner->model->Anim->Single->CurrentSpeed = 2.0f;
        }

        owner->navigation_behavior->dont_apply_dpos();
        break;
    case 3:
        break;
    case 4:
        if (AttackHit(&hitPlayer0, &hitPlayer1)) {
            if (hitPlayer0) {
                boss->DoDamageAndKnockback(0, true, 24);
            }

            if (hitPlayer1) {
                boss->DoDamageAndKnockback(1, true, 24);
            }

            boss->SoundPlayEffect(eSoundSlashHit);
            boss->unkD6C = true;
            boss->unkD80 = 1;
            break;
        }

        if (animID == xStrHash("UM_SLASH_STOP")) {
            if (isAnimStateStopped(animID, NULL)) {
                boss->unkD80 = 1;

                if (boss->unkD6C) {
                    boss->tauntNext = 1;
                } else if (boss->currentStage == eUMBossStageA) {
                    boss->swingNext = 1;
                } else {
                    boss->goToNextAttack();
                }
            } else {
                F32 stopAngle = get_angle_difference(&facing, &toTarget);
                if (xabs(stopAngle) > EPSILON) {
                    apply_angle_diff(stopAngle, dt, DEG2RAD(240.0f));
                }

                F32 decel = -6.0f * dt;
                if (std::fabsf(decel) < speed) {
                    speed += decel;
                } else {
                    speed = 0.0f;
                }

                xVec3 newPos;
                xVec3AddScaled(newPos, owner->frame->mat.pos, dir, speed * dt);
                zMeshPosition meshPos(owner->navigation_behavior->GetMeshPosition());
                F32 minY = newPos.y - 1.0f;
                F32 maxY = newPos.y + 1.0f;

                if (meshPos.UpdatePosition(newPos, &minY, &maxY)) {
                    owner->frame->mat.pos = meshPos.GetPoint();
                } else {
                    speed = 0.0f;
                }
            }

            owner->navigation_behavior->dont_apply_dpos();
            break;
        }

        if (animID == xStrHash("UM_SLASH_LOOP")) {
            zMeshPosition meshPos;
            xMat4x3* mat = (xMat4x3*)boss->model->Mat;

            xVec3 left = *(xVec3*)&boss->model->Mat[11].pos;
            xMat4x3ToWorld(&left, mat, &left);
            left.y = boss->frame->mat.pos.y;
            meshPos = boss->navigation_behavior->GetMeshPosition();

            if (meshPos.UpdatePosition(left, NULL, NULL)) {
                meshPos = boss->navigation_behavior->GetMeshPosition();

                if (meshPos.UpdatePosition(boss->unkFC8, NULL, NULL)) {
                    zFX::zNPCDrillMovementDust::EmitDebris(boss, boss->unkFC8, left, boss->unkFD4, false);
                }
            }

            boss->unkFC8 = left;

            xVec3 right = *(xVec3*)&boss->model->Mat[24].pos;
            xMat4x3ToWorld(&right, mat, &right);
            right.y = boss->frame->mat.pos.y;
            meshPos = boss->navigation_behavior->GetMeshPosition();

            if (meshPos.UpdatePosition(right, NULL, NULL)) {
                meshPos = boss->navigation_behavior->GetMeshPosition();

                if (meshPos.UpdatePosition(boss->unkFD8, NULL, NULL)) {
                    zFX::zNPCDrillMovementDust::EmitDebris(boss, boss->unkFD8, right, boss->unkFE4, false);
                }
            }

            boss->unkFD8 = right;

            xVec3 up = *xEntGetUpDirection(boss);
            zFX::zNPCDrillMovementDust::emit(left, up, boss->unkFA8, g_O3, dt, &sNPCBossUnderminerDrillMovementDirtConfig, 0);
            zFX::zNPCDrillMovementDust::emit(right, up, boss->unkFAC, g_O3, dt, &sNPCBossUnderminerDrillMovementDirtConfig, 0);
            zFX::zNPCDrillMovementDust::emit(left, up, boss->unkFB0, g_O3, dt, &sNPCBossUnderminerDrillMovementClodsConfig, 1);
            zFX::zNPCDrillMovementDust::emit(right, up, boss->unkFB4, g_O3, dt, &sNPCBossUnderminerDrillMovementClodsConfig, 1);
        }

        if (animID == xStrHash("UM_SLASH_READY") && isAnimStateStopped(animID, NULL)) {
            boss->attackPhase = 4;
            setAnimState("UM_SLASH_LOOP", 0.3f, NULL);
            owner->model->Anim->Single->CurrentSpeed = 2.0f;
        }

        if (speed + 6.0f * dt > maxSpeed) {
            speed = maxSpeed;
        } else {
            speed += 6.0f * dt;
        }

        xVec3 newPos;
        xVec3AddScaled(newPos, owner->frame->mat.pos, dir, speed * dt);
        zMeshPosition meshPos(owner->navigation_behavior->GetMeshPosition());
        F32 minY = newPos.y - 1.0f;
        F32 maxY = newPos.y + 1.0f;

        if (!meshPos.UpdatePosition(newPos, &minY, &maxY)) {
            setAnimState("UM_SLASH_STOP", 0.3f, NULL);
            speed = 0.0f;
            boss->SoundStop(loopSound);
            loopSound = XSNDMGR_INVALID_SND_HANDLE;
        } else {
            owner->frame->mat.pos = meshPos.GetPoint();

            if (timer - 0.5f < 0.0f) {
                boss->SoundStop(loopSound);
                setAnimState("UM_SLASH_STOP", 0.3f, NULL);
            }
        }

        owner->navigation_behavior->dont_apply_dpos();
        break;
    }
}

bool zNPCBossUnderminerDrillSlash::AttackHit(bool* hitPlayer0, bool* hitPlayer1)
{
    bool hit = false;

    for (S32 i = 0; i < 2; i++) {
        if (CURPLAYERS[i]->IsDead()) {
            continue;
        }

#if PAL
        if (!CURPLAYERS[i]->CanTakeDamage() || ((zCommonPlayer*)CURPLAYERS[i])->Get_Invincibility()) {
            continue;
        }
#endif

        for (S32 j = 0; j < 5; j++) {
            xHierarchyBoundInitData& bound = sNPCUnderminerDrillCharacterBoundsInternal[j];
            F32 radius = bound.radius;
            xMat4x3* mat = (xMat4x3*)owner->model->Mat;
            xVec3 delta, pos;
            xVec3 offset = (mat + 1)[bound.bone].pos;
            xMat3x3RMulVec(&pos, mat, &offset);
            xVec3Add(&pos, &pos, &mat->pos);

            xVec3 playerPos = *xEntGetPos(CURPLAYERS[i]);
            playerPos.y += 0.5f;
            delta.Sub(playerPos, pos);

            if (delta.dot(delta) < xsqr(radius)) {
                hit = true;

                if (i == 0) {
                    *hitPlayer0 = true;
                } else {
                    *hitPlayer1 = true;
                }
            }
        }
    }

    return hit;
}

static bool zNPCBossUnderminerDrillSwingToTauntTest(xEnt*, behavior*, behavior*)
{
    return boss->tauntNext;
}

static bool zNPCBossUnderminerDrillSwingToRunTest(xEnt*, behavior*, behavior*)
{
    return boss->runNext;
}

static bool zNPCBossUnderminerDrillSwingToSlashTest(xEnt*, behavior*, behavior*)
{
    return boss->slashNext;
}

static bool zNPCBossUnderminerDrillSwingToHitReactTest(xEnt*, behavior*, behavior*)
{
    return boss->hitReactNext;
}

void zNPCBossUnderminerDrillSwing::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "UM_SWING_DIZZY", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_SWING_HIT", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_SWING_LOOP", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_SWING_READY", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "UM_SWING_STOP", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCBossUnderminerDrillSwing::enterBehavior(const zNPCCommonBehavior*)
{
    boss->attackPhase = 2;
    setAnimState("UM_SWING_READY", 0.3f, NULL);
    owner->navigation_behavior->dont_apply_dpos();
    boss->runNext = 0;
    boss->unkF96 = 0;
    boss->tauntNext = 0;
    boss->slashNext = 0;
    boss->swingNext = 0;
    boss->unkD6C = false;
    boss->unkD80 = 5;
    loopSound = XSNDMGR_INVALID_SND_HANDLE;
    maxSpeed = 2.5f;
    speed = 0.0f;
    dir = tweak::stats::positions::center;
    dir.Sub(owner->frame->mat.pos);
    dir.normalize();
    boss->unkFB8 = boss->frame->mat.pos;
    boss->unkFC4 = 0.0f;
    boss->unkFA4 = 0.0f;
    boss->unkFB0 = 0.0f;
}

void zNPCBossUnderminerDrillSwing::updateBehavior(F32 dt)
{
    U32 animID = boss->model->Anim->Single->State->ID;
    zCombat* combat = owner->get_combat();
    boss->VerifyTargettedPlayer();
    stateTimer -= dt;

    if (animID == xStrHash("UM_SWING_HIT") || animID == xStrHash("UM_MONO_HIT_LIGHT") ||
        animID == xStrHash("UM_MONO_HIT_HARD")) {
        if (isAnimStateStopped(animID, NULL)) {
            if (combat->currentHitPoints <= 0) {
                boss->unkD7C = true;
                boss->runNext = 1;
                return;
            }

            setAnimState("UM_SWING_DIZZY", 0.3f, NULL);
            boss->attackPhase = 11;
        }
    } else if (boss->damaged) {
        boss->SoundPlayDialog(eSoundIsHit);
        boss->SoundStop(loopSound);

        if (boss->currentStage == eUMBossStageC && combat->currentHitPoints <= 0) {
            boss->hitReactNext = 1;
            boss->unkD80 = 5;
        } else if (boss->damageType == 1) {
            if (combat->currentHitPoints > 0) {
                if (rand() % 2 == 0) {
                    setAnimState("UM_SWING_HIT", 0.3f, NULL);
                } else {
                    setAnimState("UM_MONO_HIT_LIGHT", 0.0f, NULL);
                }
            } else {
                setAnimState("UM_MONO_HIT_HARD", 0.0f, NULL);
            }
        } else {
            boss->hitReactNext = 1;
            boss->unkD80 = 5;
        }

        boss->damaged = false;
        return;
    }

    bool hitPlayer0 = false, hitPlayer1 = false;
    owner->navigation_behavior->dont_apply_dpos();

    switch (boss->attackPhase) {
    case 2:
        if (isAnimStateStopped(animID, NULL)) {
            boss->attackPhase = 10;
            setAnimState("UM_SWING_LOOP", 0.3f, NULL);
            stateTimer = 10.0f;
        }
        break;
    case 10: {
        if (speed + 6.0f * dt > maxSpeed) {
            speed = maxSpeed;
        } else {
            speed += 6.0f * dt;
        }

        xVec3 newPos;
        xVec3AddScaled(newPos, owner->frame->mat.pos, dir, speed * dt);
        zMeshPosition meshPos(owner->navigation_behavior->GetMeshPosition());
        F32 minY = newPos.y - 1.0f;
        F32 maxY = newPos.y + 1.0f;

        if (!meshPos.UpdatePosition(newPos, &minY, &maxY)) {
            speed = 0.0f;
            setAnimState("UM_SWING_DIZZY", 0.3f, NULL);
            boss->attackPhase = 11;
            stateTimer = 4.0f;
            boss->FaceCenter();
        } else {
            owner->frame->mat.pos = meshPos.GetPoint();

            xVec3 ahead;
            xVec3AddScaled(ahead, owner->frame->mat.pos, dir, 0.25f * speed);

            if (!meshPos.UpdatePosition(ahead, &minY, &maxY)) {
                speed = 0.0f;
                setAnimState("UM_SWING_DIZZY", 0.3f, NULL);
                boss->attackPhase = 11;
                stateTimer = 4.0f;
                boss->FaceCenter();
            }
        }

        owner->navigation_behavior->dont_apply_dpos();

        if (AttackHit(&hitPlayer0, &hitPlayer1)) {
            if (hitPlayer0) {
                boss->DoDamageAndKnockback(0, false, 24);
            }

            if (hitPlayer1) {
                boss->DoDamageAndKnockback(1, false, 24);
            }

            boss->SoundPlayEffect(eSoundSlashHit);
        } else if (stateTimer < 0.0f) {
            setAnimState("UM_SWING_DIZZY", 0.3f, NULL);
            boss->attackPhase = 11;
            stateTimer = 4.0f;
            boss->FaceCenter();
        }
        break;
    }
    case 11:
        if (animID == xStrHash("UM_SWING_DIZZY") && stateTimer < 0.0f) {
            boss->goToNextAttack();
        }
        break;
    }

    xVec3 pos = *xEntGetPos(boss);
    pos.y = boss->frame->mat.pos.y;
    zFX::zNPCDrillMovementDust::EmitDebris(boss, boss->unkFB8, pos, boss->unkFC4, false);
    boss->unkFB8 = pos;

    if (boss->attackPhase == 10) {
        xVec3 up = *xEntGetUpDirection(boss);
        zFX::zNPCDrillMovementDust::emit(pos, up, boss->unkFA4, g_O3, dt, &sNPCBossUnderminerDrillMovementDirtConfig, 0);
        zFX::zNPCDrillMovementDust::emit(pos, up, boss->unkFB0, g_O3, dt, &sNPCBossUnderminerDrillMovementClodsConfig, 1);
    }
}

bool zNPCBossUnderminerDrillSwing::CanBeFrozen()
{
    bool result = false;

    if (inAnimState(xStrHash("UM_SWING_DIZZY"), 0.0f, NULL) || inAnimState(xStrHash("UM_SWING_STOP"), 0.0f, NULL)) {
        result = true;
    }

    return result;
}

bool zNPCBossUnderminerDrillSwing::CanBeTargeted()
{
    bool result = false;

    if (inAnimState(xStrHash("UM_SWING_DIZZY"), 0.0f, NULL) || inAnimState(xStrHash("UM_SWING_STOP"), 0.0f, NULL)) {
        result = true;
    }

    return result;
}

bool zNPCBossUnderminerDrillSwing::AttackHit(bool* hitPlayer0, bool* hitPlayer1)
{
    bool hit = false;

    for (S32 i = 0; i < 2; i++) {
        if (CURPLAYERS[i]->IsDead()) {
            continue;
        }

#if PAL
        if (!CURPLAYERS[i]->CanTakeDamage() || ((zCommonPlayer*)CURPLAYERS[i])->Get_Invincibility()) {
            continue;
        }
#endif

        xHierarchyBoundInitData& bound = sNPCUnderminerDrillCharacterBoundsInternal[6];
        F32 radius = bound.radius;
        xMat4x3* mat = (xMat4x3*)owner->model->Mat;
        xVec3 delta, pos;
        xVec3 offset = (mat + 1)[bound.bone].pos;
        xMat3x3RMulVec(&pos, mat, &offset);
        xVec3Add(&pos, &pos, &mat->pos);
        pos.y = 0.0f;

        xVec3 playerPos = *xEntGetPos(CURPLAYERS[i]);
        playerPos.y += 0.5f;
        delta.Sub(playerPos, pos);

        if (delta.dot(delta) < xsqr(radius)) {
            hit = true;

            if (i == 0) {
                *hitPlayer0 = true;
            } else {
                *hitPlayer1 = true;
            }
        }
    }

    return hit;
}

static bool zNPCBossUnderminerDrillHitReactToRunTest(xEnt*, behavior*, behavior*)
{
    return boss->runNext;
}

static bool zNPCBossUnderminerDrillHitReactToSlashTest(xEnt*, behavior*, behavior*)
{
    return boss->slashNext;
}

static bool zNPCBossUnderminerDrillHitReactToSwingTest(xEnt*, behavior*, behavior*)
{
    return boss->swingNext;
}

static bool zNPCBossUnderminerDrillHitReactToTauntTest(xEnt*, behavior*, behavior*)
{
    return boss->tauntNext;
}

static bool zNPCBossUnderminerDrillHitReactToJumpFromArenaTest(xEnt*, behavior*, behavior*)
{
    return boss->jumpFromArenaNext;
}

void zNPCBossUnderminerDrillHitReact::enterBehavior(const zNPCCommonBehavior*)
{
    zCombat* combat = owner->get_combat();
    owner->navigation_behavior->dont_apply_dpos();
    boss->hitReactNext = 0;
    dialogHandle = XSNDMGR_INVALID_SND_HANDLE;
    timer = 0.0f;

    if (boss->currentStage == eUMBossStageC && combat->currentHitPoints <= 0) {
        boss->unkD7C = true;
        boss->jumpFromArenaNext = 1;
        return;
    }

    switch (boss->damageType) {
    case 0:
        setAnimState("UM_MONO_HIT_HARD", 0.2f, NULL);
        break;
    case 2:
        if (boss->unkD80 == 1) {
            setAnimState("UM_SLASH_HIT", 0.3f, NULL);
        } else {
            setAnimState("UM_MONO_HIT_LIGHT", 0.2f, NULL);
        }
        break;
    case 3:
        if (boss->unkD80 == 1) {
            setAnimState("UM_SLASH_HIT", 0.3f, NULL);
        } else {
            setAnimState("UM_SLASH_HIT", 0.2f, NULL);
        }
        break;
    }
}

void zNPCBossUnderminerDrillHitReact::updateBehavior(F32 dt)
{
    U32 animID = boss->model->Anim->Single->State->ID;
    zCombat* combat = owner->get_combat();

    if (isAnimStateStopped(animID, NULL)) {
        switch (boss->damageType) {
        case 0:
            if (animID == xStrHash("UM_IDLE_NUKE")) {
                if (combat->currentHitPoints <= 0) {
                    boss->unkD7C = true;
                    boss->runNext = 1;
                    return;
                }

                boss->tauntNext = 1;
            } else {
                setAnimState("UM_IDLE_NUKE", 0.3f, NULL);
            }
            break;
        case 2:
            if (combat->currentHitPoints <= 0) {
                boss->unkD7C = true;
                boss->runNext = 1;
                return;
            }

            if (animID == xStrHash("UM_SLASH_HIT")) {
                boss->tauntNext = 1;
            } else if (animID == xStrHash("UM_MONO_HIT_LIGHT")) {
                boss->slashNext = 1;
                boss->unkD6C = true;
                boss->unkFA0 = true;
            }
            break;
        case 3:
            if (animID == xStrHash("UM_SLASH_HIT")) {
                setAnimState("UM_IDLE_ALERT", 0.3f, NULL);
                timer = 1.0f;
            } else if (animID == xStrHash("UM_COMMAND_TROOPS") && !xSndMgrIsPlaying(boss->tauntSound)) {
                if (combat->currentHitPoints <= 0) {
                    boss->unkD7C = true;
                    boss->runNext = 1;
                    return;
                }

                boss->goToNextAttack();
            }
            break;
        }
    }

    if (animID == xStrHash("UM_IDLE_ALERT")) {
        timer -= dt;

        if (timer < 0.0f) {
            setAnimState("UM_COMMAND_TROOPS", 0.0f, NULL);
            dialogHandle = boss->SoundPlayDialog(eSoundTaunt);
        }
    }
}

static bool zNPCBossUnderminerDrillRunToIdleTest(xEnt*, behavior*, behavior*)
{
    if (boss->unkCE0) {
        boss->unkCE0 = false;
        boss->stageEnded = true;
        boss->dirtGenerator->deactivate(NULL);
        return true;
    }

    return false;
}

static bool zNPCBossUnderminerDrillRunToJumpFromArenaTest(xEnt*, behavior*, behavior*)
{
    if (boss->jumpFromArenaNext) {
        boss->runCount = 0;
        return true;
    }

    return false;
}

static bool zNPCBossUnderminerDrillRunToSlashTest(xEnt*, behavior*, behavior*)
{
    if (boss->slashNext) {
        boss->runCount = 0;
        return true;
    }

    return false;
}

static bool zNPCBossUnderminerDrillRunToSwingTest(xEnt*, behavior*, behavior*)
{
    if (boss->swingNext) {
        boss->runCount = 0;
        return true;
    }

    return false;
}

static bool zNPCBossUnderminerDrillRunToTauntTest(xEnt*, behavior*, behavior*)
{
    if (boss->tauntNext) {
        boss->dirtGenerator->deactivate(NULL);
        return true;
    }

    return false;
}

static bool zNPCBossUnderminerDrillRunToMissileTest(xEnt*, behavior*, behavior*)
{
    if (boss->missileNext) {
        boss->dirtGenerator->deactivate(NULL);
        return true;
    }

    return false;
}

void zNPCBossUnderminerDrillRun::create_anim_table(xAnimTable*)
{
}

void zNPCBossUnderminerDrillRun::enterBehavior(const zNPCCommonBehavior*)
{
    boss->runCount++;
    loopSound = XSNDMGR_INVALID_SND_HANDLE;
    owner->navigation_behavior->dont_apply_dpos();
    owner->GetParameter("RunSpeed", &move_speed, 15.0f);
    boss->targettedPlayer = 0;
    boss->VerifyTargettedPlayer();
    target = xEntGetFrame(CURPLAYERS[boss->targettedPlayer])->pos;

    if (boss->unkD7C) {
        if (boss->currentStage == eUMBossStageA) {
            target = tweak::stats::positions::overbot_pos1;
        } else if (boss->currentStage == eUMBossStageB) {
            target = tweak::stats::positions::overbot_pos2;
        } else if (boss->currentStage == eUMBossStageC) {
            target = tweak::stats::positions::overbot_pos3;
        }
    }

    if (boss->unkD84) {
        target = tweak::stats::positions::arena_pos;
    }

    xVec3 dir;
    dir.Sub(target, owner->frame->mat.pos);
    dir.normalize();

    xVec3 facing;
    xVec3Copy(&facing, &owner->frame->mat.at);

    moveDir = dir;
    speed = 0.0f;
    boss->attackPhase = 1;
    setAnimState("UM_RAM_READY", 0.3f, NULL);
    boss->SoundPlayEffect(eSoundRamStart);
    boss->tauntNext = 0;
    boss->unkF96 = 0;
    boss->jumpFromArenaNext = 0;
    boss->slashNext = 0;
    boss->runNext = 0;
    boss->unkFA4 = 0.0f;
    boss->unkFA8 = 0.0f;
    boss->unkFAC = 0.0f;
    boss->unkFB0 = 0.0f;
    boss->unkFB4 = 0.0f;
    boss->unkFB8 = boss->frame->mat.pos;
    boss->unkFC4 = 0.0f;
    boss->unkFC8 = boss->frame->mat.pos;
    boss->unkFD4 = 0.0f;
    boss->unkFD8 = boss->frame->mat.pos;
    boss->unkFE4 = 0.0f;
    boss->unkFB0 = 0.0f;
}

void zNPCBossUnderminerDrillRun::updateBehavior(F32 dt)
{
    U32 animID = boss->model->Anim->Single->State->ID;

    xVec3 toTarget;
    toTarget.Sub(target, owner->frame->mat.pos);

    xVec3 facing;
    xVec3Copy(&facing, &owner->frame->mat.at);

    bool hitPlayer0 = false, hitPlayer1 = false;

    switch (boss->attackPhase) {
    case 1: {
        if (AttackHit(&hitPlayer0, &hitPlayer1)) {
            if (hitPlayer0) {
                boss->DoDamageAndKnockback(0, true, 24);
            }

            if (hitPlayer1) {
                boss->DoDamageAndKnockback(1, true, 24);
            }

            boss->SoundPlayEffect(eSoundSlashHit);

            if (!boss->unkD7C && boss->currentStage != eUMBossStageC) {
                boss->unkD80 = 0;
                boss->unkD6C = true;
            }
        }

        F32 angle = get_angle_difference(&facing, &toTarget);

        if (xabs(angle) < EPSILON) {
            if (isAnimStateStopped(animID, NULL)) {
                boss->attackPhase = 3;
                setAnimState("UM_RAM_LOOP", 0.3f, NULL);
                boss->dirtGenerator->activate(NULL);
                loopSound = boss->SoundPlayEffect(eSoundRamLoop);
            }
        } else {
            apply_angle_diff(angle, dt, turn_speed);
        }

        owner->navigation_behavior->dont_apply_dpos();
        break;
    }
    case 2:
        break;
    case 3: {
        if (animID != xStrHash("UM_RAM_READY")) {
            zFX::zNPCDrillMovementDust::EmitDebris(boss, boss->unkFB8, boss->frame->mat.pos, boss->unkFC4, true);
            boss->unkFB8 = boss->frame->mat.pos;
        }

        xVec3 up = *xEntGetUpDirection(boss);
        xVec3 at = *xEntGetFacingDirection(boss);
        xVec3 pos = *xEntGetPos(boss);

        if (animID == xStrHash("UM_RAM_LOOP")) {
            pos.AddScale(pos, at, 6.0f);
        }

        zFX::zNPCDrillMovementDust::emit(pos, up, boss->unkFA4, g_O3, dt, &sNPCBossUnderminerDrillMovementDirtConfig, 0);
        zFX::zNPCDrillMovementDust::emit(pos, up, boss->unkFB0, g_O3, dt, &sNPCBossUnderminerDrillMovementClodsConfig, 1);

        if (AttackHit(&hitPlayer0, &hitPlayer1)) {
            if (hitPlayer0) {
                boss->DoDamageAndKnockback(0, true, 24);
            }

            if (hitPlayer1) {
                boss->DoDamageAndKnockback(1, true, 24);
            }

            boss->SoundPlayEffect(eSoundSlashHit);

            if (!boss->unkD7C && boss->currentStage != eUMBossStageC) {
                boss->unkD6C = true;
                boss->unkD80 = 0;
            }
        }

        if (animID == xStrHash("UM_RAM_STOP")) {
            if (isAnimStateStopped(animID, NULL)) {
                if (boss->unkD7C) {
                    boss->jumpFromArenaNext = 1;
                } else if (boss->unkD6C && boss->currentStage != eUMBossStageC) {
                    boss->tauntNext = 1;
                    boss->unkD80 = 0;
                } else {
                    boss->unkD80 = 0;

                    if (boss->currentStage == eUMBossStageB && boss->runCount < 2) {
                        boss->runCount++;
                        loopSound = XSNDMGR_INVALID_SND_HANDLE;
                        boss->targettedPlayer = 0;
                        boss->VerifyTargettedPlayer();
                        target = xEntGetFrame(CURPLAYERS[boss->targettedPlayer])->pos;

                        xVec3 dir;
                        dir.Sub(target, owner->frame->mat.pos);
                        dir.normalize();

                        xVec3 newFacing;
                        xVec3Copy(&newFacing, &owner->frame->mat.at);

                        moveDir = dir;
                        speed = 0.0f;
                        boss->attackPhase = 1;
                        setAnimState("UM_RAM_READY", 0.3f, NULL);
                        boss->SoundPlayEffect(eSoundRamStart);
                    } else if (boss->currentStage == eUMBossStageC) {
                        boss->missileNext = 1;
                    } else {
                        boss->goToNextAttack();
                    }
                }
            } else {
                F32 decel = -30.0f * dt;
                if (std::fabsf(decel) < speed) {
                    speed += decel;
                } else {
                    speed = 0.0f;
                }

                xVec3 newPos;
                xVec3AddScaled(newPos, owner->frame->mat.pos, moveDir, speed * dt);
                zMeshPosition meshPos(owner->navigation_behavior->GetMeshPosition());
                F32 minY = newPos.y - 1.0f;
                F32 maxY = newPos.y + 1.0f;

                if (meshPos.UpdatePosition(newPos, &minY, &maxY)) {
                    owner->frame->mat.pos = meshPos.GetPoint();
                } else {
                    speed = 0.0f;
                }
            }

            owner->navigation_behavior->dont_apply_dpos();
            break;
        }

        if (speed + dt * acceleration > move_speed) {
            speed = move_speed;
        } else {
            speed += dt * acceleration;
        }

        xVec3 newPos;
        xVec3AddScaled(newPos, owner->frame->mat.pos, moveDir, speed * dt);
        zMeshPosition meshPos(owner->navigation_behavior->GetMeshPosition());
        F32 minY = newPos.y - 1.0f;
        F32 maxY = newPos.y + 1.0f;

        if (!meshPos.UpdatePosition(newPos, &minY, &maxY)) {
            boss->SoundStop(loopSound);
            boss->dirtGenerator->deactivate(NULL);

            if (!boss->unkD7C) {
                setAnimState("UM_RAM_STOP", 0.3f, NULL);
                boss->SoundPlayEffect(eSoundRamStop);
                speed = 0.0f;
            } else {
                boss->jumpFromArenaNext = 1;
            }
        } else {
            owner->frame->mat.pos = meshPos.GetPoint();

            xVec3 ahead;
            xVec3AddScaled(ahead, owner->frame->mat.pos, moveDir, 0.5f * speed);

            if (!meshPos.UpdatePosition(ahead, &minY, &maxY) && !boss->unkD7C) {
                setAnimState("UM_RAM_STOP", 0.3f, NULL);
                boss->SoundStop(loopSound);
                boss->SoundPlayEffect(eSoundRamStop);
                boss->dirtGenerator->deactivate(NULL);
            }
        }

        owner->navigation_behavior->dont_apply_dpos();
        break;
    }
    }
}

bool zNPCBossUnderminerDrillRun::AttackHit(bool* hitPlayer0, bool* hitPlayer1)
{
    bool hit = false;

    for (S32 i = 0; i < 2; i++) {
        if (CURPLAYERS[i]->IsDead()) {
            continue;
        }

#if PAL
        if (!CURPLAYERS[i]->CanTakeDamage() || ((zCommonPlayer*)CURPLAYERS[i])->Get_Invincibility()) {
            continue;
        }
#endif

        for (S32 j = 0; j < 5; j++) {
            xHierarchyBoundInitData& bound = sNPCUnderminerDrillCharacterBoundsInternal[j];
            F32 radius = bound.radius;
            xMat4x3* mat = (xMat4x3*)owner->model->Mat;
            xVec3 delta, pos;
            xVec3 offset = (mat + 1)[bound.bone].pos;
            xMat3x3RMulVec(&pos, mat, &offset);
            xVec3Add(&pos, &pos, &mat->pos);

            xVec3 playerPos = *xEntGetPos(CURPLAYERS[i]);
            playerPos.y += 0.5f;
            delta.Sub(playerPos, pos);

            if (delta.dot(delta) < xsqr(radius)) {
                hit = true;

                if (i == 0) {
                    *hitPlayer0 = true;
                } else {
                    *hitPlayer1 = true;
                }
            }
        }
    }

    return hit;
}

static bool zNPCBossUnderminerDrillSpinToSlashTest(xEnt*, behavior*, behavior*)
{
    return boss->slashNext;
}

void zNPCBossUnderminerDrillSpin::enterBehavior(const zNPCCommonBehavior*)
{
    angle = 0.0f;
    owner->navigation_behavior->dont_apply_dpos();
    setAnimState("UM_IDLE", 0.3f, NULL);
    boss->tauntNext = 0;
    boss->unkF96 = 0;
    boss->jumpFromArenaNext = 0;
    boss->slashNext = 0;
    boss->runNext = 0;
    boss->spinNext = 0;
    boss->spinDelay = 2.0f;
}

void zNPCBossUnderminerDrillSpin::updateBehavior(F32 dt)
{
    boss->spinDelay -= dt;

    if (boss->spinDelay < 0.0f) {
        F32 delta = DEG2RAD(18.0f);
        angle += delta;

        if (angle > 2.0f * M_PI) {
            boss->slashNext = 1;
            delta -= angle - 2.0f * M_PI;
        }

        apply_angle_diff(delta, dt, turn_speed);

        bool hitPlayer0 = false, hitPlayer1 = false;

        if (AttackHit(&hitPlayer0, &hitPlayer1)) {
            if (hitPlayer0) {
                boss->DoDamageAndKnockback(0, false, 24);
            }

            if (hitPlayer1) {
                boss->DoDamageAndKnockback(1, false, 24);
            }

            boss->SoundPlayEffect(eSoundSlashHit);
        }
    }
}

bool zNPCBossUnderminerDrillSpin::AttackHit(bool* hitPlayer0, bool* hitPlayer1)
{
    bool hit = false;

    for (S32 i = 0; i < 2; i++) {
        if (CURPLAYERS[i]->IsDead()) {
            continue;
        }

#if PAL
        if (!CURPLAYERS[i]->CanTakeDamage() || ((zCommonPlayer*)CURPLAYERS[i])->Get_Invincibility()) {
            continue;
        }
#endif

        for (S32 j = 0; j < 5; j++) {
            xHierarchyBoundInitData& bound = sNPCUnderminerDrillCharacterBoundsInternal[j];
            F32 radius = bound.radius;
            xMat4x3* mat = (xMat4x3*)owner->model->Mat;
            xVec3 delta, pos;
            xVec3 offset = (mat + 1)[bound.bone].pos;
            xMat3x3RMulVec(&pos, mat, &offset);
            xVec3Add(&pos, &pos, &mat->pos);

            xVec3 playerPos = *xEntGetPos(CURPLAYERS[i]);
            playerPos.y += 0.5f;
            delta.Sub(playerPos, pos);

            if (delta.dot(delta) < xsqr(radius)) {
                hit = true;

                if (i == 0) {
                    *hitPlayer0 = true;
                } else {
                    *hitPlayer1 = true;
                }
            }
        }
    }

    return hit;
}

static bool zNPCBossUnderminerDrillLaserToTauntTest(xEnt*, behavior*, behavior*)
{
    return boss->tauntNext;
}

static bool zNPCBossUnderminerDrillLaserToIdleTest(xEnt*, behavior*, behavior*)
{
    return boss->idleNext;
}

static bool zNPCBossUnderminerDrillLaserToJumpToArenaTest(xEnt*, behavior*, behavior*)
{
    return boss->jumpToArenaNext;
}

void zNPCBossUnderminerDrillLaser::enterBehavior(const zNPCCommonBehavior*)
{
    volley = 0;
    setAnimState("UM_IDLE", 0.3f, NULL);
    ResetLaser();
    boss->tauntNext = 0;
    boss->runNext = 0;
    boss->laserNext = 0;
    owner->navigation_behavior->dont_apply_dpos();
    firstVolley = true;
    boss->unkD85 = false;
    boss->unkD80 = 2;
    boss->unkD7C = false;
}

void zNPCBossUnderminerDrillLaser::ResetLaser()
{
    time = 0.0f;
    flare_time = 0.0f;
    emitted = 0.0f;
    end_time = 0.5f + (volley == 2 ? 3.0f : 2.5f);

    if (volley == 0) {
        delayed = true;
        delayTimer = 2.0f;
    } else {
        delayed = false;
    }

    for (S32 i = 0; i < 2; i++) {
        cannons[i].pitch = 0.0f;
        cannons[i].pitch_vel = 0.0f;
        cannons[i].yaw = 0.0f;
        cannons[i].yaw_vel = 0.0f;
    }

    cooldown = 0.5f;
}

void zNPCBossUnderminerDrillLaser::updateBehavior(F32 dt)
{
    boss->VerifyTargettedPlayer();

    xVec3 toCenter, facing;
    xVec3 center = tweak::stats::positions::center;
    toCenter.Sub(center, owner->frame->mat.pos);
    toCenter.normalize();
    xVec3Copy(&facing, &owner->frame->mat.at);
    F32 angle = get_angle_difference(&facing, &toCenter);
    if (xabs(angle) >= EPSILON) {
        apply_angle_diff(angle, dt, DEG2RAD(240.0f));
    }

    owner->navigation_behavior->dont_apply_dpos();

    zNPCBossUnderminerDrill* drill = (zNPCBossUnderminerDrill*)owner;
    drill->UpdateBolts(dt);

    if (delayed) {
        delayTimer -= dt;
        if (delayTimer <= 0.0f) {
            start_firing(dt);
        } else {
            return;
        }
    }

    set_turn_speed(DEG2RAD(90.0f), DEG2RAD(180.0f), DEG2RAD(1.5f), DEG2RAD(3.5f));

    if (drill->bolt.hit_player_timer >= 0.75f) {
        refresh_target();
    }

    AimAtTarget(dt);

    time += dt;
    flare_time -= dt;

    if (time >= end_time + cooldown && flare_time <= 0.0f) {
        ResetLaser();
        volley++;

        if (volley == 3) {
            boss->idleNext = 1;
            boss->stageEnded = true;
            boss->EndCurrentStage();
            return;
        }
    }

    if (time >= 0.5f && time < end_time) {
        EmitBolts(dt);
    }
}

struct flare_data
{
    F32 width;
    F32 height;
    F32 alpha;
    F32 glow;
};

struct flare_curve_node
{
    F32 t;
    flare_data data;
};

void zNPCBossUnderminerDrillLaser::setup()
{
    static const flare_curve_node flare_nodes[2] = {
        { 0.0f, { 3.0f, 0.4f, 1.0f, 0.7f } },
        { 1.0f, { 2.0f, 0.0f, 0.0f, 0.0f } }
    };

    zSceneFindObject(0x7C0F1839);
    cannons[0].ent = (xEnt*)zSceneFindObject(xStrHash("S02_LASER_CANNON_LEFT_01"));
    cannons[1].ent = (xEnt*)zSceneFindObject(xStrHash("S02_LASER_CANNON_RIGHT_01"));
    flare_curve.reset(sizeof(flare_data) / sizeof(F32), flare_nodes, ARRAY_LENGTH(flare_nodes));
}

void zNPCBossUnderminerDrillLaser::reset()
{
    ((zNPCBossUnderminerDrill*)owner)->bolt.laser.reset();
}

void zNPCBossUnderminerDrillLaser::render_extra()
{
    ((zNPCBossUnderminerDrill*)owner)->bolt.laser.render();

    if (flare_time <= 0.0f) {
        return;
    }

    flare_data fd;
    flare_curve.eval_linear(flare_curve.clamp_t(1.0f - flare_time * (1.0f / 0.35f)), (F32*)&fd);
}

void zNPCBossUnderminerDrillLaser::exitBehavior()
{
}

void zNPCBossUnderminerDrillLaser::start_firing(F32 dt)
{
    delayed = false;

    if (firstVolley) {
        boss->targettedPlayer = 0;

        xVec3 toPlayer0 = ((xMat4x3*)cannons[0].ent->model->Mat)->pos;
        toPlayer0 -= xEntGetFrame(CURPLAYERS[0])->pos;
        F32 dist0 = toPlayer0.length2();

        xVec3 toPlayer1 = ((xMat4x3*)cannons[0].ent->model->Mat)->pos;
        toPlayer1 -= xEntGetFrame(CURPLAYERS[1])->pos;

        if (toPlayer1.length2() < dist0) {
            boss->targettedPlayer = 1;
        }
    } else {
        boss->ChangeTargettedPlayer();
    }

    set_turn_speed(DEG2RAD(90.0f), DEG2RAD(180.0f), DEG2RAD(1.5f), DEG2RAD(3.5f));
    refresh_target();
    AimAtTarget(dt);
}

void zNPCBossUnderminerDrillLaser::refresh_target()
{
    if (CURPLAYERS[boss->targettedPlayer]->IsDead()) {
        boss->ChangeTargettedPlayer();
    }

    const xVec3& pos = xEntGetFrame(CURPLAYERS[boss->targettedPlayer])->pos;
    F32 dy = -0.25f + (xEntGetCenter(CURPLAYERS[boss->targettedPlayer])->y - pos.y);
    target = pos;
    target.y += dy;
}

void zNPCBossUnderminerDrillLaser::EmitBolts(F32 dt)
{
    emitted += 2.0f * dt;

    S32 count = (S32)emitted;
    if (count > 0) {
        emitted -= count;
        if (emitted > 1.0f) {
            emitted = 1.0f;
        }

        for (S32 i = 0; i < 2; i++) {
            xMat3x3 mat;
            xVec3 dir;
            xVec3 forward = xVec3::m_UnitAxisZ;
            xVec3 loc = ((xMat4x3*)cannons[i].ent->model->Mat)->pos;
            xModelGetBoneMat(mat, *cannons[i].ent->model, 0);
            xMat3x3RMulVec(&dir, &mat, &forward);
            xVec3 start = loc;
            start.AddScale(dir, 2.0f);
            boss->bolt.laser.emit(start, dir);
        }

        flare_time = 0.35f;
    }
}

void zNPCBossUnderminerDrillLaser::InterpolateRotation(S32 which, F32)
{
    F32 diff = xrmod(cannons[which].yaw_goal - cannons[which].yaw + M_PI) - M_PI;
    xAccelMove(cannons[which].yaw, cannons[which].yaw_vel, cannons[which].yaw_accel, globals.update_dt,
               cannons[which].yaw + diff, cannons[which].yaw_max_vel);
    xAccelMove(cannons[which].pitch, cannons[which].pitch_vel, cannons[which].pitch_accel, globals.update_dt,
               cannons[which].pitch_goal, cannons[which].pitch_max_vel);
    cannons[which].yaw = xrmod(cannons[which].yaw + M_PI) - M_PI;
}

void zNPCBossUnderminerDrillLaser::set_turn_speed(F32 yaw_accel, F32 yaw_max_vel, F32 pitch_accel, F32 pitch_max_vel)
{
    for (S32 i = 0; i < 2; i++) {
        cannons[i].yaw_accel = yaw_accel;
        cannons[i].yaw_max_vel = yaw_max_vel;
        cannons[i].pitch_accel = pitch_accel;
        cannons[i].pitch_max_vel = pitch_max_vel;
    }
}

F32 zNPCBossUnderminerDrillLaser::GetYawToTarget(const xVec3& from, const xVec3& to)
{
    return xatan2(to.x - from.x, to.z - from.z);
}

F32 zNPCBossUnderminerDrillLaser::GetPitchToTarget(const xVec3& from, const xVec3& to)
{
    F32 pitch = -xatan2(to.y - from.y, to.z - from.z);
    if (pitch < 0.0f) {
        pitch += 2.0f * M_PI;
    }
    return pitch;
}

void zNPCBossUnderminerDrillLaser::AimAtTarget(F32 dt)
{
    for (S32 i = 0; i < 2; i++) {
        xVec3 pos = ((xMat4x3*)cannons[i].ent->model->Mat)->pos;
        cannons[i].yaw_goal = GetYawToTarget(pos, target);
        cannons[i].pitch_goal = GetPitchToTarget(pos, target);
        InterpolateRotation(i, dt);

        xMat4x3 mat;
        xMat4x3* modelMat = (xMat4x3*)cannons[i].ent->model->Mat;
        xMat3x3Euler(&mat, cannons[i].yaw, cannons[i].pitch, 0.0f);
        mat.pos = modelMat->pos;
        *modelMat = mat;
    }
}

void zNPCBossUnderminerDrill::UpdateBolts(F32 dt)
{
    bolt.hit_player_timer += dt;

    if (bolt.laser.visible()) {
        bolt.laser.update(dt);
    }
}

namespace tweak {
namespace decal_player {

static const xDecal::curve_node curve[3] = {
    { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f } },
    { 0.1f, { 1.0f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f } },
    { 1.0f, { 0.0f, 0.0f, 0.0f, 0.0f, 0.6f, 0.6f } }
};

} // namespace decal_player

namespace decal_env {

static const xDecal::curve_node curve[3] = {
    { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f } },
    { 0.1f, { 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 1.0f } },
    { 1.0f, { 0.0f, 0.0f, 0.0f, 0.0f, 0.6f, 0.6f } }
};

} // namespace decal_env
} // namespace tweak

void zNPCBossUnderminerDrill::SetupBoltEmitter()
{
    static const xDecalEmitter::curve_node trail_curve[2] = {
        { 0.0f, { 0xFF, 0xFF, 0xFF, 0xFF }, 0.5f },
        { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.0f }
    };

    bolt.laser.init(64, "NPC|boss|bolts|", false);
    bolt.laser.set_texture(HASH_omni_bolt);

    xLaserBoltEmitter::config& cfg = bolt.laser.cfg;
    cfg.flags = xLaserBoltEmitter::FLAG_BRIGHT;
    cfg.radius = 0.4f;
    cfg.length = 10.0f;
    cfg.vel = 100.0f;
    cfg.fade_dist = 70.0f;
    cfg.kill_dist = 80.0f;
    cfg.safe_dist = 1.0f;
    cfg.hit_radius = 0.1f;
    cfg.rand_ang = 0.0f;
    cfg.scar_life = 0.0f;
    cfg.bolt_uv[0].assign(0.0f, 0.0f);
    cfg.bolt_uv[1].assign(1.0f, 1.0f);
    cfg.hit_interval = 1;
    cfg.damage = 8.0f;
    cfg.knockback = 20.0f;
    cfg.knockback_pitch = DEG2RAD(40.0f);
    cfg.blend_src = rwBLENDONE;
    cfg.blend_dst = rwBLENDONE;
    bolt.laser.refresh_config();
    bolt.laser.set_owner(this);

    bolt.trail.init(255, NULL);
    bolt.trail.set_curve(trail_curve, ARRAY_LENGTH(trail_curve));
    bolt.trail.set_texture("omni_beam_flare");
    bolt.trail.set_default_config();
    bolt.trail.cfg.flags = 0;
    bolt.trail.cfg.life_time = 0.55f;
    bolt.trail.cfg.blend_src = rwBLENDSRCALPHA;
    bolt.trail.cfg.blend_dst = rwBLENDONE;
    bolt.trail.refresh_config();
    bolt.trail.add_tweaks("NPC|boss|bolts|trail|");

    bolt.launch_effect[0].type = xLaserBoltEmitter::FX_TYPE_SOUND;
    bolt.launch_effect[0].data.sound = xSndMgrGetSoundGroup(HASH_Omni_bolt_fire);
    bolt.laser.attach_effects(xLaserBoltEmitter::FX_WHEN_LAUNCH, bolt.launch_effect, ARRAY_LENGTH(bolt.launch_effect));

    bolt.head_effect[0].type = xLaserBoltEmitter::FX_TYPE_DECAL_DIST;
    bolt.head_effect[0].orient = xLaserBoltEmitter::FX_ORIENT_PATH;
    bolt.head_effect[0].rate = 2.0f;
    bolt.head_effect[0].data.decal = &bolt.trail;
    bolt.head_effect[1].type = xLaserBoltEmitter::FX_TYPE_SOUND;
    bolt.head_effect[1].data.sound = ISND_INVALID_SND_GROUP_HANDLE;
    bolt.laser.attach_effects(xLaserBoltEmitter::FX_WHEN_HEAD, bolt.head_effect, ARRAY_LENGTH(bolt.head_effect));

    bolt.impact_effect[0].type = xLaserBoltEmitter::FX_TYPE_CALLBACK;
    bolt.impact_effect[0].data.callback.fp = BoltImpactCallback;
    bolt.impact_effect[0].data.callback.context = NULL;
    bolt.impact_effect[1].type = xLaserBoltEmitter::FX_TYPE_SOUND;
    bolt.impact_effect[1].data.sound = xSndMgrGetSoundGroup(HASH_Omni_bolt_impact);
    bolt.laser.attach_effects(xLaserBoltEmitter::FX_WHEN_IMPACT, bolt.impact_effect, ARRAY_LENGTH(bolt.impact_effect));

    bolt.impact_explosion = zExplosion::find_type(HASH_Omnidroid_Bolt_Impact);

    bolt.decal_player_curve.reset(sizeof(xDecal::animix) / sizeof(F32), tweak::decal_player::curve,
                                  ARRAY_LENGTH(tweak::decal_player::curve));
    bolt.decal_player_curve.add_tweaks("NPC|boss|bolts|decal_player|anim|", (const char**)xDecal::animix_labels);
    bolt.decal_env_curve.reset(sizeof(xDecal::animix) / sizeof(F32), tweak::decal_env::curve,
                               ARRAY_LENGTH(tweak::decal_env::curve));
    bolt.decal_env_curve.add_tweaks("NPC|boss|bolts|decal_env|anim|", (const char**)xDecal::animix_labels);

    RefreshBoltDecals();
}

void zNPCBossUnderminerDrill::RefreshBoltDecals()
{
    xDecal::set_default_emit_context(bolt.decal_player);
    bolt.decal_player.owner = IDTAG('O','M','N','1');
    bolt.decal_player.blend_mode = xDecal::BLEND_MODE_BRIGHT;
    bolt.decal_player.curve = &bolt.decal_player_curve;
    bolt.decal_player.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
    bolt.decal_player.hard_max_owned = 4;
    bolt.decal_player.max_owned = 0;
    bolt.decal_player.life = 6.0f;
    bolt.decal_player.accel_aging = 0.0f;
    bolt.decal_player.max_dist = 1.2f;
    bolt.decal_player.size.x = 0.65f;
    bolt.decal_player.size.y = 0.65f;
    bolt.decal_player.texture = (RwTexture*)xSTFindAsset(HASH_omni_beam_flare, NULL);
    bolt.decal_player.uv[0].x = 0.1f;
    bolt.decal_player.uv[0].y = 0.1f;
    bolt.decal_player.uv[1].x = 0.9f;
    bolt.decal_player.uv[1].y = 0.9f;

    xDecal::set_default_emit_context(bolt.decal_env);
    bolt.decal_env.owner = IDTAG('O','M','N','2');
    bolt.decal_env.blend_mode = xDecal::BLEND_MODE_BRIGHT;
    bolt.decal_env.curve = &bolt.decal_env_curve;
    bolt.decal_env.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
    bolt.decal_env.hard_max_owned = 0;
    bolt.decal_env.max_owned = 0;
    bolt.decal_env.life = 4.0f;
    bolt.decal_env.accel_aging = 0.0f;
    bolt.decal_env.max_dist = 1.0f;
    bolt.decal_env.size.x = 2.0f;
    bolt.decal_env.size.y = 2.0f;
    bolt.decal_env.texture = (RwTexture*)xSTFindAsset(HASH_omni_beam_flare, NULL);
    bolt.decal_env.uv[0].x = 0.05f;
    bolt.decal_env.uv[0].y = 0.05f;
    bolt.decal_env.uv[1].x = 0.95f;
    bolt.decal_env.uv[1].y = 0.95f;
}

void zNPCBossUnderminerDrill::BoltImpactCallback(xLaserBoltEmitter::bolt& b, void*)
{
    zExplosion::emit(boss->bolt.impact_explosion, b.loc);

    if (b.hit_ent == CURPLAYERS[0] || b.hit_ent == CURPLAYERS[1]) {
        boss->bolt.hit_player_timer = 0.0f;

        xMat4x3 mat;
        xMat3x3LookVec5(mat, b.dir, g_Y3);
        F32 dist = -0.3f + b.hit_dist;
        mat.pos.x = b.origin.x + b.dir.x * dist;
        mat.pos.y = b.origin.y + b.dir.y * dist;
        mat.pos.z = b.origin.z + b.dir.z * dist;
        xDecal::emit(boss->bolt.decal_player, mat, 0x10);
        boss->um->hitByBolt = true;
    } else if (b.hit_ent == NULL) {
        xVec3 dir = b.hit_norm;
        dir.negate();

        xMat4x3 mat;
        xMat3x3LookVec4(mat, dir, g_X3);
        mat.pos.x = b.loc.x + -0.2f * dir.x;
        mat.pos.y = b.loc.y + -0.2f * dir.y;
        mat.pos.z = b.loc.z + -0.2f * dir.z;
        xDecal::emit_env(boss->bolt.decal_env, mat);
    }
}

zNPCBossUnderminerDrill::zNPCBossUnderminerDrill()
{
    boss = this;
}

void zNPCBossUnderminerDrill::init(zNPC::zNPCInstance* init_inst)
{
    zNPCCommon::init(init_inst);
    manager.createTransientStack(4);
    BuildStateMachine();
    SetDefaultAndEventStates();
    SetCombat();
    SetupBoltEmitter();

    dirtGenerator = (zParticleGeneratorEarthDust*)zSceneFindObject(xStrHash("DIRT_PGEN"));
    dirtGenerator->asset->attach_type = zParticleAsset::ATTACH_ENTITY;
    dirtGenerator->asset->attach.entity.entity = xStrHash("UM_CART");
    dirtGenerator->asset->attach.entity.bone = 0;
    dirtGenerator->reset_attach_to(this);

    dustGenerator = (zParticleGeneratorEarthDust*)zSceneFindObject(xStrHash("DUST_PGEN"));
    dustGenerator->asset->attach_type = zParticleAsset::ATTACH_ENTITY;
    dustGenerator->asset->attach.entity.entity = xStrHash("UM_CART");
    dustGenerator->asset->attach.entity.bone = 0;
    dustGenerator->reset_attach_to(this);

    SoundInitAssetTable();
    bodyIcicle.Init(this);
    iceShrapnel = (zShrapnelAsset*)xSTFindAsset(HASH_ice_shatter_tank_body, NULL);

    sNPCBossUnderminerDrillMovementDirtConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCBossUnderminerDrillMovementDirtConfig.emit_rate = 50.0f;
    sNPCBossUnderminerDrillMovementDirtConfig.fade_start = 0.4f;
    sNPCBossUnderminerDrillMovementDirtConfig.glow = 0.5f;
    sNPCBossUnderminerDrillMovementDirtConfig.max_life = 0.4f;
    sNPCBossUnderminerDrillMovementDirtConfig.min_life = 0.4f;
    sNPCBossUnderminerDrillMovementDirtConfig.max_size = 2.0f;
    sNPCBossUnderminerDrillMovementDirtConfig.min_size = 1.0f;
    sNPCBossUnderminerDrillMovementDirtConfig.size_delta = 2.5f;
    sNPCBossUnderminerDrillMovementDirtConfig.slow = 20.0f;
    sNPCBossUnderminerDrillMovementDirtConfig.velocity_min = 4.0f;
    sNPCBossUnderminerDrillMovementDirtConfig.velocity_max = 6.0f;
    sNPCBossUnderminerDrillMovementDirtConfig.gravity = 15.0f;
    sNPCBossUnderminerDrillMovementDirtConfig.start_velocity.assign(0.0f, 2.0f, 0.0f);

    sNPCBossUnderminerDrillMovementClodsConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCBossUnderminerDrillMovementClodsConfig.emit_rate = 10.0f;
    sNPCBossUnderminerDrillMovementClodsConfig.fade_start = 0.0f;
    sNPCBossUnderminerDrillMovementClodsConfig.glow = 1.0f;
    sNPCBossUnderminerDrillMovementClodsConfig.max_life = 0.8f;
    sNPCBossUnderminerDrillMovementClodsConfig.min_life = 0.8f;
    sNPCBossUnderminerDrillMovementClodsConfig.max_size = 0.6f;
    sNPCBossUnderminerDrillMovementClodsConfig.min_size = 0.4f;
    sNPCBossUnderminerDrillMovementClodsConfig.size_delta = 0.0f;
    sNPCBossUnderminerDrillMovementClodsConfig.slow = 0.0f;
    sNPCBossUnderminerDrillMovementClodsConfig.velocity_min = 8.0f;
    sNPCBossUnderminerDrillMovementClodsConfig.velocity_max = 10.0f;
    sNPCBossUnderminerDrillMovementClodsConfig.gravity = 15.0f;
    sNPCBossUnderminerDrillMovementClodsConfig.start_velocity.assign(0.0f, 8.0f, 0.0f);
    sNPCBossUnderminerDrillMovementClodsConfig.velocity_dir_scale.assign(2.0f, 0.6f, 2.0f);

    SetTheStage(eUMBossStageE);
    stageVariant = -1;

    const zNPCAsset* npcAsset = inst->get_npc_asset();

    xLightKit* lightKit = NULL;

    zEnv* zen = globals.sceneCur->zen;
    xEnvAsset* easset = zen->easset;

    if (easset->objectLightKit) {
        lightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit, NULL);
    }

    if (!lightKit && easset->bspLightKit) {
        lightKit = (xLightKit*)xSTFindAsset(easset->bspLightKit, NULL);
    }

    if (npcAsset->lightKitID) {
        lightKit = (xLightKit*)xSTFindAsset(npcAsset->lightKitID, NULL);
    }

    damageShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash("damage"), NULL);
    sDamageModelInstances[0] = model;

    U32 id = xStrHash("UM_car_dmg_bind.dff");
    RpAtomic* atomic = (RpAtomic*)xSTFindAsset(id, NULL);
    if (atomic) {
        sDamageModelInstances[1] = xModelInstanceAlloc(atomic, NULL, 0);
        sDamageModelInstances[1]->modelID = id;
        xModelSetLightKit(sDamageModelInstances[1], lightKit, 0.0f);
    }

    id = xStrHash("UM_car_dmg2_bind.dff");
    atomic = (RpAtomic*)xSTFindAsset(id, NULL);
    if (atomic) {
        sDamageModelInstances[2] = xModelInstanceAlloc(atomic, NULL, 0);
        sDamageModelInstances[2]->modelID = id;
        xModelSetLightKit(sDamageModelInstances[2], lightKit, 0.0f);
    }
}

void zNPCBossUnderminerDrill::reset()
{
    zNPCCommon::reset();

    thawTimer = 0.0f;
    thawing = false;
    canJump = false;
    canDodge = false;
    canTakeDamage = false;
    attackPhase = 0;
    unkCE0 = false;
    spinDelay = 9999.0f;
    stageEnded = true;

    zFXFreezeNPC::Release(this, 1);
    bodyIcicle.Shatter();
    SetTheStage(eUMBossStageE);
    stageVariant = -1;

    xModelInstance* oldModel = model;
    if (oldModel != sDamageModelInstances[0]) {
        model = sDamageModelInstances[0];
        model->Anim = oldModel->Anim;
        model->Anim->ModelInst = model;
        model->Flags |= ModelInstance_UpdateAnim | ModelInstance_ChooseTransition;

        for (S32 i = 0; i < model->BoneCount; i++) {
            model->Mat[i] = oldModel->Mat[i];
        }
    }

    damageLevel = eDamageNone;

    xEnt* plat = (xEnt*)zSceneFindObject(xStrHash("DRIVING_PLAT_01"));
    if (!plat || !xEntValidType(plat->baseType)) {
        return;
    }

    platform = plat;
    platformMoving = true;
    platformPos = platform->frame->mat.pos;

    minionsDead = false;
    runNext = 0;
    slashNext = 0;
    unkF96 = 0;
    swingNext = 0;
    missileNext = 0;
    idleNext = 0;
    tauntNext = 0;
    jumpToArenaNext = 0;
    jumpFromArenaNext = 0;
    spinNext = 0;
    hitReactNext = 0;
    laserNext = 0;
    unkFA0 = false;
    unkD84 = false;
    unkD85 = false;
    unkD7C = false;
    attackPhase = 0;
    unkCE0 = false;
    spinDelay = 9999.0f;
    stageEnded = true;
    thawTimer = 0.0f;
    thawing = false;
    unkF88 = 0;
    unkD86 = false;
    unkFA1 = false;
    unkFA2 = false;

    xMat4x3* mat = xModelGetFrame(model);
    xVec3 pos = mat->pos;
    pos.y = 26.5f;
    pos.z = -25.0f;
    mat->pos = pos;
    xMat4x3Copy(&frame->mat, mat);

    runCount = 0;

    for (S32 i = 0; i < MAX_SPARK_TIMERS; i++) {
        sparkTimers[i] = 0.0f;
    }

    smokeAccum = 0.0f;
}

void zNPCBossUnderminerDrill::scene_exit()
{
    for (S32 i = 1; i < eDamageCount; i++) {
        if (sDamageModelInstances[i]) {
            sDamageModelInstances[i]->Anim = NULL;
            xModelInstanceFree(sDamageModelInstances[i], true);
            sDamageModelInstances[i] = NULL;
        }
    }
}

void zNPCBossUnderminerDrill::ModelSwap(eDamage level, bool shatter)
{
    if (damageLevel == level) {
        return;
    }

    xModelInstance* oldModel = model;
    model = sDamageModelInstances[level];
    model->Anim = oldModel->Anim;
    model->Anim->ModelInst = model;
    model->Flags |= ModelInstance_UpdateAnim | ModelInstance_ChooseTransition;

    for (S32 i = 0; i < model->BoneCount; i++) {
        model->Mat[i] = oldModel->Mat[i];
    }

    damageLevel = level;

    if (shatter) {
        xVec3 vel = xVec3::m_Null;
        damageShrapnel->initCB(damageShrapnel, model, NULL, &vel, NULL);
    }
}

void zNPCBossUnderminerDrill::BuildStateMachine()
{
    addBehavior(&idleState, -1);
    addBehavior(&runState, -1);
    addBehavior(&tauntState, -1);
    addBehavior(&commandState, -1);
    addBehavior(&jumpToArenaState, -1);
    addBehavior(&jumpFromArenaState, -1);
    addBehavior(&slashState, -1);
    addBehavior(&frozenState, -1);
    addBehavior(&missileState, -1);
    addBehavior(&swingState, -1);
    addBehavior(&spinState, -1);
    addBehavior(&hitReactState, -1);
    addBehavior(&laserState, -1);

    idleState.addTest(&commandState, zNPCBossUnderminerDrillIdleToCommandTest);

    runState.addTest(&idleState, zNPCBossUnderminerDrillRunToIdleTest);
    runState.addTest(&tauntState, zNPCBossUnderminerDrillRunToTauntTest);
    runState.addTest(&jumpFromArenaState, zNPCBossUnderminerDrillRunToJumpFromArenaTest);
    runState.addTest(&slashState, zNPCBossUnderminerDrillRunToSlashTest);
    runState.addTest(&swingState, zNPCBossUnderminerDrillRunToSwingTest);
    runState.addTest(&missileState, zNPCBossUnderminerDrillRunToMissileTest);

    tauntState.addTest(&slashState, zNPCBossUnderminerDrillTauntToSlashTest);
    tauntState.addTest(&runState, zNPCBossUnderminerDrillTauntToRunTest);
    tauntState.addTest(&swingState, zNPCBossUnderminerDrillTauntToSwingTest);

    commandState.addTest(&jumpToArenaState, zNPCBossUnderminerDrillCommandToJumpToArenaTest);
    commandState.addTest(&missileState, zNPCBossUnderminerDrillCommandToMissileTest);

    jumpToArenaState.addTest(&runState, zNPCBossUnderminerDrillJumpToArenaToRunTest);
    jumpToArenaState.addTest(&slashState, zNPCBossUnderminerDrillJumpToArenaToSlashTest);
    jumpToArenaState.addTest(&missileState, zNPCBossUnderminerDrillJumpToArenaToMissileTest);

    jumpFromArenaState.addTest(&idleState, zNPCBossUnderminerDrillJumpFromArenaToIdleTest);
    jumpFromArenaState.addTest(&missileState, zNPCBossUnderminerDrillJumpFromArenaToMissileTest);
    jumpFromArenaState.addTest(&laserState, zNPCBossUnderminerDrillJumpFromArenaToLaserTest);

    slashState.addTest(&runState, zNPCBossUnderminerDrillSlashToRunTest);
    slashState.addTest(&tauntState, zNPCBossUnderminerDrillSlashToTauntTest);
    slashState.addTest(&swingState, zNPCBossUnderminerDrillSlashToSwingTest);
    slashState.addTest(&spinState, zNPCBossUnderminerDrillSlashToSpinTest);
    slashState.addTest(&hitReactState, zNPCBossUnderminerDrillSlashToHitReactTest);

    frozenState.addTest(&swingState, (behavior::testFunc)zNPCBossUnderminerDrillFrozenToSwingTest);
    frozenState.addTest(&tauntState, (behavior::testFunc)zNPCBossUnderminerDrillFrozenToTauntTest);
    frozenState.addTest(&runState, (behavior::testFunc)zNPCBossUnderminerDrillFrozenToRunTest);
    frozenState.addTest(&slashState, (behavior::testFunc)zNPCBossUnderminerDrillFrozenToSlashTest);

    missileState.addTest(&tauntState, zNPCBossUnderminerDrillMissileToTauntTest);
    missileState.addTest(&slashState, zNPCBossUnderminerDrillMissileToSlashTest);
    missileState.addTest(&swingState, zNPCBossUnderminerDrillMissileToSwingTest);

    swingState.addTest(&runState, zNPCBossUnderminerDrillSwingToRunTest);
    swingState.addTest(&tauntState, zNPCBossUnderminerDrillSwingToTauntTest);
    swingState.addTest(&slashState, zNPCBossUnderminerDrillSwingToSlashTest);
    swingState.addTest(&hitReactState, zNPCBossUnderminerDrillSwingToHitReactTest);

    spinState.addTest(&slashState, zNPCBossUnderminerDrillSpinToSlashTest);

    hitReactState.addTest(&slashState, zNPCBossUnderminerDrillHitReactToSlashTest);
    hitReactState.addTest(&swingState, zNPCBossUnderminerDrillHitReactToSwingTest);
    hitReactState.addTest(&tauntState, zNPCBossUnderminerDrillHitReactToTauntTest);
    hitReactState.addTest(&runState, zNPCBossUnderminerDrillHitReactToRunTest);
    hitReactState.addTest(&jumpFromArenaState, zNPCBossUnderminerDrillHitReactToJumpFromArenaTest);

    laserState.addTest(&tauntState, zNPCBossUnderminerDrillLaserToTauntTest);
    laserState.addTest(&jumpToArenaState, zNPCBossUnderminerDrillLaserToJumpToArenaTest);
    laserState.addTest(&idleState, zNPCBossUnderminerDrillLaserToIdleTest);
}

void zNPCBossUnderminerDrill::SetDefaultAndEventStates()
{
    manager.setDefaultBehavior(&idleState);
    manager.setFrozenBehavior(&frozenState, &frozenState);
}

void zNPCBossUnderminerDrill::InitCombatAttacks()
{
}

void zNPCBossUnderminerDrill::SetCombat()
{
    zNPCCombatInitData* combatData = GetCombatData();
    if (combatData) {
        char prefix[128] = "";
        zNPCCombatSetCombat(this, id, prefix, combatData, asset->modelInfoID, unkCD4, 1.0f);
    }
}

void zNPCBossUnderminerDrill::create_anim_table(xAnimTable* table)
{
    zNPCBossUnderminerDrillIdle::create_anim_table(table);
    zNPCBossUnderminerDrillRun::create_anim_table(table);
    zNPCBossUnderminerDrillTaunt::create_anim_table(table);
    zNPCBossUnderminerDrillCommand::create_anim_table(table);
    zNPCBossUnderminerDrillJumpToArena::create_anim_table(table);
    zNPCBossUnderminerDrillJumpFromArena::create_anim_table(table);
    zNPCBossUnderminerDrillSlash::create_anim_table(table);
    zNPCBossUnderminerDrillFrozen::create_anim_table(table);
    zNPCBossUnderminerDrillMissile::create_anim_table(table);
    zNPCBossUnderminerDrillSwing::create_anim_table(table);
    zNPCCommon::create_anim_table(table);
}

bool zNPCBossUnderminerDrill::systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    bool result = true;

    switch (to_event) {
    case eEventBossStageBeganA:
        SetTheStage(eUMBossStageA);
        break;
    case eEventBossStageBeganA1:
        SetTheStage(eUMBossStageA);
        stageVariant = 0;
        break;
    case eEventBossStageBeganA2:
        SetTheStage(eUMBossStageA);
        stageVariant = 1;
        break;
    case eEventBossStageBeganA3:
        SetTheStage(eUMBossStageA);
        stageVariant = 2;
        break;
    case eEventBossStageBeganB:
        SetTheStage(eUMBossStageB);
        break;
    case eEventBossStageBeganB1:
        SetTheStage(eUMBossStageB);
        stageVariant = 0;
        break;
    case eEventBossStageBeganB2:
        SetTheStage(eUMBossStageB);
        stageVariant = 1;
        break;
    case eEventBossStageBeganB3:
        SetTheStage(eUMBossStageB);
        stageVariant = 2;
        break;
    case eEventBossStageBeganC:
        SetTheStage(eUMBossStageC);
        break;
    case eEventBossStageBeganC1:
        SetTheStage(eUMBossStageC);
        stageVariant = 0;
        break;
    case eEventBossStageBeganC2:
        SetTheStage(eUMBossStageC);
        stageVariant = 1;
        break;
    case eEventBossStageBeganC3:
        SetTheStage(eUMBossStageC);
        stageVariant = 2;
        break;
    case eEventBossStageBeganD:
        SetTheStage(eUMBossStageD);
        break;
    case eEventBossMinionsDead:
        minionsDead = true;
        break;
    default:
        result = zNPCCommon::systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
        break;
    }

    return result;
}

void zNPCBossUnderminerDrill::EndCurrentStage()
{
    stageEnded = true;

    if (boss->currentStage == eUMBossStageA) {
        platformMoving = true;
        platformPos = platform->frame->mat.pos;
        zEntEvent(this, eEventBossStageEndedA);
        if (stageVariant == 0) {
            zEntEvent(this, eEventBossStageEndedA1);
        } else if (stageVariant == 1) {
            zEntEvent(this, eEventBossStageEndedA2);
        } else {
            zEntEvent(this, eEventBossStageEndedA3);
        }
    } else if (boss->currentStage == eUMBossStageB) {
        platformMoving = true;
        platformPos = platform->frame->mat.pos;
        unkFA2 = true;
        zEntEvent(this, eEventBossStageEndedB);
        if (stageVariant == 0) {
            zEntEvent(this, eEventBossStageEndedB1);
        } else if (stageVariant == 1) {
            zEntEvent(this, eEventBossStageEndedB2);
        } else if (stageVariant == 2) {
            zEntEvent(this, eEventBossStageEndedB3);
        }
    } else if (boss->currentStage == eUMBossStageC) {
        zEntEvent(this, eEventBossStageEndedC);
        if (stageVariant == 0) {
            zEntEvent(this, eEventBossStageEndedC1);
        } else if (stageVariant == 1) {
            zEntEvent(this, eEventBossStageEndedC2);
        } else if (stageVariant == 2) {
            zEntEvent(this, eEventBossStageEndedC3);
        }
        if (stageVariant == -1 || stageVariant == 2) {
            zEntEvent(boss, eEventKilled);
        }
    } else if (boss->currentStage == eUMBossStageD) {
        xEntHide(this);
        xEntHide(boss->um);
        zEntEvent(this, eEventBossStageEndedD);
    }
}

void zNPCBossUnderminerDrill_KillMe()
{
    zEntEvent(boss, eEventKilled);
}

void zNPCBossUnderminerDrill::SetTheStage(eUMBossStage stage)
{
    currentStage = stage;
    platformMoving = false;

    zCombat* combat = get_combat();
    combat->currentHitPoints = 167;
    combat->maximumHitPoints = 167;
    unkD7C = false;

    if (currentStage == eUMBossStageA) {
        combat->currentHitPoints = 167;
        combat->maximumHitPoints = 167;
        stageEnded = false;
        model->Mat->pos.x = tweak::stats::positions::overbot_pos1.x;
        model->Mat->pos.y = tweak::stats::positions::overbot_pos1.y;
        model->Mat->pos.z = tweak::stats::positions::overbot_pos1.z;
        navigation_behavior->dont_apply_dpos();
        minionsDead = false;
    } else if (currentStage == eUMBossStageB) {
        combat->currentHitPoints = 167;
        combat->maximumHitPoints = 167;
        stageEnded = false;
        navigation_behavior->dont_apply_dpos();
        xEntShow(this);
        xEntShow(boss->um);
        minionsDead = false;
        unkFA1 = false;
    } else if (currentStage == eUMBossStageC) {
        combat->currentHitPoints = 167;
        combat->maximumHitPoints = 167;
        stageEnded = false;
        navigation_behavior->dont_apply_dpos();
        xEntShow(this);
        xEntShow(boss->um);
        minionsDead = false;
    } else if (currentStage == eUMBossStageD) {
        zCombat* umCombat = boss->um->get_combat();
        umCombat->currentHitPoints = 100;
        umCombat->maximumHitPoints = 100;
        boss->um->navigation_behavior->dont_apply_dpos();
    }
}

void zNPCBossUnderminerDrill::SoundInitAssetTable()
{
    memset(sounds, 0, sizeof(sounds[eSoundNone]));
    sounds[eSoundHit] = xSndMgrGetSoundGroup(xStrHash("UMHitGroup"));
    sounds[eSoundTaunt] = xSndMgrGetSoundGroup(xStrHash("UM_taunt"));
    sounds[eSoundCommand] = xSndMgrGetSoundGroup(xStrHash("UM_command"));
    sounds[eSoundMonologue] = xSndMgrGetSoundGroup(xStrHash("UM_monologue"));
    sounds[eSoundIsHit] = xSndMgrGetSoundGroup(xStrHash("UMIsHitGroup"));
    sounds[eSoundMissile3] = xSndMgrGetSoundGroup(xStrHash("UM_missile3"));
    sounds[eSoundMissile4] = xSndMgrGetSoundGroup(xStrHash("UM_missile4"));
    sounds[eSoundLaser] = xSndMgrGetSoundGroup(xStrHash("UM_laser"));
    sounds[eSoundDeath] = xSndMgrGetSoundGroup(xStrHash("UM_death"));
    sounds[eSoundSlashHit] = xSndMgrGetSoundGroup(xStrHash("UM_slashhit"));
    sounds[eSoundSlashStart] = xSndMgrGetSoundGroup(xStrHash("UM_slashstart"));
    sounds[eSoundSlashLoop] = xSndMgrGetSoundGroup(xStrHash("UM_slashloop"));
    sounds[eSoundRamStart] = xSndMgrGetSoundGroup(xStrHash("UM_ramstart"));
    sounds[eSoundRamLoop] = xSndMgrGetSoundGroup(xStrHash("UM_ramloop"));
    sounds[eSoundRamStop] = xSndMgrGetSoundGroup(xStrHash("UM_ramstop"));
    sounds[eSoundJumpLoop] = xSndMgrGetSoundGroup(xStrHash("UM_jumploop"));
#if PAL
    sounds[eSoundJumpStop] = xSndMgrGetSoundGroup(xStrHash("UM_jumpland"));
#else
    sounds[eSoundJumpStop] = xSndMgrGetSoundGroup(xStrHash("UM_jumpstop"));
#endif
    sounds[eSoundMissileReady] = xSndMgrGetSoundGroup(xStrHash("UM_MissileReady"));
    sounds[eSoundMissileStop] = xSndMgrGetSoundGroup(xStrHash("UM_MissileStop"));
    sounds[eSoundMissileLaunch] = xSndMgrGetSoundGroup(xStrHash("UM_MissileLaunch"));
    sounds[eSoundMissileLock] = xSndMgrGetSoundGroup(xStrHash("UM_MissileLock"));
}

xSndHandle zNPCBossUnderminerDrill::SoundPlayEffect(eSound sound, F32 volume)
{
    if (volume == -1.0f) {
        return xSndMgrPlay(sounds[sound], xSnd_FOLLOW, NULL, NULL, this, NULL, NULL);
    }
    return xSndMgrPlay(sounds[sound], xSnd_FOLLOW, NULL, NULL, this, &volume, NULL);
}

xSndHandle zNPCBossUnderminerDrill::SoundPlayDialog(eSound sound)
{
    if (zConversationIsConversing()) {
        unkF88 = sound;
        return XSNDMGR_INVALID_SND_HANDLE;
    }

    tauntSound = xSndMgrPlay(sounds[sound], xSnd_FOLLOW, NULL, NULL, boss, NULL, NULL);
    return tauntSound;
}

void zNPCBossUnderminerDrill::SoundStop(xSndHandle& handle)
{
    xSndMgrStop(handle);
    handle = XSNDMGR_INVALID_SND_HANDLE;
}

void zNPCBossUnderminerDrill::DoDamageAndKnockback(S32 player, bool knockback, S32 damage)
{
    xVec3 playerPos = *xEntGetPos(CURPLAYERS[player]);
    xVec3 bossPos = *xEntGetPos(this);
    xVec3 knockVec, delta;
    delta.Sub(playerPos, bossPos);

    if (knockback) {
        xVec3 right = frame->mat.right;
        if (delta.dot(right) > 0.0f) {
            knockVec = right;
        } else {
            knockVec = right.negate();
        }
    } else {
        knockVec.x = delta.x;
        knockVec.y = 0.0f;
        knockVec.z = delta.z;
        knockVec.normalize();
    }

    knockVec *= 46.0f;

    zCombatDamageInfo info(this, damage, zHS_KNOCKBACK, zHT_GENERAL, knockVec, xVec3::m_Null, xVec3::m_Null, 0);
    zCombatDamage(CURPLAYERS[player], info);
}

void zNPCBossUnderminerDrill::damage(const zCombatDamageInfo& damageInfo)
{
    if (ShouldBeInvincible()) {
        return;
    }

    if (manager.getCurrentBehavior() == &slashState && damageInfo.target == zHT_FRONT) {
        return;
    }

    F32 healthBefore = (F32)get_combat()->currentHitPoints / get_combat()->maximumHitPoints;

    zNPCCommon::damage(damageInfo);

    damaged = true;
    damageSource = damageInfo.source;
    hitDirection = damageInfo.knockback;

    switch (damageSource) {
    case zHS_NUKE_MRI:
    case zHS_NUKE_FRO:
        damageType = 0;
        break;
    case zHS_ICE_GLIDE_LEVEL3:
    case zHS_PUNCH_MRI_1_LEVEL3:
    case zHS_PUNCH_MRI_2_LEVEL3:
    case zHS_PUNCH_MRI_3_LEVEL3:
    case zHS_PUNCH_MRI_4_LEVEL3:
        damageType = 1;
        break;
    case zHS_INCREDISLAM_LEVEL3:
    case zHS_ICE_GLIDE_LEVEL2:
    case zHS_PUNCH_MRI_1_LEVEL2:
    case zHS_PUNCH_MRI_2_LEVEL2:
    case zHS_PUNCH_MRI_3_LEVEL2:
    case zHS_PUNCH_MRI_4_LEVEL2:
    case zHS_PUNCH_FRO_1_LEVEL3:
    case zHS_PUNCH_FRO_2_LEVEL3:
    case zHS_PUNCH_FRO_3_LEVEL3:
    case zHS_PUNCH_FRO_4_LEVEL3:
        damageType = 2;
        break;
    default:
        damageType = 3;
        break;
    }

    S16 hitPoints = get_combat()->currentHitPoints;
    F32 health = get_combat()->currentHitPoints / (F32)get_combat()->maximumHitPoints;

    if (((currentStage == eUMBossStageB && damageLevel == eDamageNone) ||
         (currentStage == eUMBossStageC && damageLevel == eDamageLight)) &&
        health < 0.5f && !dustActive) {
        eDamage level = (eDamage)(GetDamageLevel() + 1);
        ModelSwap(level, true);
        dustGenerator->activate(NULL);
        dustTimer = 2.0f;
        damageLevel = level;
        dustActive = true;
    }

#if PAL
    boss->SoundPlayEffect(eSoundHit);
#endif
}

void zNPCBossUnderminerDrill::FaceCenter()
{
    xMat4x3Copy(&frame->oldmat, &frame->mat);

    xVec3 toCenter = tweak::stats::positions::center;
    toCenter.Sub(*xEntGetPos(this));

    F32 goal = xatan2(toCenter.x, toCenter.z);
    F32 current = xatan2(xEntGetFacingDirection(this)->x, xEntGetFacingDirection(this)->z);
    F32 rot = xDangleClamp(goal - current);

    xMat3x3 mat;
    xMat3x3Rot(&mat, &xVec3::m_UnitAxisY, rot);
    xMat3x3Mul(&frame->mat, &frame->oldmat, &mat);
}

void zNPCBossUnderminerDrill::goToNextAttack()
{
    if (boss->currentStage == eUMBossStageA) {
        if (unkD80 == 1) {
            swingNext = 1;
        } else {
            slashNext = 1;
        }
    } else if (boss->currentStage == eUMBossStageB) {
        if (unkD80 == 0) {
            if (runCount < 2) {
                runNext = 1;
            } else {
                swingNext = 1;
            }
        } else if (unkD80 == 2) {
            boss->idleNext = 1;
            boss->stageEnded = true;
            boss->EndCurrentStage();
        } else {
            runNext = 1;
        }
    } else if (unkD80 == 3) {
        if (!unkFA1) {
            slashNext = 1;
        } else {
            swingNext = 1;
        }
    } else if (unkD80 == 1) {
        unkFA1 = true;
        unkD84 = true;
        runNext = 1;
    } else {
        unkFA1 = false;
        unkD84 = true;
        runNext = 1;
    }
}

void zNPCBossUnderminerDrill::updateBossMeter()
{
    if (!pUICustomGenericHUDManager->get_size_queue()) {
        return;
    }

    S16 hitPoints = get_combat()->currentHitPoints;
    F32 ratio;

    if (stageVariant > -1) {
        F32 health = (2 - stageVariant) * get_combat()->maximumHitPoints + get_combat()->currentHitPoints;
        if (boss->currentStage == eUMBossStageA) {
            health += 1002.0f;
        } else if (boss->currentStage == eUMBossStageB) {
            health += 501.0f;
        }
        ratio = health / 1503.0f;
    } else {
        F32 health = get_combat()->currentHitPoints;
        if (boss->currentStage == eUMBossStageA) {
            health += 334.0f;
        } else if (boss->currentStage == eUMBossStageB) {
            health += 167.0f;
        }
        ratio = health / 501.0f;
    }

    pUICustomGenericHUDManager->SetRatio(ratio, 0, false);
}

static const U32 burstSparkBones[] = { 14, 27, 38, 39, 11, 24, 32, 33, 5 };

void zNPCBossUnderminerDrill::UpdateDamageStateFX(F32 dt)
{
    if (damageLevel == eDamageLight) {
        EmitSmoke(dt, 11);
        EmitSmoke(dt, 24);
        if (sparkTimers[0] <= 0.0f) {
            S32 index = xrand_RandomRange(0, ARRAY_LENGTH(burstSparkBones) - 1);
            EmitSparks(burstSparkBones[index], false);
            sparkTimers[0] = xrand_RandomFloatRange(1.0f, 6.0f);
        }
    } else if (damageLevel == eDamageHeavy) {
        EmitSmoke(dt, 11);
        EmitSmoke(dt, 24);
        for (S32 i = 0; i < MAX_SPARK_TIMERS; i++) {
            if (sparkTimers[i] <= 0.0f) {
                S32 index = xrand_RandomRange(0, ARRAY_LENGTH(burstSparkBones) - 1);
                EmitSparks(burstSparkBones[index], false);
                sparkTimers[i] = xrand_RandomFloatRange(1.0f, 6.0f);
            }
        }
    }
}

void zNPCBossUnderminerDrill::EmitSmoke(F32 dt, U32 bone)
{
    smokeAccum += zParticleCustomRequestFireSmoke(10.0f * dt);

    S32 count = smokeAccum;
    if (count <= 0) {
        return;
    }

    smokeAccum -= count;

    xMat4x3 mat;
    xMat4x3Copy(&mat, (xMat4x3*)&model->Mat[bone]);
    xMat4x3Mul(&mat, &mat, (xMat4x3*)model->Mat);

    xVec3* loc = (xVec3*)xMEMPUSHTEMP(count * sizeof(xVec3) * 2);
    xVec3* vel = loc + count;

    F32 x = mat.pos.x, y = mat.pos.y, z = mat.pos.z;
    F32 vx = xrand_RandomFloatRange(0.0f, 0.1f);
    F32 vy = xrand_RandomFloatRange(2.0f, 3.0f);
    F32 vz = xrand_RandomFloatRange(0.0f, 0.1f);

    for (S32 i = 0; i < count; i++) {
        loc[i].x = x;
        loc[i].y = y;
        loc[i].z = z;
        vel[i].assign(vx, vy, vz);
    }

    zParticleCustomEmitFireSmoke(loc, vel, count, 1.0f, 2.0f, 0.5f, 1.5f, dt);
    xMEMPOPTEMP(loc);
}

void zNPCBossUnderminerDrill::EmitSparks(U32 bone, bool burst)
{
    S32 sparks1 = zExplosion::find_type(HASH_Driller_Sparks);
    S32 sparks2 = zExplosion::find_type(HASH_Driller_Sparks2);
    S32 type = xrand_RandomChance(0.5f) ? sparks1 : sparks2;

    xMat4x3 mat;
    xModelGetBoneMat(mat, *model, bone);
    xVec3 loc;
    loc = mat.pos;

    S32 slot = -1;
    for (S32 i = 2; i < MAX_SPARKS; i++) {
        if (sparks[i].time == 0.0f) {
            slot = i;
            break;
        }
    }

    if (slot < 0) {
        return;
    }

    sparks[slot].burst = burst;
    if (sparks[slot].burst) {
        sparks[slot].time = 1.0f;
    } else {
        sparks[slot].time = xrand_RandomFloatRange(1.0f, 2.0f);
    }
    sparks[slot].bone = bone;
    sparks[slot].emitter.start(type, loc);
}

void zNPCBossUnderminerDrill::UpdateSparks(F32 dt)
{
    for (S32 i = 0; i < MAX_SPARKS; i++) {
        if (sparks[i].time > 0.0f) {
            if (!sparks[i].burst && sparks[i].time <= dt) {
                sparks[i].emitter.stop();
                sparks[i].time = 0.0f;
            } else {
                if (!sparks[i].burst) {
                    sparks[i].time -= dt;
                }
                xMat4x3 mat;
                xModelGetBoneMat(mat, *model, sparks[i].bone);
                xVec3 loc;
                loc = mat.pos;
                sparks[i].emitter.update(loc, dt, 1.0f);
            }
        }
    }

    if (unk1150 >= 0.0f) {
        unk1150 -= dt;
        unk1160.update(unk1154, dt, 1.0f);
    }

    for (S32 i = 0; i < MAX_SPARK_TIMERS; i++) {
        sparkTimers[i] -= dt;
    }
}

void zNPCBossUnderminerDrill::NPCFXUpdate(F32 dt)
{
    if (xEntIsVisible(this)) {
        if (!(model->Flags & ModelInstance_NoRender)) {
            if (alive()) {
                UpdateDamageStateFX(dt);
                UpdateSparks(dt);

                if (ShouldBeInvincible()) {
                    EmitSteam(dt, 2);
                }

                if (freezeValue > 0.0f && !IsFrozen() && !thawing) {
                    if (!zFXFreezeNPC::HasBlockForEnt(this, 1)) {
                        zFXFreezeNPC::Freeze(this, 0.0f, 1);
                    }
                    zFXFreezeNPC::Freeze(this, freezeValue, 1);
                }

                if (freezeValue > 0.0f && !IsFrozen() && !thawing) {
                    bodyIcicle.Grow(2.0f * dt);
                }

                updateBossMeter();

                dustTimer -= dt;
                if (dustTimer <= 0.0f && dustActive) {
                    dustGenerator->deactivate(NULL);
                    dustActive = false;
                }
            }
        }
    }
}

void zNPCBossUnderminerDrill::NPCFXRender()
{
    bodyIcicle.Render();
    zNPCCommon::NPCFXRender();
}

void zNPCBossUnderminerDrillMissile::preRender()
{
    if (!boss->unkD86) {
        return;
    }

    U32 bone = 19;
    if (boss->aimLeft) {
        bone = 32;
    }

    if (boss->attackPhase == 8) {
        xMat4x3Copy(&launchMat, (xMat4x3*)&owner->model->Mat[32]);
        xMat4x3Mul(&launchMat, &launchMat, (xMat4x3*)owner->model->Mat);
        Aim(lastDt, true);
    } else if (boss->attackPhase == 7) {
        xMat4x3Copy(&launchMat, (xMat4x3*)&owner->model->Mat[19]);
        xMat4x3Mul(&launchMat, &launchMat, (xMat4x3*)owner->model->Mat);
        Aim(lastDt, false);
    }

    xMat3x3Mul((xMat3x3*)&boss->model->Mat[bone], &boss->aimRot, (xMat3x3*)&boss->model->Mat[bone]);
}

void zNPCBossUnderminerDrill::render_extra()
{
    if (xEntIsVisible(this)) {
        if (!(model->Flags & ModelInstance_NoRender)) {
            if (alive()) {
                behavior* cur = manager.getCurrentBehavior();
                if (gBlurFXModelSpinAttack && cur->inAnimState(xStrHash("UM_SWING_LOOP"), 0.0f, NULL)) {
                    xMat4x3 boneMat;
                    xMat4x3Copy(&boneMat, (xMat4x3*)&model->Mat[24]);
                    xMat4x3Mul(&boneMat, &boneMat, (xMat4x3*)model->Mat);
                    xMat4x3 scale, rot;
                    xMat4x3Identity(&rot);
                    xMat4x3Identity(&scale);
                    xMat3x3ScaleC(&scale, 1.0f, 9.0f, 0.7f);
                    xMat3x3Euler(&rot, 0.0f, 0.0f, 1.9f);
                    xMat3x3Mul(&rot, &scale, &rot);
                    xMat4x3Mul((xMat4x3*)gBlurFXModelSpinAttack->Mat, &rot, &boneMat);
                    xModelRender(gBlurFXModelSpinAttack);

                    xMat4x3 boneMat2;
                    xMat4x3Copy(&boneMat2, (xMat4x3*)&model->Mat[11]);
                    xMat4x3Mul(&boneMat2, &boneMat2, (xMat4x3*)model->Mat);
                    xMat4x3 rot2;
                    xMat4x3Identity(&rot2);
                    xMat4x3 scale2;
                    xMat4x3Identity(&scale2);
                    xMat3x3ScaleC(&scale2, 1.0f, 9.0f, 0.7f);
                    xMat3x3Euler(&rot2, 0.0f, 0.0f, -0.7f);
                    xMat3x3Mul(&rot2, &scale2, &rot2);
                    xMat4x3Mul((xMat4x3*)gBlurFXModelSpinAttack->Mat, &rot2, &boneMat2);
                    xModelRender(gBlurFXModelSpinAttack);
                }
            }
        }
    }
}

void zNPCBossUnderminerDrill::ShatterBodyIce()
{
    bodyIcicle.Shatter();

    xVec3 vel;
    vel.assign(0.0f);
    if (iceShrapnel) {
        iceShrapnel->initCB(iceShrapnel, model, NULL, &vel, NULL);
    }
}

bool zNPCBossUnderminerDrill::Freeze(F32 intensity)
{
    if (!xEntIsEnabled(this)) {
        return false;
    }

    if (freezeMultiplier == 0.0f) {
        return false;
    }

    if (thawing) {
        return false;
    }

    if (!manager.getCurrentBehavior()->CanBeFrozen()) {
        return false;
    }

    skipThaw = true;

    freezeValue += intensity / freezeMultiplier;
    if (freezeValue > 1.0f) {
        freezeValue = 1.0f;
    }

    if (freezeColorValue < freezeValue) {
        freezeColorValue = freezeValue;
    }

    if (freezeValue == 1.0f) {
        manager.setBehavior(manager.getFrozenBehavior());
        return true;
    }

    return false;
}

void zNPCBossUnderminerDrill::UpdateFrozen(F32 dt)
{
    if (freezeMultiplier == 0.0f) {
        return;
    }

    behavior* currBehavior = manager.getCurrentBehavior();
    if (currBehavior == manager.getFrozenBehavior() && !thawing) {
        return;
    }

    if (skipThaw || freezeValue == 0.0f) {
        thawTimer = 0.0f;
    } else {
        thawTimer += dt;
    }

    if (thawTimer > 0.5f) {
        thawing = true;
    }

    if (!thawing) {
        return;
    }

    freezeColorValue -= MAX(5.0f * dt, dt / freezeMultiplier);
    if (freezeColorValue < 0.0f) {
        freezeColorValue = 0.0f;
    }

    freezeValue = freezeColorValue;
    if (freezeValue == 0.0f) {
        thawing = false;
        thawTimer = 0.0f;
        zFXFreezeNPC::Thaw(this, 1);
        ShatterBodyIce();
    }
}

void zUMBodyIcicle::Init(xEnt* ent)
{
    RpAtomic* atomic = (RpAtomic*)xSTFindAsset(HASH_fx_UM_ice_clump, NULL);
    for (S32 i = 0; i < MAX_BODY_ICICLES; i++) {
        icicles[i].model = xModelInstanceAlloc(atomic, NULL, 0);
        icicles[i].model->modelID = HASH_fx_UM_ice_clump;
    }

    this->ent = ent;
    last = -1;
    growAccum = 0.0f;
}

static U32 sIcicleBones[] = { 14, 27, 11, 24, 32, 33, 5 };

void zUMBodyIcicle::Grow(F32 dt)
{
    if (last < MAX_BODY_ICICLES - 1) {
        growAccum += 3.0f * dt;
        S32 count = growAccum;
        growAccum -= count;

        while (count != 0) {
            last++;
            icicles[last].bone = sIcicleBones[xrand_RandomRange(0, ARRAY_LENGTH(sIcicleBones) - 1)];
            icicles[last].maxScale = xrand_RandomFloatRange(1.25f, 2.0f);
            icicles[last].scale = 0.0f;
            icicles[last].alpha = 0.0f;
            icicles[last].fadeTime = 0.75f;
            icicles[last].model->Alpha = 0.0f;
            icicles[last].rot = xrand_RandomFloatRange(-M_PI, M_PI);
            count--;
        }
    }

    F32 growth = (2.0f / 3.0f) * dt;
    icicle* ic;
    for (S32 i = 0; i <= last; i++) {
        ic = &icicles[i];

        if (ic->scale < ic->maxScale) {
            ic->scale = MIN(ic->maxScale, ic->scale + growth);
        }

        xModelSetScale(ic->model, ic->scale);

        if (ic->alpha < 1.0f) {
            ic->alpha += dt * (1.0f / ic->fadeTime);
        }

        if (ic->alpha > 1.0f) {
            ic->alpha = 1.0f;
        }

        ic->model->Alpha = ic->alpha;
    }
}

void zUMBodyIcicle::Render()
{
    for (S32 i = 0; i <= last; i++) {
        xMat4x3* mat = xModelGetFrame(icicles[i].model);
        xModelGetBoneMat(*mat, *ent->model, icicles[i].bone + 1);
        xMat3x3 rot;
        xMat3x3RotZ(&rot, icicles[i].rot);
        xMat3x3Mul(mat, mat, &rot);
        xModelRender(icicles[i].model);
    }
}

void zUMBodyIcicle::Shatter()
{
    last = -1;
    growAccum = 0.0f;
}

void zNPCBossUnderminerDrill::EmitSteam(F32 dt, U32 bone)
{
    steamAccum += zParticleCustomRequestDust(25.0f * dt);

    S32 count = steamAccum;
    if (count <= 0) {
        return;
    }

    steamAccum -= count;

    xMat4x3 mat;
    xMat4x3Copy(&mat, (xMat4x3*)&model->Mat[bone + 1]);
    xMat4x3Mul(&mat, &mat, (xMat4x3*)model->Mat);

    xVec3* loc = (xVec3*)xMEMPUSHTEMP(count * sizeof(xVec3) * 2);
    xVec3* vel = loc + count;

    F32 x = mat.pos.x, y = mat.pos.y, z = mat.pos.z;

    for (S32 i = 0; i < count; i++) {
        loc[i].x = x;
        loc[i].y = y;
        loc[i].z = z;
        vel[i].assign(0.0f, -20.0f, 0.0f);
    }

    zParticleCustomEmitDust(loc, vel, count, 0.5f, 0.5f, 0.5f, 0.5f, 1.5f, 0.0f, dt);
    xMEMPOPTEMP(loc);
}

bool zNPCBossUnderminerDrill::kneePlayerTooClose()
{
    for (S32 i = 0; i < 2; i++) {
        if (CURPLAYERS[i & 1]->IsDead()) {
            xVec3 delta, bossPos;
            bossPos = frame->mat.pos;
            xVec3 playerPos = *xEntGetPos(CURPLAYERS[i]);
            delta.Sub(playerPos, bossPos);
            if (delta.dot(delta) < xsqr(3.0f)) {
                return true;
            }
        }
    }

    return false;
}

bool zNPCBossUnderminerDrill::playerTooClose()
{
    for (S32 i = 0; i < 2; i++) {
        xVec3 delta, bossPos;
        bossPos = frame->mat.pos;
        xVec3 playerPos = *xEntGetPos(CURPLAYERS[i]);
        delta.Sub(playerPos, bossPos);
        if (delta.dot(delta) < xsqr(3.0f)) {
            return true;
        }
    }

    return false;
}

void zNPCBossUnderminerDrill::update_bounds()
{
    switch (bound.type) {
    case k_XBOUNDTYPE_SPHERE:
        if (bound_bone != -1) {
            bound.sph.center = get_bone_world_position(bound_bone);
        } else {
            bound.sph.center = *(xVec3*)&model->Mat->pos;
            bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, bound.sph.r);
        }

        bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, bound_offset.y);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->right, bound_offset.x);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->at, bound_offset.z);
        break;
    case k_XBOUNDTYPE_BOX:
        bound.box.box.lower.AddSub(frame->mat.pos, frame->oldmat.pos);
        bound.box.box.upper.AddSub(frame->mat.pos, frame->oldmat.pos);
        xVec3Copy(&bound.box.center, &frame->mat.pos);
        break;
    case k_XBOUNDTYPE_OBB:
        if (manager.getCurrentBehavior()->inAnimState(xStrHash("UM_SWING_DIZZY"), 0.0f, NULL) ||
            manager.getCurrentBehavior()->inAnimState(xStrHash("UM_SWING_HIT"), 0.0f, NULL) ||
            manager.getCurrentBehavior()->inAnimState(xStrHash("UM_SLASH_HIT"), 0.0f, NULL) ||
            manager.getCurrentBehavior()->inAnimState(xStrHash("UM_MONO_HIT_LIGHT"), 0.0f, NULL)) {
            bound.box.box.upper.z = 1.4f;
            bound.box.box.lower.z = -1.5f;
        } else if (manager.getCurrentBehavior()->inAnimState(xStrHash("UM_SLASH_READY"), 0.0f, NULL) ||
                   manager.getCurrentBehavior()->inAnimState(xStrHash("UM_SLASH_LOOP"), 0.0f, NULL) ||
                   manager.getCurrentBehavior()->inAnimState(xStrHash("UM_SLASH_STOP"), 0.0f, NULL)) {
            bound.box.box.upper.z = 2.9f;
            bound.box.box.lower.z = -1.5f;
        } else {
            bound.box.box.upper.z = 0.7212803f;
            bound.box.box.lower.z = -0.6256802f;
        }

        bound.mat = &frame->mat;
        xVec3Copy(&bound.box.center, &frame->mat.pos);

        bound.box.center.AddScale(frame->mat.up, 0.5f * (bound.box.box.upper.y - bound.box.box.lower.y));
        break;
    default:
        break;
    }

    if (bound.type != k_XBOUNDTYPE_NONE) {
        xQuickCullForBound(&bound.qcd, &bound);
    }

    zGridUpdateEnt(this);
}

void zNPCBossUnderminerDrill::CalcJump(xVec3 to, F32 gravity, F32 time)
{
    xVec3 vel;
    vel.Sub(to, frame->mat.pos);
    vel /= time;
    vel.y += gravity * (0.5f * time);

    jumpParabola.initPos = frame->mat.pos;
    jumpParabola.initVel = vel;
    jumpParabola.gravity = gravity;
    jumpParabola.minTime = 0.0f;
    jumpParabola.maxTime = time;
    jumpTime = 0.0f;
}

S32 zNPCBossUnderminerDrill::EvalJump(F32 dt, F32 time, bool)
{
    S32 done = FALSE;

    if (xVec3Length(&jumpParabola.initVel) < EPSILON) {
        return TRUE;
    }

    jumpTime += dt;
    if (jumpTime >= time) {
        done = TRUE;
    }

    jumpTime = CLAMP(jumpTime, 0.0f, time);

    xVec3 pos, vel;
    xParabolaEvalPos(&jumpParabola, &pos, jumpTime);
    xParabolaEvalVel(&jumpParabola, &vel, jumpTime);

    xMat4x3* mat = xModelGetFrame(model);
    mat->pos = pos;
    xMat4x3Copy(&frame->mat, mat);

    return done;
}

F32 zNPCBossUnderminerDrill::get_angle_difference(const xVec3* startDir, const xVec3* endDir) const
{
    F32 endAngle = xatan2(endDir->x, endDir->z);
    F32 startAngle = xatan2(startDir->x, startDir->z);
    return xDangleClamp(endAngle - startAngle);
}

F32 zNPCBossUnderminerDrill::apply_angle_diff(F32 angle_difference, F32 dt, F32 turning_speed)
{
    F32 angle = CLAMP(angle_difference, -turning_speed * dt, turning_speed * dt);

    xMat3x3 rot;
    xMat3x3Rot(&rot, &xVec3::m_UnitAxisY, angle);
    xMat3x3Mul(&frame->mat, &frame->oldmat, &rot);

    return angle;
}
