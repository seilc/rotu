#include "xCommon.h"
#include "zMrIncrediblePlayerActions.h"

#include "xGrid.h"
#include "xSndMgr.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "xClumpColl.h"
#include "xCollideSweptSphere.h"
#include "xDecal.h"
#include "xEntBoulder.h"
#include "xFX.h"
#include "xScreenWarp.h"
#include "xSpacePartitionTree.h"
#include "xScrFx.h"
#include "iAnim.h"
#include "zBomb.h"
#include "zCombo.h"
#include "zEntSimpleObj.h"
#include "zEvent.h"
#include "zFXLightDust.h"
#include "zFXRibbonPool.h"
#include "zFXShockwave.h"
#include "zHashes.h"
#include "zIncrediSlam.h"
#include "zInteraction.h"
#include "zMeshPosition.h"
#include "zNPCCommon.h"
#include "zNPCMgr.h"
#include "zNPCProjectileGrub.h"
#include "zNPCProjectileMetalSheet.h"
#include "zNPCProjectileTrackingGrub.h"
#include "zOneLinerSystem.h"
#include "zParticleCustom.h"
#include "zReticle.h"
#include "zScene.h"
#include "zShrapnelAsset.h"
#include "zThrowableSystem.h"
#include "zUICustomHUD.h"

#include <string.h>

// GUESSED NAMES
#define MAX_CARRY_OBJECTS 32
#define MAX_THROW_TARGETS 32

namespace
{

xTWEAKABLE S16 szMrIHitPoints_Punch1[3] = { 5, 7, 10 };
xTWEAKABLE S16 szMrIHitPoints_Punch2[3] = { 10, 15, 20 };
xTWEAKABLE S16 szMrIHitPoints_Punch3[3] = { 15, 22, 30 };
xTWEAKABLE S16 szMrIHitPoints_Punch4[3] = { 20, 30, 40 };
xTWEAKABLE S16 szMrIHitPoints_Slam[3] = { 20, 30, 40 };
xTWEAKABLE S16 szMrIHitPoints_Throw[3] = { 10, 10, 10 };

} // namespace

F32 gMrISlamRadius = 4.5f;

static void InitAttackState(zCombatAttack* attack, char* state, F32 start, F32 end, F32 radius, U16 bone0, zHitSource source, S16 damage)
{
    attack->state = xStrHash(state);
    attack->attackStart = start;
    attack->attackEnd = end;
    attack->attackRadius = radius;
    attack->hitBones[0].bone = bone0;
    attack->source = source;
    attack->damage = damage;
}

static void AddEffects(zCombatAttack* attack, zAttackHitEffect hitEffect, zAttackEffect effect, F32 start, F32 end, U16 bone0, U16 bone1, zCombatAttack::hitCallback hitCB)
{
    attack->hitEffect |= hitEffect;

    attack->effect |= effect;
    attack->effectStart = start;
    attack->effectEnd = end;
    attack->effectBones[0].bone = bone0;
    attack->effectBones[1].bone = bone1;

    attack->hitCB = hitCB;
}

namespace
{

zFX::light_dust::config grab_dust_config;

bool StillCarried(xEnt* ent)
{
    switch (ent->baseType) {
    case eBaseTypeNPC:
        return ((zNPC::zNPCCommon*)ent)->carried();
    }

    return true;
}

bool IsStaticCarry(xEnt* ent)
{
    if (ent->baseType != eBaseTypeNPC) {
        return true;
    }

    return ((zNPC::zNPCCommon*)ent)->get_throw_anim_code() != HASH_NPC;
}

void SetMultifileFromCode(xAnimPlay*, xAnimState* state, U32 animCode)
{
    for (U32 i = 0; i < state->MultiFile->Count; i++) {
        if (state->MultiFile->Files[i].ID == animCode) {
            state->Data = state->MultiFile->Files[i].File;
            return;
        }
    }
}

static inline bool ControlOff(zCommonPlayer* player)
{
    return player->GetControlOff() || player->Get_cutsceneReady();
}

class grab_collide_callback
{
public:
    grab_collide_callback(zPlayer* pPlayer, U32& zscNumEnts, xEnt** ppZscEnts) : m_pPlayer(pPlayer), m_zscNumEnts(zscNumEnts), m_ppZscEnts(ppZscEnts)
    {
    }

    bool operator()(xEnt& ent)
    {
        if (!(ent.chkby & k_XENT_COLLTYPE_PC)) {
            return true;
        }

        if (ent.moreFlags & k_MORE_FLAGS_THROWABLE) {
            if (m_zscNumEnts < MAX_CARRY_OBJECTS - 1) {
                m_ppZscEnts[m_zscNumEnts] = &ent;
                m_zscNumEnts++;
            } else {
                return false;
            }
        }

        return true;
    }

private:
    zPlayer* m_pPlayer;
    U32& m_zscNumEnts;
    xEnt** m_ppZscEnts;
};

} // namespace

void zMrIPlayerCarry::AddStates(xAnimTable* table)
{
    NewState(table, "CarryPickup01", AnimState_EndTransition, 0x20);
    NewState(table, "CarryIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarryWalk01", AnimState_EndLoop, 0xC, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarryThrow01", AnimState_EndTransition, 0x8020, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);

    NewState(table, "CarryPickup01X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarryIdle01X", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarryWalk01X", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarryThrow01X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
}

void zMrIPlayerCarry::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "CarryPickup01", "CarryIdle01", NULL, anPickedUpCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);

    xAnimTableNewTransition(table, "CarryIdle01", "CarryWalk01", anAnyMoveCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CarryWalk01", "CarryIdle01", anAnyStopCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CarryIdle01", "CarryThrow01", anGrabThrowLight, anGrabThrowCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.05f);
    xAnimTableNewTransition(table, "CarryWalk01", "CarryThrow01", anGrabThrowLight, anGrabThrowCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zMrIPlayerCarry::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "CarryThrow01", 1000, 0.05f);

    AddActionTransition(table, "CarryThrow#", "JumpStart01", anJumpCarryCheck, 1000, 0.05f, 0, 0);
    AddActionTransition(table, "CarryThrow*", "Idle01", anCarriedObjectDestroyed, 2000, 0.15f, 0, 0);
    AddActionTransition(table, "Carry*", "Idle01", anControlOffCheck, 1010, 0.05f, 0, 0);
    AddActionTransition(table, "CarryIdle* CarryWalk* CarryPickup01", "Idle01", anCarriedObjectEscaped, 1010, 0.05f, 0, 0);

    AddActionTransition(table, "Carry<*;(Throw#)>", "Idle01", anGrabKillIdleNormalCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, "Carry<*;(Throw#)>", "Idle02", anGrabKillIdleEnemyCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, "Carry<*;(Throw#)>", "Walk01", anGrabKillWalkNormalCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, "Carry<*;(Throw#)>", "Walk02", anGrabKillWalkEnemyCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, "Carry<*;(Throw#)>", "Run01", anGrabKillRunNormalCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, "Carry<*;(Throw#)>", "Run02", anGrabKillRunEnemyCheck, 1000, 0.15f, 0, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, "CarryThrow#");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, "Carry*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "Carry*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "Carry*");
}

void zMrIPlayerCarry::AddWhifTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "CarryPickup01", anWhifCheck, 1000, 0.15f, 0, 0);
}

void zMrIPlayerCarry::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "CarryPickup01", anGrabCheck, priority, blend, flags, userFlags);
}

void zMrIPlayerCarry::AddPunchTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "CarryPickup01", anPunchInterruptGrabCheck, 1010, 0.15f, 0, 0);
}

U32 zMrIPlayerCarry::ControlOffCheck(xAnimTransition*, xAnimSingle*)
{
    return ControlOff(player) && (!carry.grabbed || carry.grabbed->id != HASH_HEFTY_IRON_OBJ);
}

U32 zMrIPlayerCarry::JumpCarryCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->GetJump() && player->JumpCheck() && !carry.grabbed && carry.lastStaticCarry;
}

U32 zMrIPlayerCarry::AnyMoveCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetSpeed() != 0;
}

U32 zMrIPlayerCarry::AnyStopCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetSpeed() == 0;
}

U32 zMrIPlayerCarry::GrabCheck(xAnimTransition*, xAnimSingle*)
{
    if (!carry.grabbed && !tossObject && player->GetPlayerInput().pressed.contextMove) {
        TryGrab();
    }

    return grabFound != NULL;
}

U32 zMrIPlayerCarry::WhifCheck(xAnimTransition*, xAnimSingle*)
{
    if (!carry.grabbed && !tossObject) {
        TryGrab();
    }

    return grabFound != NULL;
}

U32 zMrIPlayerCarry::GrabThrowLight(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().on.contextMove && carry.grabbed->id != HASH_HEFTY_IRON_OBJ;
}

U32 zMrIPlayerCarry::CarriedObjectDestroyed(xAnimTransition*, xAnimSingle*)
{
    if (carry.destroyed) {
        carry.destroyed = false;
        return 1;
    }
    return 0;
}

U32 zMrIPlayerCarry::CarriedObjectEscaped(xAnimTransition*, xAnimSingle*)
{
    if (carry.escaped) {
        carry.escaped = false;
        return 1;
    }
    return 0;
}

U32 zMrIPlayerCarry::PickedUpCB(xAnimTransition*, xAnimSingle*)
{
    carry.orientToPlayer = false;
    xVec3Init(&carry.objScale, 1.0f, 1.0f, 1.0f);
    if (carry.grabbed) {
        zEntEvent(player, carry.grabbed, eEventCarried);
    }
    return 0;
}

U32 zMrIPlayerCarry::GrabKillIdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerIdle* idle = (zPlayerIdle*)tran->Dest->CallbackData;
    return idle->IdleNormalCheck(tran, anim) && (!carry.grabbed || !xEntIsVisible(carry.grabbed));
}

U32 zMrIPlayerCarry::GrabKillIdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerIdle* idle = (zPlayerIdle*)tran->Dest->CallbackData;
    return idle->IdleEnemyCheck(tran, anim) && (!carry.grabbed || !xEntIsVisible(carry.grabbed));
}

U32 zMrIPlayerCarry::GrabKillWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerWalk* walk = (zPlayerWalk*)tran->Dest->CallbackData;
    return walk->WalkNormalCheck(tran, anim) && (!carry.grabbed || !xEntIsVisible(carry.grabbed));
}

U32 zMrIPlayerCarry::GrabKillWalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerWalk* walk = (zPlayerWalk*)tran->Dest->CallbackData;
    return walk->WalkEnemyCheck(tran, anim) && (!carry.grabbed || !xEntIsVisible(carry.grabbed));
}

U32 zMrIPlayerCarry::GrabKillRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerRun* run = (zPlayerRun*)tran->Dest->CallbackData;
    return run->RunNormalCheck(tran, anim) && GrabbedObjectKilled();
}

U32 zMrIPlayerCarry::GrabKillRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerRun* run = (zPlayerRun*)tran->Dest->CallbackData;
    return run->RunEnemyCheck(tran, anim) && GrabbedObjectKilled();
}

