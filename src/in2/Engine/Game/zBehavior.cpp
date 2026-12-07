#include "xCommon.h"
#include "zBehavior.h"

#include "xFilter.h"
#include "xGlobals.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zEntTrigger.h"
#include "zFXFreezeNPC.h"
#include "zMeshPosition.h"
#include "zNPC.h"
#include "zNPCCommon.h"
#include "zNPCDodgeList.h"
#include "zNPCFootsteps.h"
#include "zNPCMelee.h"
#include "zNPCNavigation.h"
#include "zNPCTypes.h"
#include "zOneLinerSystem.h"
#include "zPlayer.h"
#include "zPlayerContainer.h"
#include "zThrowableSystem.h"

#include <stdio.h>
#include <string.h>

using namespace zNPC;

U32 ErrorCB(xAnimTransition*, xAnimSingle*, void*)
{
    return 0;
}

zBehaviorManager::zBehaviorManager()
    : behaviorEndOfList(NULL),
      behaviorCurrentNonTransient(NULL),
      behaviorDefault(NULL),
      behaviorDamage(NULL),
      behaviorProjectile(NULL),
      behaviorCarry(NULL),
      behaviorThrow(NULL),
      behaviorFrozen(NULL),
      behaviorThaw(NULL),
      behaviorNuke(NULL),
      behaviorFrozenCarry(NULL),
      behaviorFrozenThrow(NULL),
      behaviorDeath(NULL),
      behaviorBlock(NULL),
      behaviorBlockHit(NULL),
      behaviorEscapeNoEnter(NULL),
      behaviorWaitNoEnter(NULL),
      behaviorJump(NULL),
      behaviorCover(NULL),
      behaviorShield(NULL),
      behaviorRangeAttack(NULL),
      behaviorFrozenDamage(NULL),
      transientBehavior(NULL),
      transientTotal(0),
      transientMax(0),
      enteredBehavior(0)
{
    memset(&behaviorList, 0, sizeof(behaviorList));
}

void zBehaviorManager::createTransientStack(S32 inMax)
{
    transientMax = inMax;
    transientTotal = 0;
    transientBehavior = (zTransientNode*)xMEMALLOC(inMax * sizeof(zTransientNode), 0);
}

bool zBehaviorManager::systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    behavior* curBehavior = getCurrentBehavior();

    if (curBehavior) {
        if (curBehavior->systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id)) {
            return true;
        }
    }

    behavior_node* node = behaviorEndOfList;
    while (node != &behaviorList) {
        if (node->data != curBehavior) {
            if (node->data->systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id))
                return true;
        }

        node = node->previous;
    }
    return false;
}

void zBehaviorManager::beforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    behavior* curBehavior = getCurrentBehavior();
    if (curBehavior)
        curBehavior->beforeAnimMatrices(play, quat, tran, boneCount);
}

bool zBehaviorManager::collisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos)
{
    bool collide_on = true;

    behavior_node* node = behaviorList.next;
    while (node) {
        collide_on &= node->data->collisionResponse(current_dir, scene_collide, response_dpos, collide_on);

        node = node->next;
    }

    return collide_on;
}

void zBehaviorManager::registerCollision(const SphereCollisionResults& scene_collide)
{
    behavior_node* node = behaviorList.next;
    while (node) {
        node->data->registerCollision(scene_collide);
        node = node->next;
    }
}

void zBehaviorManager::add_states(xAnimTable* table)
{
    behavior_node* node = behaviorList.next;
    while (node) {
        node->data->add_states(table);
        node = node->next;
    }
}

void zBehaviorManager::add_transitions(xAnimTable* table)
{
    behavior_node* node = behaviorList.next;
    while (node) {
        node->data->add_transitions(table);
        node = node->next;
    }
}

void zBehaviorManager::staticSetup()
{
    behavior_node* node = behaviorList.next;
    while (node) {
        node->data->type = xStrHash(node->data->getName());

        node = node->next;
    }
}

bool zBehaviorManager::CanBeTargeted()
{
    behavior* curBehavior = getCurrentBehavior();
    return curBehavior->CanBeTargeted();
}

bool zBehaviorManager::CanBeInterruptedForIncidental()
{
    behavior* curBehavior = getCurrentBehavior();
    return curBehavior->CanBeInterruptedForIncidental();
}

bool zBehaviorManager::IsFrozen()
{
    if (getCurrentBehavior() && getFrozenBehavior() == getCurrentBehavior())
        return true;
    return false;
}

void zBehaviorManager::nuke(xEnt* nuker, xVec3* sourcePos, F32 inTime, F32 inRadius, F32 outRadius)
{
    if (!xEntIsEnabled(getOwner())) {
        return;
    }

    zNPCCommon* npc = (zNPCCommon*)getCurrentBehavior()->getOwner();
    if (npc->get_instance()->ShouldIgnoreAllDamage()) {
        return;
    }

    F32 outRadius2 = xsqr(outRadius);
    if (!behaviorNuke) return;

    F32 inRadius2 = xsqr(inRadius);

    if (getFrozenBehavior() && getFrozenBehavior() == getCurrentBehavior()) {
        getCurrentBehavior()->behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
        ((zNPCMeleeFrozenBaseClass*)getCurrentBehavior())->Shatter(nuker);
        return;
    }

    if (!(getCurrentBehavior()->getFlags() & zBEHAVIORFLAG_NukeImmune) && !(getCurrentBehavior()->getFlags() & zBEHAVIORFLAG_Jumping) &&
        (!getCarryBehavior() || getCarryBehavior() != getCurrentBehavior()) &&
        (!getFrozenCarryBehavior() || getFrozenCarryBehavior() != getCurrentBehavior())) {
        F32 dist2 = sourcePos->Distance2(*xEntGetPos(getCurrentBehavior()->getOwner()));
        if (dist2 < outRadius2) {
            if (dist2 > inRadius2) {
                F32 dist = xsqrt(dist2) - inRadius;
                F32 t = dist / (outRadius - inRadius);
                F32 at = 1.0f - xFilterCurvedInterp5(t);
                if (at > 1.0f)
                    at = 1.0f;
                else if (at < 0.1f)
                    at = 0.1f;

                inTime *= at;
            }

            if (inTime > 0.0f) {
                behavior* top = GetTransientTop();
                if (top == behaviorNuke) {
                    ((npc_nuke*)top)->nukeTimer = inTime;
                } else {
                    zTransientNodeData transientData;
                    transientData.contextDataF32[0] = inTime;
                    PushTransient(behaviorNuke, &transientData);
                }
            }
        }
    }
}

void zBehaviorManager::RunDamageBehavior(behavior* dmgBehavior, zCombatDamageInfo& damageInfo)
{
    if (dmgBehavior && (getCurrentBehavior()->DamageTransitionAllowable() || damageInfo.source == zHS_LASERBEAM)) {
        bool transit = dmgBehavior->damage(damageInfo);

        zNPCCommon* npcOwner = (zNPCCommon*)getOwner();
        npcOwner->SetCurrentCombatInfo(&damageInfo);

        if (transit)
            setBehavior(dmgBehavior);
    }
}

bool zBehaviorManager::IsInDamageBehavior()
{
    behavior* curBehavior = getCurrentBehavior();
    if (curBehavior == behaviorDamage || curBehavior == behaviorProjectile || curBehavior == behaviorDeath ||
        curBehavior == behaviorFrozenDamage) {
        return true;
    }
    return false;
}