bool zMrIPlayerCarry::GrabbedObjectKilled()
{
    return !carry.grabbed || !xEntIsVisible(carry.grabbed);
}

void zMrIPlayerCarry::End()
{
    if (GrabbedObjectKilled()) {
        RemoveCarriedObject();
    } else {
        DoDrop();
    }

    player->setThrowTarget(NULL);
}

void zMrIPlayerCarry::GetThrowTargets()
{
    const xVec3* newTarget = NULL;
    xEnt* newTargetEnt = NULL;

    if (!carry.dontTarget) {
        zThrowableSystemTarget targets[MAX_THROW_TARGETS];
        S32 numTargets = zThrowableSystemFindTargets(player, carry.grabbed, (xVec3*)&player->model->Mat->at, targets, carry.throwTarget, MAX_THROW_TARGETS);
        S32 currentTarget = 0;

        if (numTargets > 0) {
            xRay3 ray;
            xVec3Copy(&ray.origin, &player->frame->mat.pos);
            ray.origin.y += 1.5f;
            ray.min_t = 0.0f;

            for (S32 i = 0; i < 6 && currentTarget < numTargets; i++) {
                if (!targets[currentTarget].ent) {
                    newTarget = targets[currentTarget].target;
                    break;
                }

                xVec3Sub(ray.dir, *targets[currentTarget].target, ray.origin);
                ray.max_t = xVec3Normalize(&ray.dir, &ray.dir);
                ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

                xCollis collisionRecord;
                collisionRecord.flags = k_HIT_IGNORE_INVISIBLE;
                collisionRecord.dist = HUGE;
                collisionRecord.optr = NULL;
                collisionRecord.mptr = NULL;

                xRayHitsSceneFlags(globals.sceneCur, &ray, &collisionRecord, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV);

                xEnt* hitEnt = (xEnt*)collisionRecord.optr;
                if (!(collisionRecord.flags & k_HIT_IT) || hitEnt == targets[currentTarget].ent) {
                    newTarget = targets[currentTarget].target;
                    newTargetEnt = (xEnt*)targets[currentTarget].ent;
                    break;
                }

                currentTarget++;
            }
        }
    }

    if (carry.grabbed->id != HASH_HEFTY_IRON_OBJ) {
        if (!newTarget || !player->IsHumanControlled()) {
            if (carry.currentTarget) {
                zReticle_ActiveOff();
            }
        } else {
            xVec3 reticle_pos = *newTarget;
            if (newTargetEnt) {
                xSphere s;
                xBoundGetSphere(s, newTargetEnt->bound);

                xVec3 dir;
                xVec3Sub(dir, globals.cam->mat.pos, newTargetEnt->frame->mat.pos);
                dir.normalize();
                dir.y = 0.0f;
                reticle_pos.AddScale(dir, s.r);
            }

            if (carry.currentTarget != newTarget) {
                zReticle_NewActive(&reticle_pos, 1.5f);
            } else {
                zReticle_MoveActive(&reticle_pos, 1.5f);
            }
        }
    }

    carry.currentTarget = newTarget;
    carry.throwTarget = newTargetEnt;
}

bool zMrIPlayerCarry::ExtraCarrySphere()
{
    return carry.grabbed && IsStaticCarry(carry.grabbed);
}

void zMrIPlayerCarry::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    xAnimSingle* single = player->model->Anim->Single;
    xAnimState* state = single->State;
    bool skipAbsControl = false;

    if (carry.grabTarget) {
        if (state->ID != HASH_CarryPickup01 && state->ID != HASH_CarryThrow01) {
            carry.grabTarget = FALSE;
        } else {
            frame->mode &= ~k_XENT_SET_DPOS;
            F32 diffAngle = carry.targetRot - frame->rot.angle;
            if (diffAngle > M_PI)
                diffAngle -= 2.0f * M_PI;
            else if (diffAngle < -M_PI)
                diffAngle = 2.0f * M_PI + diffAngle;

            frame->drot.angle = 4.0f * diffAngle * dt;
            frame->mode |= k_XENT_SET_DROT;

            if (xabs(frame->drot.angle) < 0.006f) {
                if (xabs(diffAngle) > 0.006f) {
                    if (diffAngle > 0.0f)
                        diffAngle = 0.006f;
                    else
                        diffAngle = -0.006f;
                }
                frame->drot.angle = diffAngle;
            }

            F32 atime = single->Time;
            if (carry.grabLerpLast < carry.grabLerpMax && atime > carry.grabLerpMin && carry.grabLerpMax > carry.grabLerpMin) {
                F32 lerp = (MIN(carry.grabLerpMax, atime) - MAX(carry.grabLerpMin, carry.grabLerpLast)) / (carry.grabLerpMax - carry.grabLerpMin);
                frame->setDpos().x = -lerp * carry.grabOffset.x;
                frame->setDpos().z = -lerp * carry.grabOffset.z;
                frame->mode |= k_XENT_SET_DPOS;
                carry.grabLerpLast = atime;
            }

            skipAbsControl = true;
        }
    }

    if (!skipAbsControl) {
        player->AbsControl(player->GetPlayerInput().stick1.x, player->GetPlayerInput().stick1.y, dt);
    }

    player->HandleMovement(s, dt, frame);
}

void zMrIPlayerCarry::Setup()
{
    grab_dust_config = zFX::light_dust::default_config;
    grab_dust_config.b = 105;
    grab_dust_config.g = 105;
    grab_dust_config.glow = 0.4f;
    grab_dust_config.gravity = 7.0f;
    grab_dust_config.max_rot = 2.0f;
    grab_dust_config.max_size = 0.35f;
    grab_dust_config.min_life = 0.6f;
    grab_dust_config.min_rot = -2.0f;
    grab_dust_config.r = 105;
    grab_dust_config.size_delta = 0.4f;
    grab_dust_config.slow = 15.0f;
    grab_dust_config.velocity_min = 6.0f;
    grab_dust_config.velocity_max = 6.0f;
    grab_dust_config.emit_rate = 100.0f;

    total_grab_dust_time = 1.0f;
    pickupSmall = xSndMgrGetSoundGroup(xStrHash("PickupSmall"));
    throwSmall = xSndMgrGetSoundGroup(xStrHash("ThrowSmall"));
    pickupMed = xSndMgrGetSoundGroup(xStrHash("PickupMedium"));
    throwMed = xSndMgrGetSoundGroup(xStrHash("ThrowMedium"));
    pickupLarge = xSndMgrGetSoundGroup(xStrHash("PickupLarge"));
    throwLarge = xSndMgrGetSoundGroup(xStrHash("ThrowLarge"));

    carry.grabLerpMin = 0.0f;
    carry.grabLerpMax = 0.2f;
}

void zMrIPlayerCarry::Reset()
{
    carry.grabbed = NULL;
    carry.animCode = 0;
    carry.grabTarget = FALSE;
    carry.throwTarget = NULL;
    carry.currentTarget = NULL;
    carry.dontTarget = false;
    carry.destroyed = false;
    carry.escaped = false;
    grabFound = NULL;
    grabFailed = false;
    tossObject = NULL;
}