void zBehaviorManager::damage(zCombatDamageInfo& damageInfo)
{
    if (!xEntIsEnabled(getOwner())) {
        return;
    }

    zNPCCommon* npcOwner = (zNPCCommon*)getOwner();

    if (npcOwner->GetNPCType() == eNPCType_Scientist &&
        (damageInfo.from == CURPLAYERS.GetMrI() || damageInfo.from == CURPLAYERS.GetFrozone())) {
        return;
    }

    if (behaviorCarry && getCurrentBehavior() == behaviorCarry) {
        ResetTransients(true);
        getCurrentBehavior()->damage(damageInfo);
        return;
    }

    npcOwner->SetCurrentCombatInfo(&damageInfo);

    bool blocked = false;
    if ((getBlockBehavior() && getCurrentBehavior() == getBlockBehavior()) ||
        (getBlockHitBehavior() && getCurrentBehavior() == getBlockHitBehavior())) {
        blocked = getCurrentBehavior()->damage(damageInfo);
    }

    if (getShieldBehavior() && getCurrentBehavior() == getShieldBehavior()) {
        getCurrentBehavior()->damage(damageInfo);
    }

    if (damageInfo.source != zHS_LASERBEAM && !getCurrentBehavior()->DamageTransitionAllowable()) {
        return;
    }

    if ((getDamageBehavior() || getProjectileBehavior()) && !blocked) {
        ResetTransients(true);

        if (getFrozenBehavior() && getCurrentBehavior() == getFrozenBehavior()) {
            ezHitReaction hitReaction = npcOwner->GetDamageHitReaction(damageInfo, zHRS_Frozen);

            switch (hitReaction) {
            case zHR_None:
                break;

            case zHR_Smash:
                getCurrentBehavior()->behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
                ((zNPCMeleeFrozenBaseClass*)getCurrentBehavior())->Shatter((xEnt*)damageInfo.from);
                if (damageInfo.from == CURPLAYERS.GetFrozone()) {
                    zOneLinerSystemPlay((zPlayer*)damageInfo.from, (zOneLinerTypes)50);
                }
                break;

            case zHR_InstaThaw:
                if (getProjectileBehavior()) {
                    getCurrentBehavior()->behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
                    if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
                        zOneLinerSystemPlay((zPlayer*)damageInfo.from, (zOneLinerTypes)5);
                    }

                    zFXFreezeNPC::Thaw(getCurrentBehavior()->getOwner(), ((zNPCCommon*)getCurrentBehavior()->getOwner())->GetNPCIceType());
                    RunDamageBehavior(getProjectileBehavior(), damageInfo);
                }
                break;

            case zHR_Damage:
                if (getFrozenDamageBehavior())
                    RunDamageBehavior(getFrozenDamageBehavior(), damageInfo);
                break;

            case zHR_FlyBack:
                break;

            case zHR_FlyBackFar:
                break;

            case zHR_FlyUp:
                break;

            case zHR_FlyIceGlide:
                break;

            default:
                break;
            }
        } else {
            ezHitReaction hitReaction = npcOwner->GetDamageHitReaction(damageInfo, zHRS_Normal);

            switch (hitReaction) {
            case zHR_None:
                break;

            case zHR_Smash:
                break;

            case zHR_InstaThaw:
                break;

            case zHR_Damage:
                RunDamageBehavior(getDamageBehavior(), damageInfo);
                break;

            case zHR_FlyBack:
                if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
                    zOneLinerSystemPlay((zPlayer*)damageInfo.from, (zOneLinerTypes)5);
                }
                RunDamageBehavior(getProjectileBehavior(), damageInfo);
                break;

            case zHR_FlyBackFar:
                if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
                    zOneLinerSystemPlay((zPlayer*)damageInfo.from, (zOneLinerTypes)5);
                }

                if (zThrowableSystemFindRunningThrow(getOwner()) == -1) {
                    damageInfo.knockback.x *= 4.0f, damageInfo.knockback.y *= 2.0f, damageInfo.knockback.z *= 4.0f;
                }

                RunDamageBehavior(getProjectileBehavior(), damageInfo);
                break;

            case zHR_FlyIceGlide:
                damageInfo.knockback.x *= 2.0f, damageInfo.knockback.y *= 2.0f, damageInfo.knockback.z *= 2.0f;
                RunDamageBehavior(getProjectileBehavior(), damageInfo);
                break;

            case zHR_FlyUp:
                damageInfo.knockback.x *= 0.2f, damageInfo.knockback.y *= 3.0f, damageInfo.knockback.z *= 0.2f;
                RunDamageBehavior(getProjectileBehavior(), damageInfo);
                break;

            default:
                break;
            }
        }
    }
}

void zBehaviorManager::carry(zPlayer* player)
{
    if (getCurrentBehavior() == getFrozenBehavior()) {
        if (getFrozenCarryBehavior()) {
            getCurrentBehavior()->behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
            ((zNPCMeleeFrozenCarry*)getFrozenCarryBehavior())->player = player;
            setBehavior(getFrozenCarryBehavior());
        }
    } else if (getCarryBehavior()) {
        ((zNPCMeleeCarry*)getCarryBehavior())->player = player;
        setBehavior(getCarryBehavior());
    }
}

bool zBehaviorManager::TestForJumpBehaviorChange(F32)
{
    zNPCCommon* npc = (zNPCCommon*)getCurrentBehavior()->getOwner();

    xVec3 npcPos = npc->frame->mat.pos;
    xVec3 landPoint;
    zEntTrigger* isectrigger = zSpecialTriggersTree::IntersectingSphere(npcPos, npc->bound.sph.r, eJumpVolume, eNPCJumpVolume);
    if (!npc->inJumpVolume && isectrigger) {
        npc->inJumpVolume = true;
        if (!getCurrentBehavior()->JumpTransitionAllowable()) {
            return false;
        }

        if (!zSpecialTriggersTree::xEntIntersectsJumpTrigger(*npc, *isectrigger, npc->frame->mat.at, landPoint, NULL, NULL)) {
            return false;
        }

        zMeshPosition localMeshPos = npc->navigation_behavior->GetMeshPosition();
        bool result = localMeshPos.UpdatePositionAutoY(landPoint, *npc);
        if (!result) {
            char tempStr[256];
            sprintf(tempStr, "Unable to finding a valid landing position on the nav-mesh for NPC: %s (0x%X). The NPC will not jump. This message will appear once.", xSTAssetName(npc->id), npc->id);
            return false;
        }

        xVec3Copy(&landPoint, &localMeshPos.GetPoint());

        zTransientNodeData tranData;
        tranData.contextDataF32[0] = landPoint.x;
        tranData.contextDataF32[1] = landPoint.y;
        tranData.contextDataF32[2] = landPoint.z;

        xVec3 boxUpperWorld;
        xMat4x3ToWorld(&boxUpperWorld, &isectrigger->frame->mat, &isectrigger->triggerBox.upper);
        tranData.contextDataF32[3] = boxUpperWorld.y - npcPos.y;
        PushTransient(getJumpBehavior(), &tranData);
        return true;
    }

    if (npc->inJumpVolume && !isectrigger) {
        npc->inJumpVolume = false;
    }

    return false;
}

bool zBehaviorManager::TestForShieldBehaviorChange(F32)
{
    if (!getCurrentBehavior()->DodgeTransitionAllowable()) {
        return false;
    }

    if (!getShieldBehavior()) {
        return false;
    }

    if (!((zNPCCommon*)getCurrentBehavior()->getOwner())->ShieldHasEnergyToDeploy()) {
        return false;
    }

    xVec3 poi;
    U32 shieldDir = zNPCDodgeListGetDodgeDirection(getCurrentBehavior()->getOwner(), poi);
    if (shieldDir == 0) {
        return false;
    }

    S32 playerCount = CURPLAYERS.size();
    for (S32 i = 0; i < playerCount; i++) {
        if (CURPLAYERS[i] && CURPLAYERS[i]->IsDoingNuke()) {
            return false;
        }
    }

    zNPCMeleeShield* shield = (zNPCMeleeShield*)getShieldBehavior();
    if (shield) {
        if (shield == getCurrentBehavior()) {
            shield->KeepShielding();
        } else {
            shield->SetupShield(shieldDir, poi);
            setBehavior(shield);
        }
        return true;
    }

    return false;
}

bool zBehaviorManager::TestForDeathVolumeBehaviorChange(F32)
{
    zNPCCommon* npc = (zNPCCommon*)getCurrentBehavior()->getOwner();
    xVec3 npcPos = npc->frame->mat.pos;
    zCombat* npcCombat = npc->get_combat();

    zEntTrigger* trigger = zSpecialTriggersTree::IntersectingSphere(npcPos, npc->bound.sph.r, eNPCDeathVolume, 0);
    if (trigger && npcCombat && npcCombat->currentHitPoints > 0) {
        zCombatDamageInfo dmInfo;
        dmInfo.from = trigger;
        dmInfo.damage = npcCombat->currentHitPoints;
        if (npc->manager.getCurrentBehavior()->DamageTransitionAllowable()) {
            dmInfo.source = zHS_GENERAL;
        } else {
            dmInfo.source = zHS_LASERBEAM;
        }
        dmInfo.target = zHT_GENERAL;
        dmInfo.knockback = xVec3::m_Null;
        dmInfo.hitLocation = xVec3::m_Null;
        dmInfo.direction = xVec3::m_Null;

        if (getCurrentBehavior() != getProjectileBehavior() && getCurrentBehavior() != getThrowBehavior()) {
            damage(dmInfo);
        } else if ((((zNPCMeleeProjectile*)getCurrentBehavior())->flags & 0x18) == 0x10) {
            damage(dmInfo);
        }

        npc->deliver_damage(dmInfo);
        return true;
    }

    return false;
}