void zMrIPlayerCarry::Begin()
{
    carry.grabbed = grabFound;

    if (grabFound->baseType == eBaseTypeNPC) {
        zOneLinerSystemPlay(player, (zOneLinerTypes)43);
    } else {
        zOneLinerSystemPlay(player, (zOneLinerTypes)44);
    }

    switch (carry.grabbed->bound.type) {
    case k_XBOUNDTYPE_SPHERE:
        carry.radius = carry.grabbed->bound.sph.r;
        break;
    case k_XBOUNDTYPE_BOX:
    case k_XBOUNDTYPE_OBB:
    {
        F32 tx = carry.grabbed->bound.box.box.upper.x - carry.grabbed->bound.box.box.lower.x;
        // BUG: upper.y and upper.z swapped
        F32 ty = carry.grabbed->bound.box.box.upper.z - carry.grabbed->bound.box.box.lower.y;
        F32 tz = carry.grabbed->bound.box.box.upper.y - carry.grabbed->bound.box.box.lower.z;
        carry.radius = MIN3(tx, ty, tz);
        break;
    }
    }

    carry.currentTarget = NULL;
    carry.throwTarget = NULL;

    if (grabFound->baseType == eBaseTypeRubbleChunk)
        carry.grabbedModelID = grabFound->model->modelID;
    else
        carry.grabbedModelID = grabFound->asset->modelInfoID;

    carry.physicsTranslation.assign(0.0f);
    carry.grabTarget = TRUE;
    carry.grabYclear = FALSE;
    carry.lerpedIn = FALSE;
    zEntEvent(grabFound, eEventPickup);

    if (carry.grabbed->baseType != eBaseTypeNPC && carry.grabbed->baseType != eBaseTypeBoulder) {
        xBaseDisable(carry.grabbed);
    } else if (carry.grabbed->baseType == eBaseTypeNPC) {
        ((zNPC::zNPCCommon*)carry.grabbed)->manager.carry(player);
    }

    zThrowableProperty* props = zThrowableSystemGetProperty(carry.grabbedModelID);
    U32 throwFlags = props->flags;

    UpdateCarryAnimCode();
    switch (carry.animCode) {
    case HASH_Small:
        if (pickupSmall != ISND_INVALID_SND_GROUP_HANDLE)
            xSndMgrPlay(pickupSmall, 0, NULL);
        break;
    case HASH_Large:
        if (pickupLarge != ISND_INVALID_SND_GROUP_HANDLE)
            xSndMgrPlay(pickupLarge, 0, NULL);
        break;
    case HASH_Medium:
    default:
        if (pickupMed != ISND_INVALID_SND_GROUP_HANDLE) {
            xSndMgrPlay(pickupMed, 0, NULL);
        }
    }

    if (grabFound->baseType == eBaseTypeBoulder) {
        carry.targetRot = xatan2(grabFound->bound.sph.center.x - player->frame->mat.pos.x, grabFound->bound.sph.center.z - player->frame->mat.pos.z);
    } else {
        carry.targetRot = xatan2(grabFound->model->Mat->pos.x - player->frame->mat.pos.x, grabFound->model->Mat->pos.z - player->frame->mat.pos.z);
    }

    if (grabFound->baseType == eBaseTypeNPC) {
        grabFound->chkby &= (U8)~k_XENT_COLLTYPE_PC;
        grab_dust_time = 0.0f;
        zCombo_Add(0.0f, eComboType_NonDecreasing);
    } else {
        grab_dust_time = total_grab_dust_time;
    }

    carry.grabLerpLast = 0.0f;

    GrabCarryBeforeEnter(player->model->Anim, player->model->Anim->Single->State);

    xAnimState* stat = xAnimTableGetState(player->model->Anim->Table, "CarryPickup01X");
    if (stat) {
        if (grabFound->baseType == eBaseTypeNPC) {
            zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)grabFound;
            carry.grabOffset.x = 0.0f;
            carry.grabOffset.y = 0.0f;
            carry.grabOffset.z = 0.0f;

            xVec3Copy(&carry.spin.pos, (xVec3*)&grabFound->model->Mat->pos);

            carry.startRot = M_PI + xatan2(npc->model->Mat->at.x, npc->model->Mat->at.z);
            carry.startRot = xDangleClamp(carry.startRot);
            if (carry.startRot > carry.targetRot + M_PI) {
                carry.startRot -= 2.0f * M_PI;
            } else if (carry.startRot < carry.targetRot - M_PI) {
                carry.startRot += 2.0f * M_PI;
            }

            carry.orientToPlayer = npc->player_orient_carry();
            xVec3Init(&carry.objScale, 1.0f, 1.0f, 1.0f);
        } else {
            if (stat->BeforeEnter) {
                stat->BeforeEnter(player->model->Anim, stat, player);
            }

            xVec3 tmptran;
            xQuat tmpquat;
            xMat4x3 objMat, targetMat;
            iAnimEval(stat->Data->RawData[0], 0.03336667f, 1, &tmptran, &tmpquat);
            xQuatToMat(&tmpquat, &objMat);
            objMat.pos = tmptran;
            xMat3x3Rot(&targetMat, &g_Y3, carry.targetRot);
            targetMat.pos = player->frame->mat.pos;
            xMat4x3Mul(&objMat, &objMat, &targetMat);
            if (grabFound->baseType == eBaseTypeBoulder) {
                xEntBoulder* boul = (xEntBoulder*)grabFound;
                F32 rsqr = xsqr(boul->bound.sph.r);
                F32 restHeight = rsqr - 0.3f;
                if (restHeight > 0.0f) {
                    restHeight = xsqrt(restHeight);
                } else {
                    restHeight = 0.0f;
                }

                carry.grabOffset.Sub(objMat.pos, grabFound->bound.sph.center);
                carry.grabOffset.y += restHeight;
            } else {
                carry.grabOffset.Sub(objMat.pos, *(xVec3*)&grabFound->model->Mat->pos);
            }
        }
    } else {
        carry.grabOffset = xVec3::m_Null;
    }

    if (IsStaticCarry(carry.grabbed)) {
        xMat3x3Rot(&carry.spin, &g_Y3, -carry.targetRot);
        xMat3x3Mul(&carry.spin, (xMat3x3*)grabFound->model->Mat, &carry.spin);
        carry.spin.pos = xVec3::m_Null;
    }

    xQuatFromMat(&carry.startQuat, &carry.spin);

    if (throwFlags & 0x1) {
        xMat4x3& model_mat = *(xMat4x3*)grabFound->model->Mat;
        if (model_mat.up.y < 0.0f) {
            xQuatFromAxisAngle(&carry.endQuat, &xVec3::m_UnitAxisX, M_PI);
            carry.spin.pos.y = grabFound->bound.box.box.upper.y;
        } else {
            xQuatIdent(&carry.endQuat);
            carry.spin.pos.y = -grabFound->bound.box.box.lower.y;
        }

        carry.spin.pos.y *= xVec3Length(&grabFound->bound.mat->at);
        carry.orientToPlayer = true;
        xMat3x3GetScale(&model_mat, &carry.objScale);
    } else if (throwFlags & 0x2) {
        xMat4x3& model_mat = *(xMat4x3*)grabFound->model->Mat;
        xVec3 cross, prefer_up;
        xMat3x3RMulVec(&prefer_up, &model_mat, &props->preferUp);

        cross.cross_ypos(prefer_up);
        F32 len = cross.length2();
        if (len > xsqr(0.0001f)) {
            carry.orientToPlayer = true;
            xMat3x3GetScale(&model_mat, &carry.objScale);
            len = xsqrt(len);
            F32 turnAng = xrmod(M_PI + xatan2(len, prefer_up.y)) - M_PI;
            cross /= len;

            xMat3x3 rot_mat;
            xMat3x3Rot(&rot_mat, &cross, turnAng);
            xMat3x3 end_mat;
            xMat3x3Mul(&end_mat, &model_mat, &rot_mat);
            xQuatFromMat(&carry.endQuat, &end_mat);
        }

        carry.spin.pos = props->preferOffset;
    }

    grabFound = NULL;
}

void zMrIPlayerCarry::UpdateCarryAnimCode()
{
    if (carry.grabbed->baseType != eBaseTypeNPC) {
        carry.animCode = zThrowableSystemGetAnimCode(carry.grabbedModelID);
    } else {
        carry.animCode = ((zNPC::zNPCCommon*)carry.grabbed)->get_throw_anim_code();
    }
}

void zMrIPlayerCarry::RemoveCarriedObject()
{
    if (carry.grabbed) {
        carry.lastStaticCarry = IsStaticCarry(carry.grabbed);
        if (carry.grabbed->baseType != eBaseTypeNPC) {
            xBaseEnable(carry.grabbed);
        }
        carry.grabbed->chkby |= k_XENT_COLLTYPE_PC;
        carry.grabbed->penby |= k_XENT_COLLTYPE_PC;
        carry.grabbed = NULL;
    }

    zReticle_ActiveOff();
}

void zMrIPlayerCarry::DoDrop()
{
    if (carry.grabbed) {
        zReticle_ActiveOff();
        if (IsStaticCarry(carry.grabbed) && StillCarried(carry.grabbed)) {
            zThrowableSystemDrop(carry.grabbed, (xVec3*)&player->model->Mat->at);
        }
        zEntEvent(player, carry.grabbed, eEventDrop);
        RemoveCarriedObject();
        carry.throwTarget = NULL;
        carry.currentTarget = NULL;
        player->setThrowTarget(NULL);
    }
}

void zMrIPlayerCarry::DoThrow()
{
    if (!carry.grabbed) {
        return;
    }

    if (StillCarried(carry.grabbed)) {
        xVec3 throwVelocity;
        if (carry.currentTarget) {
            zThrowableSystemLaunchPoint(player, carry.grabbed, carry.throwTarget, carry.currentTarget, &carry.targetVelocity, player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Distance), &throwVelocity);
        } else {
            zThrowableSystemLaunchDirection(player, carry.grabbed, (xVec3*)&player->model->Mat->at, player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Distance), &throwVelocity);
        }

        if (carry.grabbed->baseType == eBaseTypeNPC) {
            zOneLinerSystemPlay(player, (zOneLinerTypes)45);

            zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)carry.grabbed;
            if (carry.throwTarget) {
                F32 toParam[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
                zEntEvent(player, npc, eEventThrown, toParam, carry.throwTarget, carry.throwTarget->id);
            } else {
                zEntEvent(player, npc, eEventThrown);
            }

            zCombatDamageInfo damageInfo = zCombatDamageInfo(player, szMrIHitPoints_Throw[player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Distance)], zHS_THROW, zHT_GENERAL, throwVelocity, xVec3::m_Null, xVec3::m_Null);
            npc->damage(damageInfo);
        } else {
            zOneLinerSystemPlay(player, (zOneLinerTypes)46);
            xBaseEnable(carry.grabbed);
            zEntEvent(player, carry.grabbed, eEventThrown);
        }
    }

    switch (carry.animCode) {
    case HASH_Small:
        if (throwSmall != ISND_INVALID_SND_GROUP_HANDLE)
            xSndMgrPlay(throwSmall, 0, NULL);
        break;
    case HASH_Large:
        if (throwLarge != ISND_INVALID_SND_GROUP_HANDLE)
            xSndMgrPlay(throwLarge, 0, NULL);
        break;
    case HASH_Medium:
    default:
        if (throwMed != ISND_INVALID_SND_GROUP_HANDLE) {
            xSndMgrPlay(throwMed, 0, NULL);
        }
    }

    RemoveCarriedObject();
    carry.throwTarget = NULL;
    carry.currentTarget = NULL;
    player->setThrowTarget(NULL);
}

void zMrIPlayerCarry::TryGrab()
{
    U32 zscNumEnts = 0;
    xEnt* zscEnts[MAX_CARRY_OBJECTS];
    xSphere normSphere, lowSphere;

    xVec3 offset = { 0.0f, 1.0f, 0.9f };
    player->GetBonePos(&normSphere.center, 1, &offset, (xMat4x3*)player->model->Mat);

    normSphere.r = 1.25f;
    xVec3Copy(&lowSphere.center, &normSphere.center);
    lowSphere.r = 1.25f;

    xBound normBound;
    xBoundFromSphere(normBound, normSphere);
    xQuickCullForBound(&normBound.qcd, &normBound);
    xBound lowBound;
    xBoundFromSphere(lowBound, lowSphere);
    xQuickCullForBound(&lowBound.qcd, &lowBound);

    xQuickCullMerge(&normBound.qcd, &normBound.qcd, &lowBound.qcd);

    grab_collide_callback cb(player, zscNumEnts, zscEnts);
    xGridCheckBound(colls_grid, normBound, normBound.qcd, cb);
    xGridCheckBound(colls_oso_grid, normBound, normBound.qcd, cb);
    xGridCheckBound(npcs_grid, normBound, normBound.qcd, cb);

    F32 bestDot = -1.0f;
    xEnt* bestEnt = NULL;

    for (U32 i = 0; i < zscNumEnts; i++) {
        xEnt* grabent = zscEnts[i];

        if (!xBoundHitsBound(normBound, grabent->bound)) {
            continue;
        }

        xVec3 center;
        xBoundGetCenter(&grabent->bound, &center);

        if (grabent->baseType != eBaseTypeNPC && center.y < player->frame->mat.pos.y - 0.2f) {
            continue;
        }

        if (!grabent->model || !xEntIsVisible(grabent) || !(grabent->moreFlags & k_MORE_FLAGS_THROWABLE) || grabent->driving_count) {
            continue;
        }

        if (grabent->baseType == eBaseTypeNPC) {
            zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)grabent;
            if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Distance) == 0 && !npc->IsFrozen()) {
                continue;
            }

            if (!npc->grabbable(eGrabTypeElastigirl)) {
                continue;
            }
        }

        if (!grabent->model) {
            continue;
        }

        if (grabent->driving_count) {
            continue;
        }

        xVec3 disp;
        xVec3Sub(&disp, xBoundCenter(&grabent->bound), xBoundCenter(&player->bound));
        F32 dist = xVec3Length(&disp);
        if (dist > 2.5f) {
            continue;
        }

        if (dist > EPSILON) {
            xVec3SMulBy(&disp, 1.0f / dist);

            xRay3 ray;
            xCollis rayCollis;
            rayCollis.flags = 0;
            xVec3Copy(&ray.origin, xBoundCenter(&player->bound));
            xVec3Copy(&ray.dir, &disp);
            ray.min_t = 0.0f;
            ray.max_t = dist;
            ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

            xRayHitsSceneFlags(globals.sceneCur, &ray, &rayCollis, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);

            if (rayCollis.flags & k_HIT_IT) {
                if (rayCollis.optr != grabent) {
                    continue;
                }
            }
        }

        F32 newDot = xVec3Dot(&disp, (xVec3*)&player->model->Mat->at);
        // BUG: bestDot is never updated
        if (bestDot < newDot) {
            bestEnt = grabent;
        }
    }

    grabFound = bestEnt;

    if (grabFound && IsStaticCarry(grabFound) && grabFound->driver) {
        grabFound->driver->driving_count--;
        grabFound->driver = NULL;
    }

    if (!grabFound)
        grabFailed = true;
}

void zMrIPlayerCarry::GrabCarryBeforeEnter(xAnimPlay* play, xAnimState* state)
{
    SetMultifileFromCode(play, state, GetAnimCode());
}

U32 zMrIPlayerCarry::GrabThrowCB(xAnimTransition*, xAnimSingle*)
{
    player->setThrowTarget(carry.currentTarget);

    F32 angle;
    if (carry.currentTarget) {
        angle = zThrowableSystemGetLaunchPointAngle(player, carry.grabbed, carry.throwTarget, carry.currentTarget, &carry.targetVelocity);
    } else {
        angle = zThrowableSystemGetLaunchDirAngle();
    }

    player->model->Anim->Single->BilinearLerp[0] = CLAMP(angle / M_PI_4, 0.0f, 1.0f);
    return 0;
}

void zMrIPlayerCarry::Update(F32 dt)
{
    player->DefaultUpdate(dt, false);
}

void zMrIPlayerCarry::EndUpdate(F32 dt)
{
    player->DefaultEndUpdate(dt);

    if (carry.grabbed) {
        UpdateGrabObject(dt);
    }
}

void zMrIPlayerCarry::UpdateGrabObject(F32 dt)
{
    if (!StillCarried(carry.grabbed)) {
        RemoveCarriedObject();
        return;
    }

    grab_dust_time -= dt;
    if (grab_dust_time > 0.0f && grab_dust_time < 0.3f) {
        zFX::light_dust::emit(xEntGetFrame(carry.grabbed)->pos, g_Y3, grab_emit_remaining, g_O3, dt, &grab_dust_config);
    }

    char tmpStateName[256];
    xAnimSingle* playerAnim = player->model->Anim->Single;
    zNPC::zNPCCommon* npc;
    bool finishedAnimation = false;
    carry.grabbed->penby &= (U8)~k_XENT_COLLTYPE_PC;
    carry.grabbed->chkby &= (U8)~k_XENT_COLLTYPE_PC;

    strcpy(tmpStateName, playerAnim->State->Name);
    strcat(tmpStateName, "X");
    xAnimState* itemAnim = xAnimTableGetState(player->model->Anim->Table, tmpStateName);

    if (!IsStaticCarry(carry.grabbed)) {
        npc = (zNPC::zNPCCommon*)carry.grabbed;
        if (!npc->model) {
            RemoveCarriedObject();
            return;
        }

        xAnimSingle* pcSingle = player->model->Anim->Single;
        xAnimSingle* npcSingle = npc->model->Anim->Single;
        if (strcmp(pcSingle->State->Name, npcSingle->State->Name + 5) == 0) {
            npcSingle->Time = pcSingle->Time;
            npcSingle->CurrentSpeed = pcSingle->CurrentSpeed;
        }

        F32 currLerp = pcSingle->Time / carry.grabLerpMax;
        S32 rightState = strcmp(npcSingle->State->Name, "CA_T_CarryPickup01") == 0;
        if (!rightState && !carry.lerpedIn) {
            currLerp = 0.0f;
        }

        if ((rightState || !carry.lerpedIn) && currLerp < 1.0f) {
            F32 currRot = currLerp * (carry.targetRot - carry.startRot) + carry.startRot;
            xMat3x3Rot((xMat3x3*)npc->model->Mat, &g_Y3, M_PI + currRot);
            xVec3SMul((xVec3*)&npc->model->Mat->pos, &carry.spin.pos, 1.0f - currLerp);
            ((xVec3*)&npc->model->Mat->pos)->AddScale(*(xVec3*)&player->model->Mat->pos, currLerp);
        } else {
            carry.lerpedIn = TRUE;
            xVec3Inv((xVec3*)&npc->model->Mat->right, (xVec3*)&player->model->Mat->right);
            xVec3Copy((xVec3*)&npc->model->Mat->up, (xVec3*)&player->model->Mat->up);
            xVec3Inv((xVec3*)&npc->model->Mat->at, (xVec3*)&player->model->Mat->at);
            xVec3Copy((xVec3*)&npc->model->Mat->pos, (xVec3*)&player->model->Mat->pos);
        }

        if (npc->frame) {
            xMat4x3Copy(&npc->frame->mat, (xMat4x3*)npc->model->Mat);
        }

        finishedAnimation = npc->manager.getCarryBehavior()->inAnimState(HASH_CA_T_CarryThrow01, 0.0f, NULL) && npc->manager.getCarryBehavior()->hasAnimEnded(NULL);

        if (carry.grabbed->baseType == eBaseTypeNPC && ((zNPC::zNPCCommon*)carry.grabbed)->ShouldEscapeGrab()) {
            carry.escaped = true;
            return;
        }
    } else {
        if (carry.grabbed->baseType == eBaseTypeBoulder) {
            xEntBoulder* boul = (xEntBoulder*)carry.grabbed;
            xVec3Init(&boul->vel, 0.0f, 0.0f, 0.0f);
            boul->angVel = 0.0f;
        }

        if (itemAnim) {
            if (itemAnim->BeforeEnter) {
                itemAnim->BeforeEnter(player->model->Anim, itemAnim, this);
            }

            xVec3 tmptran;
            xQuat tmpquat;
            F32 time = 0.03336667f + player->model->Anim->Single->Time;
            xAnimFileEval(itemAnim->Data, time, player->model->Anim->Single->BilinearLerp, 1, &tmptran, &tmpquat);
            xAnimSingle* single = player->model->Anim->Single;
            if (single->Blend && single->Blend->State) {
                strcpy(tmpStateName, single->Blend->State->Name);
                strcat(tmpStateName, "X");
                xAnimState* blendState = xAnimTableGetState(player->model->Anim->Table, tmpStateName);

                if (blendState) {
                    if (blendState->BeforeEnter) {
                        blendState->BeforeEnter(player->model->Anim, blendState, this);
                    }

                    xQuat blendquat;
                    xVec3 blendtran;
                    xAnimFileEval(blendState->Data, 0.03336667f + single->Blend->Time, single->Blend->BilinearLerp, 1, &blendtran, &blendquat);

                    iAnimBlend(single->BlendFactor, single->Tran->BlendRecip, single->Tran->BlendOffset, NULL, 1, &blendtran, &blendquat, &tmptran, &tmpquat, &tmptran, &tmpquat);
                }
            }

            xMat4x3 objMat;
            tmpquat.s = -tmpquat.s;

            xQuatToMat(&tmpquat, &objMat);
            objMat.pos = tmptran;

            finishedAnimation = time >= itemAnim->Data->Duration * itemAnim->Speed;

            xVec3 rotatedLC;
            xEntBoulder* boul = NULL;
            F32 restHeight;
            if (carry.grabbed->baseType == eBaseTypeBoulder) {
                boul = (xEntBoulder*)carry.grabbed;
                xMat3x3RMulVec(&rotatedLC, (xMat4x3*)boul->model->Mat, &boul->localCenter);

                F32 rsqr = xsqr(boul->bound.sph.r);
                restHeight = rsqr - 0.3f;
                if (restHeight > 0.0f) {
                    restHeight = xsqrt(restHeight);
                } else {
                    restHeight = 0.0f;
                }
            }

            if (carry.grabTarget) {
                xMat4x3 targetMat;
                xMat3x3Rot(&targetMat, &g_Y3, carry.targetRot);
                targetMat.pos = player->frame->mat.pos;
                xMat4x3Mul(&objMat, &objMat, &targetMat);

                if (carry.grabLerpMin < carry.grabLerpMax && carry.grabLerpLast < carry.grabLerpMax) {
                    F32 lerp = (carry.grabLerpLast - carry.grabLerpMin) / (carry.grabLerpMax - carry.grabLerpMin);

                    if (lerp <= 0.0f) {
                        objMat.pos.x -= carry.grabOffset.x;
                        objMat.pos.z -= carry.grabOffset.z;
                    } else {
                        objMat.pos.x -= carry.grabOffset.x * (1.0f - lerp);
                        objMat.pos.z -= carry.grabOffset.z * (1.0f - lerp);
                    }
                }
            } else {
                xMat4x3Mul(&objMat, &objMat, &player->frame->mat);
            }

            if (player->model->Anim->Single->State->Data->FileFlags & (AnimFile_PhysicsX | AnimFile_PhysicsY | AnimFile_PhysicsZ | AnimFile_PhysicsYaw)) {
                carry.physicsTranslation.AddSub(player->frame->mat.pos, player->frame->oldmat.pos);
            }
            objMat.pos -= carry.physicsTranslation;

            if (carry.orientToPlayer) {
                F32 lerp = (carry.grabLerpLast - carry.grabLerpMin) / (carry.grabLerpMax - carry.grabLerpMin);
                lerp = MIN(1.0f, lerp);
                lerp = MAX(0.0f, lerp);

                xQuat orient;
                xQuatSlerp(&orient, &carry.startQuat, &carry.endQuat, lerp);
                xQuatToMat(&orient, &carry.spin);
                xMat3x3MulScale(&carry.spin, &carry.spin, &carry.objScale);
            }

            xMat4x3Mul(&objMat, &carry.spin, &objMat);

            if (carry.grabTarget) {
                if (!carry.grabYclear) {
                    if (!carry.grabbed->model) {
                        RemoveCarriedObject();
                        return;
                    }

                    F32 bottom;
                    if (carry.grabbed->baseType == eBaseTypeBoulder) {
                        bottom = boul->model->Mat->pos.y + rotatedLC.y - restHeight;
                    } else {
                        bottom = carry.grabbed->model->Mat->pos.y;
                    }

                    if (bottom > objMat.pos.y) {
                        objMat.pos.y = bottom;
                    } else {
                        carry.grabYclear = 1;
                    }
                }
            }

            if (carry.grabbed->baseType == eBaseTypeBoulder) {
                objMat.pos.y += restHeight;
                xVec3Copy(&boul->bound.sph.center, &objMat.pos);
                xMat3x3RMulVec(&rotatedLC, &objMat, &boul->localCenter);
                xVec3SubFrom(&objMat.pos, &rotatedLC);
            }

            if (carry.grabbed->model) {
                xVec3 old_center;
                xBoundGetCenter(&carry.grabbed->bound, &old_center);
                xMat4x3& model_mat = *(xMat4x3*)carry.grabbed->model->Mat;
                model_mat = objMat;

                if (carry.grabbed->frame) {
                    carry.grabbed->frame->mat = model_mat;
                }

                carry.grabbed->bupdate(carry.grabbed, &objMat.pos);

                if (carry.grabbed->baseType == eBaseTypeNPC && ((zNPC::zNPCCommon*)carry.grabbed)->ShouldEscapeGrab()) {
                    carry.escaped = true;
                    return;
                }

                if (IsStaticCarry(carry.grabbed) && (xEntGetAnimFlags(player) & 0x8000)) {
                    xVec3 new_center;
                    xBoundGetCenter(&carry.grabbed->bound, &new_center);

                    xSweptSphere sws(old_center, new_center, carry.radius, 0);
                    sws.xEntFilterFlags |= 0x1;

                    U32 old_filter_flags = xClumpColl_SetFilterFlags(0, 0xc, 0xc);
                    S32 result = xSweptSphereToScene(&sws, globals.sceneCur, carry.grabbed, k_XENT_COLLTYPE_PC, 0);
                    xClumpColl_RestoreFilterFlags(old_filter_flags);

                    if (result) {
                        xEnt* grabbed = carry.grabbed;
                        xSweptSphereGetResults(&sws);

                        xVec3 velocity;
                        xVec3Sub(velocity, sws.end, sws.start);
                        xVec3ScaleC(velocity, 1.0f / dt);

                        if (zThrowableSystemHandleCollision(zThrowableSystemGetProperty(grabbed->asset->modelInfoID), grabbed, (xEnt*)sws.optr, &sws.worldPos, &sws.worldContact, &velocity, player->GetUpgradeLevel(ezCommonPlayerUpgradeType_Distance))) {
                            if (carry.grabbed) {
                                carry.lastStaticCarry = IsStaticCarry(carry.grabbed);
                                carry.grabbed = NULL;
                            }

                            zReticle_ActiveOff();
                            carry.destroyed = true;
                            return;
                        }
                    }
                }

                xModelEval(carry.grabbed->model);
                RwMatrixUpdate(carry.grabbed->model->Mat);
                if (carry.grabbed->baseType == eBaseTypeStatic) {
                    zEntSimpleObj_MoveUpdate((zEntSimpleObj*)carry.grabbed);
                }
            } else {
                RemoveCarriedObject();
            }
        } else {
            RemoveCarriedObject();
        }
    }

    S32 in_throwing_anim = playerAnim->State->ID == HASH_CarryThrow01;
    if (carry.grabbed) {
        if (in_throwing_anim) {
            if (carry.grabbed->id != HASH_HEFTY_IRON_OBJ && carry.currentTarget) {
                zReticle_MoveActive(carry.currentTarget, 1.5f);
            }
        } else {
            xEnt* oldTargetEnt = carry.throwTarget;
            GetThrowTargets();

            if (oldTargetEnt) {
                if (carry.throwTarget == oldTargetEnt) {
                    carry.targetVelocity.ScaleDiff(*carry.currentTarget, carry.targetLastPosition, 1.0f / dt);
                } else {
                    carry.targetVelocity = g_O3;
                }
            }

            if (carry.currentTarget) {
                carry.targetLastPosition = *carry.currentTarget;
            }
        }
    }

    if (in_throwing_anim && finishedAnimation) {
        if (carry.grabbed) {
            carry.grabbed->penby |= k_XENT_COLLTYPE_PC;
            carry.grabbed->chkby |= k_XENT_COLLTYPE_PC;
        }

        DoThrow();
    }
}