void zBehaviorManager::testForBehaviorChange(F32 dt)
{
    behavior* changeTo = getCurrentBehavior()->runTests(dt);

    zNPCCommon* npc = (zNPCCommon*)getCurrentBehavior()->getOwner();
    xVec3* npcPos = (xVec3*)xEntGetPos(npc);
    if (getCurrentBehavior()->EscapeNoEnterTransitionAllowable() &&
        zSpecialTriggersTree::IntersectingSphere(*npcPos, npc->bound.sph.r, eNoEnterVolume, eNPCJumpVolume)) {
        setBehavior(getEscapeNoEnterBehavior());
        return;
    }

    if (!TestForJumpBehaviorChange(dt) && !TestForShieldBehaviorChange(dt) && !TestForDeathVolumeBehaviorChange(dt) &&
        changeTo) {
        setBehavior(changeTo);
    }
}

bool zBehaviorManager::testForCompleteChange(F32)
{
    behavior* transient = transientBehavior[transientTotal - 1].transient;
    if (transient->isTransientComplete()) {
        PopTransient();
        return true;
    }

    return false;
}

void zBehaviorManager::preupdate(F32)
{
    if (transientTotal != 0) {
        behavior* transient = transientBehavior[transientTotal - 1].transient;

        if (transient->behaviorFlags & zBEHAVIORFLAG_Attack) {
            zNPCCommon* npc = (zNPCCommon*)transient->getOwner();
            npc->TellTargetAboutUs();
        }
    } else {
        if (behaviorCurrentNonTransient->behaviorFlags & zBEHAVIORFLAG_Attack) {
            zNPCCommon* npc = (zNPCCommon*)behaviorCurrentNonTransient->getOwner();
            npc->TellTargetAboutUs();
        }
    }
}

void zBehaviorManager::update(F32 dt)
{
    zNPCCommon* npc = (zNPCCommon*)behaviorCurrentNonTransient->getOwner();
    zNPCFootstepsManager::UpdateFootsteps(npc, dt);

    if (transientTotal != 0) {
        S32 originalTotal = transientTotal;
        behavior* transient = transientBehavior[transientTotal - 1].transient;
        transient->updateBehavior(dt);

        if (originalTotal != transientTotal) {
            return;
        }

        if (testForCompleteChange(dt))
            return;
    } else {
        behaviorCurrentNonTransient->updateBehavior(dt);
    }

    inStateTimer += dt;

    testForBehaviorChange(dt);
}

void zBehaviorManager::addBehavior(behavior* new_behavior, S32 priority)
{
    if (priority == -1) {
        if (behaviorEndOfList)
            priority = behaviorEndOfList->priority + 1;
        else
            priority = 1;
    }

    behavior_node* node = &behaviorList;
    while (node) {
        if (!node->next || node->priority > priority) {
            behavior_node* inserted_node = (behavior_node*)xMEMALLOC(sizeof(behavior_node), 0);
            inserted_node->delay = 0.0f;
            inserted_node->data = new_behavior;
            inserted_node->priority = priority;

            behavior_node* pre = node;
            behavior_node* post = node->next;

            pre->next = inserted_node;

            inserted_node->previous = pre;
            inserted_node->next = post;

            if (post) {
                post->previous = inserted_node;
            }

            behaviorEndOfList = behaviorList.next;
            while (behaviorEndOfList->next)
                behaviorEndOfList = behaviorEndOfList->next;

            return;
        }

        node = node->next;
    }
}

void zBehaviorManager::setBehavior(behavior* new_behavior)
{
    behavior* prevBehavior = getCurrentBehavior();
    if (prevBehavior && (prevBehavior->behaviorFlags & zBEHAVIORFLAG_Uninterruptable)) {
        return;
    }

    ResetTransients(false);

    if (new_behavior != behaviorCurrentNonTransient || new_behavior == behaviorDamage) {
        behaviorCurrentNonTransient->ClearTestWaitTimers();

        behavior* const previous_behavior = behaviorCurrentNonTransient;
        behaviorCurrentNonTransient = new_behavior;

        if (enteredBehavior && previous_behavior) {
            enteredBehavior = 0;
            previous_behavior->exitBehavior();
        }

        if (!enteredBehavior && behaviorCurrentNonTransient) {
            enteredBehavior = 1;
            behaviorCurrentNonTransient->enterBehavior(previous_behavior);
        }

        ResetTimeInState();
    }
}