void zMrIPlayerCarriedHit::AddStates(xAnimTable* table)
{
    NewState(table, "CarriedHit01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarriedHit02", AnimState_EndTransition, 0x1C, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
}

void zMrIPlayerCarriedHit::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Idle, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, GetTransitionString());
}

void zMrIPlayerCarriedHit::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 2000, 0.0f, 0, 0);
}

void zMrIPlayerCarriedHit::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "CarriedHit01", anCarriedHitAnyCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "CarriedHit02", anCarriedHitRunCheck, priority + 100, blend, flags, userFlags);
}

U32 zMrIPlayerCarriedHit::CarriedHitAnyCheck(xAnimTransition*, xAnimSingle*)
{
    zMrIPlayerCarry* carry = (zMrIPlayerCarry*)manager->GetAction(ezMrIPlayerActions_Carry);
    return carry->GetGrabbed() && player->currentHitType != zCommonPlayer::eHitType_None && !player->IsDead();
}

U32 zMrIPlayerCarriedHit::CarriedHitRunCheck(xAnimTransition*, xAnimSingle*)
{
    zMrIPlayerCarry* carry = (zMrIPlayerCarry*)manager->GetAction(ezMrIPlayerActions_Carry);
    return carry->GetGrabbed() && player->GetSpeed() && !player->IsDead() &&
           (player->currentHitType == zCommonPlayer::eHitType_FrontGround || player->currentHitType == zCommonPlayer::eHitType_BackGround);
}

void zMrIPlayerCarriedHit::GrabCarryBeforeEnter(xAnimPlay* play, xAnimState* state)
{
    SetMultifileFromCode(play, state, ((zMrIPlayerCarry*)manager->GetAction(ezMrIPlayerActions_Carry))->GetAnimCode());
}

void zMrIPlayerGrabWhif::AddStates(xAnimTable* table)
{
    NewState(table, "GrabWhif01", AnimState_EndTransition, 0xD);
}

void zMrIPlayerGrabWhif::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "GrabWhif01", 1000, 0.15f);
    ((zMrIPlayerCarry*)manager->GetAction(ezMrIPlayerActions_Carry))->AddWhifTransitionsFrom(table, "GrabWhif01");
}

void zMrIPlayerGrabWhif::Update(F32 dt)
{
    player->model->Anim->Single->BilinearLerp[0] = 2.0f * player->walkLerp;
    player->DefaultUpdate(dt, false);
}

void zMrIPlayerGrabWhif::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 900, 0.15f, 0, 0);
}

void zMrIPlayerGrabWhif::AddPunchTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "GrabWhif01", anPunchInterruptStartCheck, 900, 0.15f, 0, 0);
}

U32 zMrIPlayerGrabWhif::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().pressed.contextMove;
}

void zMrIPlayerGrabWhif::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "GrabWhif01", anStartCheck, priority, blend, flags, userFlags);
}

void zMrIPlayerLift::AddStates(xAnimTable* table)
{
    NewState(table, "LiftGrab01", AnimState_EndTransition, 0x20);
    NewState(table, "LiftStruggle01", AnimState_EndTransition, 0x20020);
    NewState(table, "LiftToss01", AnimState_EndTransition, 0x20);
    NewState(table, "LiftDrop01", AnimState_EndTransition, 0x20);
}

void zMrIPlayerLift::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "LiftGrab01", anLiftGrabCheck, priority, blend, flags, userFlags);
}

void zMrIPlayerLift::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "LiftGrab01", "LiftStruggle01", NULL, anLiftStruggleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LiftStruggle01", "LiftToss01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LiftStruggle01", "LiftToss01", anLiftTossCheck, anLiftSuccessCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LiftStruggle01", "LiftDrop01", anLiftDropCheck, anLiftDoneCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
}

void zMrIPlayerLift::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "LiftToss01", 1000, 0.0f);
    zCommonPlayerActionsNormalTransitions(manager, table, "LiftDrop01", 1000, 0.0f);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "Lift*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "Lift*");
    AddActionTransition(table, "LiftGrab01", "Idle01", anNotInteractingCheck, 1000, 0.0f, 0, 0);
}

U32 zMrIPlayerLift::LiftGrabCheck(xAnimTransition*, xAnimSingle*)
{
    return StartCheck(eInteractionTypeLift);
}

U32 zMrIPlayerLift::LiftTossCheck(xAnimTransition*, xAnimSingle*)
{
    zLift* lift = (zLift*)player->currAction;
    return !lift ? FALSE : lift->GetState() == eLiftStateToss;
}

U32 zMrIPlayerLift::LiftDropCheck(xAnimTransition*, xAnimSingle*)
{
    zLift* lift = (zLift*)player->currAction;
    return !lift || lift->GetState() == eLiftStateDrop || lift->GetState() == eLiftStateIdle;
}

U32 zMrIPlayerLift::LiftStruggleCB(xAnimTransition*, xAnimSingle* anim)
{
    if (player->currAction) {
        player->currAction->Ready();
    }

    anim->CurrentSpeed = 0.0f;
    zOneLinerSystemPlay(player, (zOneLinerTypes)42);
    return 0;
}

U32 zMrIPlayerLift::LiftSuccessCB(xAnimTransition* tran, xAnimSingle* anim)
{
    return LiftDoneCB(tran, anim);
}

U32 zMrIPlayerLift::LiftDoneCB(xAnimTransition*, xAnimSingle*)
{
    player->currAction = NULL;
    return 0;
}

void zMrIPlayerIdle::AddActionTransitions(xAnimTable* table)
{
    zPlayerIdle::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Carry, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_GrabWhif, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Lift, table, GetTransitionString());
}

void zMrIPlayerSkidStop::AddActionTransitions(xAnimTable* table)
{
    zPlayerSkidStop::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Carry, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_GrabWhif, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Lift, table, GetTransitionString());
}

void zMrIPlayerSlip::AddActionTransitions(xAnimTable* table)
{
    zPlayerSlip::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Carry, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_GrabWhif, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Lift, table, GetTransitionString());
}

void zMrIPlayerWalk::AddActionTransitions(xAnimTable* table)
{
    zPlayerWalk::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Carry, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_GrabWhif, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Lift, table, GetTransitionString());
}

void zMrIPlayerRun::AddActionTransitions(xAnimTable* table)
{
    zPlayerRun::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Carry, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_GrabWhif, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Lift, table, GetTransitionString());
}

void zMrIPlayerLand::AddActionTransitions(xAnimTable* table)
{
    zPlayerLand::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Lift, table, GetTransitionString());
}

void zMrIPlayerJumpStart::AddActionTransitions(xAnimTable* table)
{
    zPlayerJumpStart::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Slam, table, GetTransitionString());
}

void zMrIPlayerFall::AddActionTransitions(xAnimTable* table)
{
    zPlayerFall::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezMrIPlayerActions_Slam, table, GetTransitionString());
}