void zBehaviorManager::preRender()
{
    getCurrentBehavior()->preRender();
}

void zBehaviorManager::render()
{
    getCurrentBehavior()->render();
}

void zBehaviorManager::reset()
{
    U16 beforeFlags = getOwner()->baseFlags;
    getOwner()->baseFlags &= (U8)~k_XBASE_IS_ENABLED;

    ResetTransients(true);

    if (enteredBehavior && behaviorCurrentNonTransient) {
        behaviorCurrentNonTransient->exitBehavior();
        enteredBehavior = 0;
    }

    behavior_node* node = behaviorList.next;
    while (node) {
        node->data->setup();
        node->data->reset();
        node = node->next;
    }

    behaviorCurrentNonTransient = behaviorDefault;

    enteredBehavior = 1;
    behaviorCurrentNonTransient->enterBehavior(NULL);

    ResetTimeInState();

    getOwner()->baseFlags = beforeFlags;
}

void zBehaviorManager::exit()
{
    ResetTransients(false);
    behavior* curBehavior = getCurrentBehavior();
    if (curBehavior)
        curBehavior->SetAsNotCurrent();
}

bool behavior::JumpTransitionAllowable()
{
    return ((zNPCCommon*)owner)->HasJumpAbility();
}

bool behavior::DodgeTransitionAllowable()
{
    return ((zNPCCommon*)owner)->HasDodgeAbility();
}

bool behavior::inAnimState(const char* state, F32 look_ahead, xModelInstance* model) const
{
    return inAnimState(xStrHash(state), look_ahead, model);
}

bool behavior::inAnimStateRange(U32 stateIDstart, U32 stateIDend, F32 look_ahead, xModelInstance* model) const
{
    if (!model) {
        model = owner->model;
    }

    xAnimState* astate = model->Anim->Single->State;
    if (!astate) {
        return false;
    } else if (astate->ID < stateIDstart) {
        return false;
    } else if (astate->ID > stateIDend) {
        return false;
    }

    if (look_ahead <= 0.0f) {
        return true;
    }

    switch (astate->Flags & AnimState_EndMask) {
    case AnimState_EndStop:
    case AnimState_EndTransition: {
        F32 duration = astate->Data->Duration;
        return model->Anim->Single->Time + look_ahead * model->Anim->Single->CurrentSpeed <= duration;
    }

    case AnimState_EndLoop:
        return true;
    }

    return false;
}

bool behavior::inAnimState(U32 stateID, F32 look_ahead, xModelInstance* model) const
{
    if (!model) {
        model = owner->model;
    }

    xAnimState* astate = model->Anim->Single->State;
    if (!astate) {
        return false;
    } else if (stateID != astate->ID) {
        return false;
    }

    if (look_ahead <= 0.0f) {
        return true;
    }

    switch (astate->Flags & AnimState_EndMask) {
    case AnimState_EndStop:
    case AnimState_EndTransition: {
        F32 duration = astate->Data->Duration;
        return model->Anim->Single->Time + look_ahead * model->Anim->Single->CurrentSpeed <= duration;
    }

    case AnimState_EndLoop:
        return true;
    }

    return false;
}

bool behavior::isAnimStateStopped(const char* state, xModelInstance* model) const
{
    return isAnimStateStopped(xStrHash(state), model);
}

bool behavior::isAnimStateStopped(U32 stateID, xModelInstance* model) const
{
    if (!model) {
        model = owner->model;
    }

    xAnimState* astate = model->Anim->Single->State;
    if (!astate) {
        return false;
    } else if (stateID != astate->ID) {
        return false;
    }

    if (astate->Flags & AnimState_EndMask) {
        return false;
    }

    return model->Anim->Single->Time >= astate->Data->Duration && model->Anim->Single->CurrentSpeed == 0.0f;
}

F32 behavior::getAnimDuration()
{
    xModelInstance* model = owner->model;
    xAnimState* astate = model->Anim->Single->State;

    return astate->Data->Duration * model->Anim->Single->CurrentSpeed;
}

F32 behavior::getAnimTime()
{
    xModelInstance* model = owner->model;

    return model->Anim->Single->Time;
}

void behavior::setAnimState(U32 new_stateID, F32 blend, xModelInstance* model)
{
    if (!model) {
        model = owner->model;
    }

    xAnimTransition* transition = xAnimTempTransitionAlloc();
    if (0.0f == blend) {
        transition->BlendRecip = 0.0f;
    } else {
        transition->BlendRecip = 1.0f / blend;
    }

    transition->Dest = xAnimTableGetStateID(model->Anim->Table, new_stateID);

    if (transition->Dest) {
        xAnimPlayStartTransition(model->Anim, transition);
    }
}

void behavior::setAnimState(const char* new_state, F32 blend, xModelInstance* model)
{
    setAnimState(xStrHash(new_state), blend, model);
}

void behavior::setAnimState(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model)
{
    setAnimState(xStrHash(new_state), blend, dest_time, model);
}

void behavior::setAnimState(U32 new_stateID, F32 blend, F32 dest_time, xModelInstance* model)
{
    if (!model) {
        model = owner->model;
    }

    xAnimTransition* transition = xAnimTempTransitionAlloc();
    if (0.0f == blend) {
        transition->BlendRecip = 0.0f;
    } else {
        transition->BlendRecip = 1.0f / blend;
    }

    transition->Dest = xAnimTableGetStateID(model->Anim->Table, new_stateID);
    transition->DestTime = dest_time;

    if (transition->Dest) {
        xAnimPlayStartTransition(model->Anim, transition);
    }
}

bool behavior::hasAnimEnded(xModelInstance* model)
{
    if (!model) {
        model = owner->model;
    }

    xAnimState* astate = model->Anim->Single->State;

    switch (astate->Flags & AnimState_EndMask) {
    case AnimState_EndStop: {
        F32 duration = astate->Data->Duration;
        return model->Anim->Single->Time >= duration;
    }

    case AnimState_EndLoop:
    case AnimState_EndTransition:
        return false;
    }

    return false;
}

void behavior::addTest(behavior* destBehavior, testFunc inTestFunc, char* description, F32 waitTime)
{
    testNode* append_node = (testNode*)xMEMALLOC(sizeof(testNode), 0);
    append_node->testFunction = inTestFunc;
    append_node->changeToBehavior = destBehavior;
    append_node->waitTime = waitTime;
    append_node->remainingTime = 0.0f;
    append_node->next = NULL;

    testNode* node = &testList;
    while (node->next)
        node = node->next;

    node->next = append_node;
}

void behavior::addTest(behavior* destBehavior, testFunc inTestFunc)
{
    addTest(destBehavior, inTestFunc, "undefined", 0.0f);
}

void behavior::replaceTest(behavior* oldDestBehavior, testFunc oldTestFunc, behavior* newDestBehavior, testFunc newTestFunc, char* description)
{
    testNode* node = &testList;
    while (node) {
        if (node->changeToBehavior == oldDestBehavior && node->testFunction == oldTestFunc) {
            break;
        }

        node = node->next;
    }

    if (node) {
        node->testFunction = newTestFunc;
        node->changeToBehavior = newDestBehavior;
    }
}

void behavior::replaceTest(behavior* oldDestBehavior, testFunc oldTestFunc, behavior* newDestBehavior, testFunc newTestFunc)
{
    replaceTest(oldDestBehavior, oldTestFunc, newDestBehavior, newTestFunc, "undefined");
}

void behavior::insertTest(behavior* oldDestBehavior1, testFunc oldTestFunc1, behavior* oldDestBehavior2, testFunc oldTestFunc2, behavior* newDestBehavior, testFunc newTestFunc, char* description)
{
    testNode* node = &testList;
    while (node && node->next) {
        // BUG: assigns the test functions, = instead of ==
        if (node->changeToBehavior == oldDestBehavior1 && (node->testFunction = oldTestFunc1) &&
            node->next->changeToBehavior == oldDestBehavior2 && (node->next->testFunction = oldTestFunc2)) {
            testNode* insert_node = (testNode*)xMEMALLOC(sizeof(testNode), 0);
            insert_node->testFunction = newTestFunc;
            insert_node->changeToBehavior = newDestBehavior;

            insert_node->next = node->next;
            node->next = insert_node;
            return;
        }

        node = node->next;
    }
}