namespace
{

struct DustFXConfig
{
    // GUESSED NAMES
    F32 rate;
    F32 decay;
    F32 radius;
    F32 vel_min;
    F32 vel_max;
    F32 up_min;
    F32 up_max;
    F32 alpha;
    F32 life_min;
    F32 life_max;
    F32 size_min;
    F32 size_max;
};

struct PebbleFXConfig
{
    // GUESSED NAMES
    F32 rate;
    F32 decay;
    F32 radius;
    F32 vel_min;
    F32 vel_max;
    F32 up_min;
    F32 up_max;
    F32 size_min;
    F32 size_max;
};

xTWEAKABLE xCameraFXShakeParams cameraShake = { 0.3f, 0.4f, 0.05f, 0.5f, 0.0f, false };
zFXShockwaveConfig nukeShockwave;
xTWEAKABLE DustFXConfig dustConfig = { 1000.0f, 2000.0f, 1.0f, 3.0f, 9.0f, 0.0f, 0.0f, 0.25f, 0.3f, 0.5f, 0.15f, 0.5f };
xTWEAKABLE PebbleFXConfig pebbleConfig = { 300.0f, 2000.0f, 0.5f, 4.0f, 8.0f, 6.0f, 8.0f, 0.1f, 0.15f };

const U32 debrisModels[] = { HASH_fx_nuke_MRi_bits_a, HASH_fx_nuke_MRi_bits_b };

zTransientModelEmitter::config_type debrisConfig = {
    96, 1, 0.5f, 50.0f, 0.05f, 0.5f, 0.0f, 0.75f, 1.0f, 0.8f, 1.0f, { 1.0f, 1.0f, 1.0f, 1.0f },
    debrisModels, ARRAY_LENGTH(debrisModels)
};

const U32 shrapnelModels[] = { HASH_fx_nuke_MRi_rock_a, HASH_fx_nuke_MRi_rock_b, HASH_fx_nuke_MRi_rock_c };

xTWEAKABLE zShrapnelEmitterSphere::config_type shrapnelConfig = {
    5, 10, 0.1f, 0.5f, DEG2RAD(50.0f), DEG2RAD(80.0f), 10.0f, 14.0f, 0.4f, 0.6f, 0.0f, 2.0f * M_PI, 0.8f, 1.0f,
    { 1.0f, 1.0f, 1.0f, 1.0f }, 3.0f, 20.0f, 0.5f, 0.5f, 1000, 1, 0, shrapnelModels, ARRAY_LENGTH(shrapnelModels)
};

const xDecal::curve_node decalCurveNodes[] = {
    { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
    { 0.01f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
    { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } }
};

xResponseCurve decalCurve;
RwTexture* decalTexture;

void GetPlacement(xVec3* loc, xVec3* vel, S32 count, const xVec3& center, F32 radius, F32 vel_min, F32 vel_max, F32 up_min, F32 up_max)
{
    const F32 cx = center.x, cy = center.y, cz = center.z;
    F32 vel_range = (1.0f / 4294967296.0f) * (vel_max - vel_min);
    F32 up_range = (1.0f / 4294967296.0f) * (up_max - up_min);
    for (S32 i = 0; i < count; i++) {
        F32 dist = radius * xurand();
        F32 angle = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32() - M_PI;
        F32 s = isin(angle);
        F32 c = icos(angle);
        loc[i].assign(cx + dist * s, cy, cz + dist * c);

        F32 up = up_range * xrand_RandomInt32() + up_min;
        F32 speed = vel_range * xrand_RandomInt32() + vel_min;
        vel[i].assign(speed * s, up, speed * c);
    }
}

void EmitDust(const xVec3& center, const DustFXConfig& cfg, S32 amount, F32 dt)
{
    amount = zParticleCustomRequestDust(amount);
    if (amount > 0) {
        xVec3* loc = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
        xVec3* vel = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
        GetPlacement(loc, vel, amount, center, cfg.radius, cfg.vel_min, cfg.vel_max, cfg.up_min, cfg.up_max);
        zParticleCustomEmitDust(loc, vel, amount, cfg.alpha, cfg.life_min, cfg.life_max - cfg.life_min, cfg.size_min, cfg.size_max - cfg.size_min, 0.5f, dt);
        xMEMPOPTEMP(vel);
        xMEMPOPTEMP(loc);
    }
}

void EmitPebbles(const zMeshPosition& meshPos, const xVec3& center, const PebbleFXConfig& cfg, S32 amount, F32 dt)
{
    amount = zParticleCustomRequestPebble(amount);
    if (amount > 0) {
        xVec3* groundLoc = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
        xVec3* groundVel = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
        xVec3* airLoc = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
        xVec3* airVel = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
        S32 groundCount = 0, airCount = 0;
        const F32 cx = center.x, cy = center.y, cz = center.z;
        F32 vel_range = (1.0f / 4294967296.0f) * (cfg.vel_max - cfg.vel_min);
        F32 up_range = (1.0f / 4294967296.0f) * (cfg.up_max - cfg.up_min);

        for (S32 i = 0; i < amount; i++) {
            F32 dist = cfg.radius * xurand();
            F32 angle = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32() - M_PI;
            F32 s = isin(angle);
            F32 c = icos(angle);
            xVec3 loc = { cx + dist * s, cy, cz + dist * c };

            F32 up = up_range * xrand_RandomInt32() + cfg.up_min;
            F32 speed = vel_range * xrand_RandomInt32() + cfg.vel_min;
            xVec3 vel = { speed * s, up, speed * c };

            zMeshPosition landPos(meshPos);
            F32 time = 2.0f * up / 15.0f;
            xVec3 land = loc;
            land.x = cx + vel.x * time;
            land.y = center.y;
            land.z = cz + vel.z * time;

            if (landPos.UpdatePosition(land, NULL, NULL) && xabs(landPos.GetPoint().y - center.y) < 0.5f) {
                groundLoc[groundCount] = loc;
                groundVel[groundCount] = vel;
                groundCount++;
            } else {
                airLoc[airCount] = loc;
                airVel[airCount] = vel;
                airCount++;
            }
        }

        zParticleCustomEmitPebble(groundLoc, groundVel, groundCount, center.y, cfg.size_min, cfg.size_max - cfg.size_min, dt);
        zParticleCustomEmitPebble(airLoc, airVel, airCount, cfg.size_min, cfg.size_max - cfg.size_min, dt);
        xMEMPOPTEMP(airVel);
        xMEMPOPTEMP(airLoc);
        xMEMPOPTEMP(groundVel);
        xMEMPOPTEMP(groundLoc);
    }
}

void EmitDebris(zTransientModelEmitter& emitter, const xVec3& pos, const xVec3& normal)
{
    xMat4x3 mat;
    U32 r = xrand_RandomInt32();
    F32 angle = (2.0f * M_PI / 4294967296.0f) * r - M_PI;
    mat.up = normal;
    mat.at.assign(isin(angle), 0.0f, icos(angle));
    mat.right.cross(mat.up, mat.at);
    mat.right.normalize();
    mat.at.cross(mat.up, mat.right);
    mat.pos = pos;
    emitter.spawn(mat, -1.0f, k_ZTRANSIENT_MODEL_SPAWN_GROUNDED);
}

void EmitShrapnel(zShrapnelEmitterSphere& emitter, const xVec3& pos)
{
    S32 amount = xrand_RandomRange(5, 10);
    xMat4x3 mat;
    mat.right.assign(0.0f, 0.0f, 1.0f);
    mat.up.assign(1.0f, 0.0f, 0.0f);
    mat.at.assign(0.0f, 1.0f, 0.0f);
    mat.pos = pos;
    emitter.spawn(mat, amount);
}

void EmitDecal(const xVec3& pos, const xVec3& normal)
{
    xDecal::emit_context ec;
    memset(&ec, 0, sizeof(ec));
    ec.owner = IDTAG('N','U','K','E');
    ec.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
    ec.priority = 0;
    ec.max_dist = 0.6f;
    ec.blend_mode = xDecal::BLEND_MODE_AVERAGE;
    ec.uv[0].assign(0.0f, 0.0f);
    ec.uv[1].assign(1.0f, 1.0f);
    ec.curve = &decalCurve;
    F32 size = xrand_RandomFloatRange(2.5f, 6.5f);
    ec.size.assign(size, size);
    ec.texture = decalTexture;
    ec.life = 10.0f;

    F32 angle = 2.0f * (M_PI * xurand());
    xMat4x3 mat;
    mat.at.Negate(normal);
    mat.right.assign(icos(angle), 0.0f, isin(angle));
    mat.up.cross(mat.at, mat.right);
    mat.up.normalize();
    mat.right.cross(mat.up, mat.at);
    mat.pos = pos;
    mat.pos.y += 0.3f;
    xDecal::emit(ec, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
}

zSmashRingEmitter::config_type smashRingConfig = {
    HASH_fx_nuke_bob_dirt, 8, 1.0f, 15.0f, 25.0f, 0.9f, 410.0f, 100.0f, 1.5f, -2.0f, 11,
    { 0xFF, 0xFF, 0xFF, 0xFF }, { 0xFF, 0xFF, 0xFF, 0xFF }
};

} // namespace

void zMrIPlayerNuke::Setup()
{
    smashRing.create();
    zPlayerAction::Setup();

    nukeShockwave.maxTime = 0.7f;
    nukeShockwave.maxScale.assign(20.0f, 5.0f, 20.0f);
    nukeShockwave.modelFile = xModelFindAtomic(xStrHash("fx_nuke_bob_shock"));
    nukeShockwave.surface = (xSurface*)xSTFindAsset(xStrHash("TEMP_SHOCKWAVE_SURF"));
    decalTexture = (RwTexture*)xSTFindAsset(xStrHash("WallCrackDecal"));

    debris.create();
    shrapnel.create();
    decalCurve.reset(sizeof(xDecal::animix) / sizeof(F32), decalCurveNodes, ARRAY_LENGTH(decalCurveNodes));
}

void zMrIPlayerNuke::Reset()
{
    dust_emit_remaining = 0.0f;
    dust_emit_rate = 0.0f;
    pebble_emit_remaining = 0.0f;
    pebble_emit_rate = 0.0f;

    debris.reset();
    debris.activate(debrisConfig);
    shrapnel.reset();
    shrapnel.activate(shrapnelConfig);
}

void zMrIPlayerNuke::EmitDust(const xVec3& pos, F32 dt)
{
    dust_emit_remaining += dust_emit_rate * dt;
    S32 count = dust_emit_remaining;
    if (count > 0) {
        dust_emit_remaining -= count;
        ::EmitDust(pos, dustConfig, count, dt);
    }

    dust_emit_rate -= dustConfig.decay * dt;
    if (dust_emit_rate < 0.0f) {
        dust_emit_rate = 0.0f;
    }
}

void zMrIPlayerNuke::EmitPebbles(const xVec3& pos, F32 dt)
{
    pebble_emit_remaining += pebble_emit_rate * dt;
    S32 count = pebble_emit_remaining;
    if (count > 0) {
        pebble_emit_remaining -= count;
        ::EmitPebbles(player->GetValidMeshPos(), pos, pebbleConfig, count, dt);
    }

    pebble_emit_rate -= pebbleConfig.decay * dt;
    if (pebble_emit_rate < 0.0f) {
        pebble_emit_rate = 0.0f;
    }
}

void zMrIPlayerNuke::DoSlam()
{
    xVec3 pos;
    if (slamCount % 2 == 0) {
        player->GetBonePos(&pos, 33, &xVec3::m_Null, (xMat4x3*)player->model->Mat);
    } else if (slamCount == 1) {
        player->GetBonePos(&pos, 19, &xVec3::m_Null, (xMat4x3*)player->model->Mat);
    } else {
        xVec3 left, right;
        // BUG: one of these should be bone 33
        player->GetBonePos(&left, 19, &xVec3::m_Null, (xMat4x3*)player->model->Mat);
        player->GetBonePos(&right, 19, &xVec3::m_Null, (xMat4x3*)player->model->Mat);
        pos.Add(left, right);
        pos.Scale(0.5f);
    }

    pos.y = player->frame->mat.pos.y;
    zNPCMgrStartNukeMoveVisual(CURPLAYERS.GetMrI(), &pos, 3.0f, smashRingConfig.radius_outer, smashRingConfig.radius_outer);

    switch (globals.sceneCur->sceneID) {
    case IDTAG('A','2','0','1'):
    case IDTAG('A','2','0','2'):
    case IDTAG('A','2','0','3'):
    case IDTAG('B','B','0','1'):
        smashRingConfig.texture = HASH_fx_nuke_bob_snow;
        break;
    default:
        smashRingConfig.texture = HASH_fx_nuke_bob_dirt;
        break;
    }

    smashRing.start(smashRingConfig, pos);
    zFXShockwaveStart(&nukeShockwave, pos, 1.0f);
    EmitDebris(debris, pos, player->GetFloorNormal());
    EmitShrapnel(shrapnel, pos);
    EmitDecal(pos, player->GetFloorNormal());
    xCameraFXShake(cameraShake, NULL, NULL);
    CrackScreen();

    dust_emit_rate += dustConfig.rate;
    pebble_emit_rate += pebbleConfig.rate;
    slamCount++;
    player->Rumble(3);
}

void zMrIPlayerNuke::GetCrackPos(xVec2& pos)
{
    for (S32 tries = 0; tries < 10; tries++) {
        F32 edge = 4.0f * xrand_GenRandFloat();
        S32 side = edge;
        F32 t = edge - side;
        if (side == 0) {
            pos.x = 0.0f;
            pos.y = t;
        } else if (side == 1) {
            pos.x = 1.0f;
            pos.y = t;
        } else if (side == 2) {
            pos.x = t;
            pos.y = 0.0f;
        } else {
            pos.x = t;
            pos.y = 1.0f;
        }

        S32 i;
        for (i = 0; i < crackCount; i++) {
            const xVec2& other = cracks[i].GetPosition();
            if (xabs(pos.x - other.x) + xabs(pos.y - other.y) < 0.5f) {
                break;
            }
        }

        if (i == crackCount) {
            break;
        }
    }
}

void zMrIPlayerNuke::CrackScreen()
{
    for (S32 i = 0; i < crackCount; i++) {
        cracks[i].Grow();
    }

    while (crackCount < MAX_SCREEN_CRACKS) {
        if (xrand_GenRandFloat() < 0.6f || crackCount == 0) {
            xVec2 pos;
            GetCrackPos(pos);
            xVec2 center = { 0.5f, 0.5f };
            xVec2 dir;
            dir.Sub(center, pos);
            dir.normalize();

            if (!cracks[crackCount].Start(
                    pos, dir, 5.0f - player->model->Anim->Single->Time / player->model->Anim->Single->CurrentSpeed)) {
                break;
            }

            crackCount++;
        }
    }
}

void zMrIPlayerNuke::Timestep(F32 dt)
{
    if (pebble_emit_rate > 0.0f) {
        EmitPebbles(player->frame->mat.pos, dt);
    }

    if (dust_emit_rate > 0.0f) {
        EmitDust(player->frame->mat.pos, dt);
    }
}

void zMrIPlayerNuke::Begin()
{
    slamCount = 0;
    crackCount = 0;
    if (!globals.UnlimitedNukes) {
        pUICustomHUDManager->PowerUpMRIRemove(player->GetNukes());
    }

    zPlayerNuke::Begin();
}

void zMrIPlayerNuke::Update(F32 dt)
{
    F32 slamTimes[] = { 0.4f, 0.8f, 1.16666f, 1.933333f };
    player->model->Anim->Single->CurrentSpeed = 0.8f;

    if (slamCount < ARRAY_LENGTH(slamTimes) && player->model->Anim->Single->Time > slamTimes[slamCount]) {
        DoSlam();

        S32 upgraded = FALSE, level2 = FALSE, level1 = FALSE;
        if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_NukeCnt) == ezCommonPlayerUpgradeLevel_Level1) {
            upgraded = TRUE;
            level1 = TRUE;
        } else if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_NukeCnt) == ezCommonPlayerUpgradeLevel_Level2) {
            upgraded = TRUE;
            level2 = TRUE;
        }

        if (upgraded && (slamCount == (S32)ARRAY_LENGTH(slamTimes) && level1 || level2)) {
            F32 intensity = 2.0f;
            if (slamCount != (S32)ARRAY_LENGTH(slamTimes)) {
                intensity = 0.9f;
            }

            xScreenWarp::emit(*xEntGetPos(player), 5.2f, 2.0f, xScreenWarp::TYPE_SHOCKWAVE, intensity, 25.0f, 0);
        }
    }

    if (smashRing.active()) {
        xAnimSingle* single = player->model->Anim->Single;
        F32 t = (single->Time - slamTimes[slamCount - 1]) / single->CurrentSpeed;
        F32 radius = t * smashRingConfig.radial_vel + smashRingConfig.radius_inner;
        sphere_damage(player, player->frame->mat.pos, radius, 100, 16.0f, 16.0f, zHS_NUKE_MRI, zHT_GENERAL);
        zNPCProjectileGrub::GetSystem()->KillProjectilesInRangeOfPos(player->frame->mat.pos, radius);
        zNPCProjectileTrackingGrub::GetSystem()->KillProjectilesInRangeOfPos(player->frame->mat.pos, radius);
        zNPCProjectileMetalSheet::GetSystem()->KillProjectilesInRangeOfPos(player->frame->mat.pos, radius);
    }

    player->DefaultUpdate(dt, false);
}

namespace
{

zIncrediSlam::config slamConfig[ezCommonPlayerUpgradeLevel_Count];

xFXRibbon::curve_node slam_streak_ribbon_curve[] = {
    { 0.0f, { 0xFF, 0xFF, 0xFF, 0x20 }, 1.0f },
    { 0.6f, { 0xFF, 0xFF, 0xFF, 0x60 }, 0.4f },
    { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.0f },
};

xFXRibbon* ribbon;
F32 distance;
xVec3 averageWidth;
xVec3 cacheElement;
xTWEAKABLE F32 segmentLayDist = 0.2f;
xTWEAKABLE S32 averagePrevNormals = 4;
zShrapnelAsset* slamShrapnel;
xFXRibbon::config_type slam_streak_cfg;

void start_slam_streak()
{
    if (ribbon && ribbon->visible())
        zFXRibbonPoolDelete(ribbon);
    ribbon = zFXRibbonPoolNew();
    if (ribbon) {
        ribbon->set_config(&slam_streak_cfg);
    }
}

void update_and_add_to_slam_streak(xFXRibbon* effect, xMat4x3* mat, xEntFrame*)
{
    xVec3 center = mat->pos;
    if (effect->size() == 0) {
        effect->insert(center, xVec3::m_Null, 0.0f, 0.0f, 0);
        distance = 0.0f;
        averageWidth = xVec3::m_Null;
    } else {
        xVec3 dir;
        dir.Sub(center, cacheElement);
        distance += center.Distance(cacheElement);

        xVec3* prevWidth = &ribbon->begin()->norm;

        if (xfeq0(dir.length2())) {
            return;
        }

        dir.normalize();

        xVec3 widthDir, negWidthDir;
        widthDir.cross(dir, globals.cam->mat.at);
        if (xfeq0(widthDir.length2())) {
            return;
        }

        widthDir.normalize();
        averageWidth += widthDir;
        if (distance >= segmentLayDist) {
            averageWidth.safe_normalize(widthDir);
            negWidthDir.Negate(averageWidth);
            xVec3 norm;
            if (xVec3Dot(prevWidth, &negWidthDir) > xVec3Dot(prevWidth, &averageWidth)) {
                norm = negWidthDir;
            } else {
                norm = averageWidth;
            }

            for (S32 ct = 0; ct < (S32)ribbon->size() && ct < averagePrevNormals; ct++) {
                norm += (ribbon->begin() + ct)->norm;
            }

            norm.normalize();
            ribbon->insert(center, norm, 1.0f, 1.0f, 0);
            averageWidth = xVec3::m_Null;
            distance = 0.0f;
        }
    }

    cacheElement = center;
}

void update_slam_streak(xMat4x3* mat, xEntFrame* frame, F32)
{
    update_and_add_to_slam_streak(ribbon, mat, frame);
}

void reset_slam_streak()
{
    ribbon = NULL;
}

} // namespace

void zMrIPlayerSlam::Setup()
{
    slam_streak_cfg.flags = 5;
    slam_streak_cfg.blend_src = 5;
    slam_streak_cfg.blend_dst = 2;
    slam_streak_cfg.life_time = 0.15f;
    slam_streak_cfg.pivot = 0.5f;
    slam_streak_cfg.curve = slam_streak_ribbon_curve;
    slam_streak_cfg.curve_size = ARRAY_LENGTH(slam_streak_ribbon_curve);
    slam_streak_cfg.raster = xFXRibbon::get_raster("Punch_streak");

    slamShrapnel = (zShrapnelAsset*)xSTFindAsset(HASH_mr_i_slam_shrapnel);

    slamConfig[ezCommonPlayerUpgradeLevel_Normal].SetDefaults();
    slamConfig[ezCommonPlayerUpgradeLevel_Normal].num_waves = 2;
    slamConfig[ezCommonPlayerUpgradeLevel_Level1].SetDefaults();
    slamConfig[ezCommonPlayerUpgradeLevel_Level2].SetDefaults();
    slamConfig[ezCommonPlayerUpgradeLevel_Level2].waveParams.height *= 1.5f;

    reset_slam_streak();
}

void zMrIPlayerSlam::AddStates(xAnimTable* table)
{
    NewState(table, "AttackSlam01", AnimState_EndTransition, 0x4000408, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackSlamFall01", AnimState_EndLoop, 0x8000408, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackSlamLand01", AnimState_EndTransition, 0x8000020, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zMrIPlayerSlam::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "AttackSlam01", anSlamCheck, priority, blend, flags, userFlags);
}

void zMrIPlayerSlam::AddActionTransitions(xAnimTable* table)
{
    AddActionTransition(table, "AttackSlamLand01", "Idle01", NULL, 1000, 0.15f, AnimTransition_Default, 0);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddFallTransitionsFrom(table, GetTransitionString());
}

void zMrIPlayerSlam::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "AttackSlam01", "AttackSlamFall01", NULL, anSlamFallCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSlam01", "AttackSlamLand01", anLandCheck, anStartSlamEffectCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "AttackSlamFall01", "AttackSlamLand01", anLandCheck, anStartSlamEffectCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zMrIPlayerSlam::Begin()
{
    streaking = true;
    start_slam_streak();
    player->Set_noStandFloorEnts();
}

void zMrIPlayerSlam::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    player->DefaultMove(s, dt, frame);
    if (player->model->Anim->Single->State->ID != HASH_AttackSlamLand01) {
        F32 vel = frame->dpos.y / dt;
        if (vel > 0.0f) {
            frame->dpos.y -= dt * (0.6f * vel);
        }

        frame->dpos.x *= 0.7f;
        frame->dpos.z *= 0.7f;
        frame->drot.angle *= 0.4f;
    }
}