void behavior::insertTest(behavior* oldDestBehavior1, testFunc oldTestFunc1, behavior* oldDestBehavior2, testFunc oldTestFunc2, behavior* newDestBehavior, testFunc newTestFunc)
{
    insertTest(oldDestBehavior1, oldTestFunc1, oldDestBehavior2, oldTestFunc2, newDestBehavior, newTestFunc, "undefined");
}

behavior* behavior::runTests(F32 seconds)
{
    testNode* node = testList.next;
    while (node) {
        if (node->waitTime) {
            node->remainingTime -= seconds;
        }

        while (node->remainingTime <= 0.0f) {
            if (node->waitTime) {
                node->remainingTime += node->waitTime;
            }

            if (node->testFunction(owner, this, node->changeToBehavior)) {
                return node->changeToBehavior;
            }

            if (!node->waitTime) {
                break;
            }
        }

        node = node->next;
    }

    return NULL;
}

void behavior::ClearTestWaitTimers()
{
    testNode* node = testList.next;
    while (node) {
        node->remainingTime = 0.0f;
        node = node->next;
    }
}

behavior::behavior()
{
    testList.next = NULL;
    behaviorFlags = 0;
}

bool behavior::isAttackState()
{
    if (behaviorFlags & zBEHAVIORFLAG_Attack) {
        return true;
    }

    return false;
}

void zBehaviorManager::PushTransient(behavior* pushTransient, zTransientNodeData* initData)
{
    behavior* prevBehavior = getCurrentBehavior();
    if (prevBehavior->behaviorFlags & zBEHAVIORFLAG_Uninterruptable) {
        return;
    }

    prevBehavior->SetAsNotCurrent();

    transientBehavior[transientTotal].transient = pushTransient;
    memset(&transientBehavior[transientTotal].contextData, 0, sizeof(zTransientNodeData));
    zTransientNodeData* contextData = &transientBehavior[transientTotal].contextData;
    transientTotal++;
    memcpy(contextData, initData, sizeof(zTransientNodeData));
    pushTransient->setupTransientDataPtr(contextData);

    enteredBehavior = 1;
    pushTransient->enterBehavior(prevBehavior);
    ResetTimeInState();
}

void zBehaviorManager::PopTransient()
{
    transientTotal--;

    behavior* poppedTransient = transientBehavior[transientTotal].transient;

    if (enteredBehavior) {
        enteredBehavior = 0;
        poppedTransient->exitBehavior();
    }

    if (!enteredBehavior && transientTotal > 0) {
        zTransientNode* tnode = &transientBehavior[transientTotal - 1];
        behavior* nextTransient = tnode->transient;
        zTransientNodeData* contextData = &tnode->contextData;
        nextTransient->setupTransientDataPtr(contextData);
        enteredBehavior = 1;
        nextTransient->enterBehavior(poppedTransient);
    }
    else if (!enteredBehavior) {
        enteredBehavior = 1;
        behaviorCurrentNonTransient->enterBehavior(poppedTransient);
    }

    ResetTimeInState();
}

void zBehaviorManager::ResetTransients(bool enterCurBehavior)
{
    while (transientTotal > 0) {
        behavior* prevBehavior = NULL;
        if (transientTotal > 0) {
            prevBehavior = transientBehavior[transientTotal - 1].transient;
        }

        if (enteredBehavior) {
            transientBehavior[transientTotal - 1].transient->exitBehavior();
            enteredBehavior = 0;
        }

        if (enterCurBehavior && transientTotal == 1) {
            enteredBehavior = 1;
            behaviorCurrentNonTransient->enterBehavior(prevBehavior);
            ResetTimeInState();
        } else if (transientTotal > 1) {
            enteredBehavior = 1;
            transientBehavior[transientTotal - 2].transient->enterBehavior(prevBehavior);
        }

        transientTotal--;
    }
}

behavior* zBehaviorManager::GetTransientTop()
{
    if (transientTotal <= 0) {
        return NULL;
    }

    return transientBehavior[transientTotal - 1].transient;
}