void zMrIPlayerSlam::Update(F32 dt)
{
    player->DefaultUpdate(dt, false);
    if (streaking) {
        xMat4x3 mat;
        player->GetBoneMat(&mat, 5, (xMat4x3*)player->model->Mat);
        update_slam_streak(&mat, player->frame, dt);
    }
}

void zMrIPlayerSlam::End()
{
    player->Clear_noStandFloorEnts();
}

U32 zMrIPlayerSlam::SlamCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().pressed.actionMove || player->GetPlayerInput().pressed.contextMove;
}

U32 zMrIPlayerSlam::SlamFallCB(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

U32 zMrIPlayerSlam::StartSlamEffectCB(xAnimTransition*, xAnimSingle*)
{
    streaking = false;

    zCommonPlayerUpgradeLevel level = player->GetUpgradeLevel(ezCommonPlayerUpgradeType_AirMelee);
    S16 damage = szMrIHitPoints_Slam[level];

    xMat4x3 mat;
    xVec3Copy(&mat.pos, &player->frame->mat.pos);
    xMat3x3SMul(&mat, &player->frame->mat, 1.6f);
    slamConfig[level].shake_camera = player->IsSinglePlayer();
    zIncrediSlamMgr::StartSlam(mat, 1.6f, damage, &slamConfig[level], player, true, (zHitSource)hitSource);
    player->Rumble(4);

    S32 shrapnelCount = 0;
    F32 warpTime = 0.41f;
    if (level == ezCommonPlayerUpgradeLevel_Level1) {
        shrapnelCount = 1;
    } else if (level == ezCommonPlayerUpgradeLevel_Level2) {
        shrapnelCount = 3;
        warpTime = 0.51f;
    }

    for (S32 i = 0; i < shrapnelCount; i++) {
        slamShrapnel->initCB(slamShrapnel, player->model, NULL, NULL, NULL);
    }

    if (player->IsSinglePlayer()) {
        xScreenWarp::emit(*xEntGetPos(player), 3.1f, warpTime, xScreenWarp::TYPE_LENS, 2.0f, 20.0f, 0);
    }

    return 0;
}

void zMrIPlayerSlam::SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level)
{
    hitSource = zHS_INCREDISLAM_FALL_LEVEL1 + level;
    attackStates[17].source = hitSource;
    attackStates[18].source = hitSource;
    attackStates[19].source = zHS_INCREDISLAM_LEVEL1 + level;

    attackStates[17].damage = szMrIHitPoints_Slam[level];
    attackStates[18].damage = szMrIHitPoints_Slam[level];
    attackStates[19].damage = szMrIHitPoints_Slam[level];
}

void zMrIPlayerSlam::AddAttacks(zCombatAttack* attackStates)
{
    InitAttackState(&attackStates[17], "AttackSlam01", 0.0f, -1.0f, 0.75f, 3, zHS_INCREDISLAM_FALL_LEVEL1, szMrIHitPoints_Slam[0]);
    InitAttackState(&attackStates[18], "AttackSlamFall01", 0.0f, -1.0f, 0.75f, 3, zHS_INCREDISLAM_FALL_LEVEL1, szMrIHitPoints_Slam[0]);
    InitAttackState(&attackStates[19], "AttackSlamLand01", 0.0f, 0.1f, gMrISlamRadius, 3, zHS_INCREDISLAM_LEVEL1, szMrIHitPoints_Slam[0]);
    attackStates[19].flags |= zASF_NPC_SKIP_MASTER_CHECK;
}

void zMrIPlayerPunch::SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level)
{
    attackStates[5].source = zHS_PUNCH_MRI_1_LEVEL1 + level;
    attackStates[1].source = zHS_PUNCH_MRI_1_LEVEL1 + level;
    attackStates[4].source = zHS_PUNCH_MRI_2_LEVEL1 + level;
    attackStates[0].source = zHS_PUNCH_MRI_2_LEVEL1 + level;

    attackStates[5].damage = szMrIHitPoints_Punch1[level];
    attackStates[1].damage = szMrIHitPoints_Punch1[level];
    attackStates[4].damage = szMrIHitPoints_Punch2[level];
    attackStates[0].damage = szMrIHitPoints_Punch2[level];

    switch (level) {
    case ezCommonPlayerUpgradeLevel_Normal:
        attackStates[7].source = zHS_PUNCH_MRI_4_LEVEL1;
        attackStates[3].source = zHS_PUNCH_MRI_4_LEVEL1;
        attackStates[7].damage = szMrIHitPoints_Punch4[level];
        attackStates[3].damage = szMrIHitPoints_Punch4[level];
        break;
    case ezCommonPlayerUpgradeLevel_Level1:
        attackStates[7].source = zHS_PUNCH_MRI_3_LEVEL2;
        attackStates[3].source = zHS_PUNCH_MRI_3_LEVEL2;
        attackStates[7].damage = szMrIHitPoints_Punch3[level];
        attackStates[3].damage = szMrIHitPoints_Punch3[level];
        attackStates[15].source = zHS_PUNCH_MRI_4_LEVEL2;
        attackStates[13].source = zHS_PUNCH_MRI_4_LEVEL2;
        attackStates[15].damage = szMrIHitPoints_Punch4[level];
        attackStates[13].damage = szMrIHitPoints_Punch4[level];
        break;
    case ezCommonPlayerUpgradeLevel_Level2:
        attackStates[15].source = zHS_PUNCH_MRI_3_LEVEL3;
        attackStates[13].source = zHS_PUNCH_MRI_3_LEVEL3;
        attackStates[15].damage = szMrIHitPoints_Punch3[level];
        attackStates[13].damage = szMrIHitPoints_Punch3[level];
        break;
    }
}

void zMrIPlayerPunch::AddAttacks(zCombatAttack* attackStates, zCombatAttack::hitCallback hitCB)
{
    InitAttackState(&attackStates[5], "AttackPunch1L01", 0.11f, 0.35f, 0.7f, 0x13, zHS_PUNCH_MRI_1_LEVEL1, szMrIHitPoints_Punch1[0]);
    AddEffects(&attackStates[5], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.14f, 0.24f, 0x13, 0xFFFF, hitCB);

    InitAttackState(&attackStates[4], "AttackPunch2L01", 0.11f, 0.35f, 0.7f, 0x13, zHS_PUNCH_MRI_2_LEVEL1, szMrIHitPoints_Punch2[0]);
    AddEffects(&attackStates[4], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.14f, 0.24f, 0x13, 0xFFFF, hitCB);

    InitAttackState(&attackStates[6], "AttackPunch3L01", 0.11f, 0.35f, 0.7f, 0x13, zHS_PUNCH_MRI_3_LEVEL1, szMrIHitPoints_Punch3[0]);
    AddEffects(&attackStates[6], zAHE_PUNCH_NORMAL, zAE_SIMPLE_STREAK, 0.07f, 0.26f, 0x13, 0xFFFF, hitCB);

    InitAttackState(&attackStates[7], "AttackPunch4L01", 0.11f, 0.35f, 0.7f, 0x13, zHS_PUNCH_MRI_4_LEVEL1, szMrIHitPoints_Punch4[0]);
    AddEffects(&attackStates[7], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.14f, 0.25f, 0x13, 0xFFFF, hitCB);

    InitAttackState(&attackStates[15], "AttackPunch5L01", 0.11f, 0.35f, 0.7f, 0x21, zHS_PUNCH_MRI_4_LEVEL2, szMrIHitPoints_Punch4[1]);
    AddEffects(&attackStates[15], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.14f, 0.25f, 0x21, 0xFFFF, hitCB);

    InitAttackState(&attackStates[16], "AttackPunch6L01", 0.11f, 0.35f, 0.7f, 0x21, zHS_PUNCH_MRI_4_LEVEL3, szMrIHitPoints_Punch4[2]);
    AddEffects(&attackStates[16], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.14f, 0.25f, 0x21, 0xFFFF, hitCB);

    InitAttackState(&attackStates[1], "AttackPunch1R01", 0.11f, 0.35f, 0.7f, 0x21, zHS_PUNCH_MRI_1_LEVEL1, szMrIHitPoints_Punch1[0]);
    AddEffects(&attackStates[1], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.07f, 0.14f, 0x21, 0xFFFF, hitCB);

    InitAttackState(&attackStates[0], "AttackPunch2R01", 0.11f, 0.35f, 0.7f, 0x21, zHS_PUNCH_MRI_2_LEVEL1, szMrIHitPoints_Punch2[0]);
    AddEffects(&attackStates[0], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.07f, 0.14f, 0x21, 0xFFFF, hitCB);

    InitAttackState(&attackStates[2], "AttackPunch3R01", 0.11f, 0.35f, 0.7f, 0x13, zHS_PUNCH_MRI_3_LEVEL1, szMrIHitPoints_Punch3[0]);
    AddEffects(&attackStates[2], zAHE_PUNCH_NORMAL, zAE_SIMPLE_STREAK, 0.07f, 0.26f, 0x13, 0xFFFF, hitCB);

    InitAttackState(&attackStates[3], "AttackPunch4R01", 0.11f, 0.35f, 0.7f, 0x21, zHS_PUNCH_MRI_4_LEVEL1, szMrIHitPoints_Punch4[0]);
    AddEffects(&attackStates[3], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.14f, 0.25f, 0x21, 0xFFFF, hitCB);

    InitAttackState(&attackStates[13], "AttackPunch5R01", 0.11f, 0.35f, 0.7f, 0x13, zHS_PUNCH_MRI_4_LEVEL2, szMrIHitPoints_Punch4[1]);
    // BUG: should be attackStates[13]
    AddEffects(&attackStates[15], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.14f, 0.25f, 0x13, 0xFFFF, hitCB);

    InitAttackState(&attackStates[14], "AttackPunch6R01", 0.11f, 0.35f, 0.7f, 0x13, zHS_PUNCH_MRI_4_LEVEL3, szMrIHitPoints_Punch4[2]);
    AddEffects(&attackStates[14], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.14f, 0.25f, 0x13, 0xFFFF, hitCB);
}

void zMrIPlayerPunch::AddActionTransitions(xAnimTable* table)
{
    zPlayerPunch::AddActionTransitions(table);
    zMrIPlayerCarry* carry = (zMrIPlayerCarry*)manager->GetAction(ezMrIPlayerActions_Carry);
    carry->AddPunchTransitionsFrom(table, GetTransitionString());
    zMrIPlayerGrabWhif* whif = (zMrIPlayerGrabWhif*)manager->GetAction(ezMrIPlayerActions_GrabWhif);
    whif->AddPunchTransitionsFrom(table, GetTransitionString());
}

// UNUSED: needed to match (speculative code)
void zMrIPlayerDodge::AddActionTransitions(xAnimTable* table)
{
    zPlayerDodge::AddActionTransitions(table);
    manager->AddTransitionsTo(ezMrIPlayerActions_Slam, table, "Dodge*", 1000, 0.1f, 0, 0);
}
