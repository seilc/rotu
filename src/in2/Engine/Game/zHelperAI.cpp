#include "xCommon.h"
#include "zHelperAI.h"

#include "xCollide.h"
#include "xDraw.h"
#include "xGlobals.h"
#include "xGrid.h"
#include "xSurface.h"
#include "zCam.h"
#include "zCommonPlayer.h"
#include "zEntTrigger.h"
#include "zEvent.h"
#include "zFrozonePlayerActions.h"
#include "zGrid.h"
#include "zMeshNavigation.h"
#include "zMrIncrediblePlayerActions.h"
#include "zNPCCommon.h"
#include "zNPCMgrpv.h"
#include "zNPCProjectileExplodingGrub.h"
#include "zNPCProjectileGrub.h"
#include "zNPCProjectileMetalSheet.h"
#include "zNPCProjectileTrackingGrub.h"
#include "zPlatform.h"
#include "zQuaternion.h"
#include "zSurface.h"
#include "zUI.h"
#include "zUICustomHUD.h"

#include <string.h>

#define MAX_PROJECTILES 80 // GUESSED NAME

U8 zHelperAI::ProjectileDecisionTable[3][3] = { { 75, 25, 0 }, { 33, 33, 34 }, { 10, 45, 45 } };

class StaticObjectsCallBack
{
public:
    StaticObjectsCallBack(const xSphere& sphere, xCollis* coll, U8& index, U8& startIndex, U8& endIndex)
        : sphere(&sphere), coll(coll), index(index), startIndex(startIndex), endIndex(endIndex)
    {
    }

    bool operator()(xEnt& ent)
    {
        if (index >= k_XENT_MAX_COLL) {
            return false;
        }

        if (ent.baseType == eBaseTypePlayer || !(ent.chkby & ent.penby & k_XENT_COLLTYPE_PC)) {
            return true;
        }

        if (ent.baseType == eBaseTypeNPC) {
            zNPC::zNPCCommon& npc = (zNPC::zNPCCommon&)ent;
            bool isBoss = true;
            if (npc.GetNPCType() != NPC_TYPE_ROBOTTANK && npc.GetNPCType() != NPC_TYPE_BOSSUNDERMINERDRILL) {
                isBoss = false;
            }

            if (!npc.CanHelperAITarget() || xabs(ent.frame->mat.pos.y - sphere->center.y) > 2.5f || isBoss) {
                return true;
            }
        }

        coll[index].flags = k_HIT_CALC_ALL;
        xSphereHitsBound(sphere, &ent.bound, &coll[index]);
        if (!(coll[index].flags & k_HIT_IT)) {
            return true;
        }

        if (ent.collLev == k_XENT_COLLLEV_MODEL) {
            coll[index].flags = k_HIT_CALC_ALL;
            xModelInstance* collmod = ent.collModel ? ent.collModel : ent.model;
            xSphereHitsModel(sphere, collmod, &coll[index]);
            if (!(coll[index].flags & k_HIT_IT)) {
                return true;
            }
        }

        if (startIndex == endIndex) {
            startIndex = index;
            endIndex = index + 1;
        } else if (endIndex == index) {
            endIndex++;
        }

        coll[index].oid = ent.id;
        coll[index].optr = &ent;
        index++;
        return true;
    }

private:
    const xSphere* sphere;
    xCollis* coll;
    U8& index;
    U8& startIndex;
    U8& endIndex;
};

zHelperAI::zHelperAI()
{
    playerInput = NULL;
    memset(states, 0, sizeof(states));

    followState.SetFollowDistances(6.0f, 4.0f);
    closeFollowState.SetFollowDistances(2.5f, 1.5f);
    walkOnScreenState.SetFollowDistances(3.5f, 2.0f);

    states[zHelperAIState::eHelperAIState_Follow] = &followState;
    states[zHelperAIState::eHelperAIState_CloseFollow] = &closeFollowState;
    states[zHelperAIState::eHelperAIState_Guard] = &guardState;
    states[zHelperAIState::eHelperAIState_Attack] = &attackState;
    states[zHelperAIState::eHelperAIState_GetOutOfHumanPlayersWay] = &getOutOfWayState;
    states[zHelperAIState::eHelperAIState_GetOutOfNoEnterVolume] = &getOutOfNoEnterVolumeState;
    states[zHelperAIState::eHelperAIState_WalkOnScreen] = &walkOnScreenState;

    prevState = zHelperAIState::eHelperAIState_Follow;
    currentState = (zHelperAIState::eHelperAIState)-1;

    for (U32 i = 0; i < zHelperAIState::eHelperAIState_Count; i++) {
        states[i]->SetOwner(this);
        states[i]->SetStateID((zHelperAIState::eHelperAIState)i);
    }

    SetCurrentState(zHelperAIState::eHelperAIState_Follow);

    getOutOfWayTimer = 2.0f;
    attackStateEnabled = true;
    attackDelay = -1.0f;
    attackCount = 0;
    attackRange = 6.0f;
    comboEnabled = true;
    interactioning = false;
    reactingToProjectile = false;
    freezeTurnTimer = -1.0f;
    freezeCooldown = -1.0f;
    projectileDecision = eProjectileDecision_None;
    projectileDecisionMade = false;
    attackTarget = NULL;
    faceCameraTurnTimer = 0.2f;
    faceCameraDelay = 5.0f;
}

zHelperAI::~zHelperAI()
{
}

void zHelperAI::SceneEnter(zScene*)
{
    for (U32 i = 0; i < zHelperAIState::eHelperAIState_Count; i++) {
        states[i]->SceneEnter();
    }

    attackTarget = NULL;
}

void zHelperAI::SceneExit(zScene*)
{
}

void zHelperAI::Reset()
{
    offScreenTimer = 0.0f;
    prevState = zHelperAIState::eHelperAIState_Follow;
    currentState = (zHelperAIState::eHelperAIState)-1;
    SetCurrentState(zHelperAIState::eHelperAIState_Follow);
    projectileDecision = eProjectileDecision_None;
    projectileDecisionMade = false;
    projectileDecisionTimer = 5.0f;
}

void zHelperAI::SetPlayer(zPlayer* newPlayer)
{
    player = newPlayer;
    if (newPlayer) {
        interactioning = ((zCommonPlayer*)newPlayer)->IsInteractioning();
    }

    Reset();
}

zPlayer* zHelperAI::GetHumanPlayer() const
{
    return CURPLAYERS[player->index == 0];
}

void zHelperAI::SetPlayerInput(zPlayerInput* input)
{
    playerInput = input;
    SetCurrentState(zHelperAIState::eHelperAIState_Follow);
}

void zHelperAI::EnableAttackState(bool enable)
{
    attackStateEnabled = enable;
}

void zHelperAI::SetCurrentState(zHelperAIState::eHelperAIState state)
{
    if (state == currentState) {
        if (state == zHelperAIState::eHelperAIState_Guard) {
            states[currentState]->EnterState();
        }
        return;
    }

    if (currentState == -1) {
        prevState = zHelperAIState::eHelperAIState_Follow;
    } else {
        if (currentState != zHelperAIState::eHelperAIState_Attack) {
            prevState = currentState;
        }
        states[currentState]->ExitState();
    }

    currentState = state;
    states[currentState]->EnterState();

    if (playerInput) {
        playerInput->Clear();
    }
}

zHelperAIState::eHelperAIState zHelperAI::GetPrevState() const
{
    return prevState;
}

void zHelperAI::WalkOnScreen(zPlayerInput* input)
{
    playerInput = input;
    SetCurrentState(zHelperAIState::eHelperAIState_WalkOnScreen);
}

void zHelperAI::WorldToAnalogDeflection(F32 x, F32 z, F32* analogX, F32* analogY)
{
    F32 angle = xatan2(z, x);
    xMat4x3 camMat;
    camMat = zCamGetMatrix();
    angle = xClampAngle0_2PI(angle - xatan2(camMat.right.z, camMat.right.x));
    *analogX = 2.0f * icos(angle);
    *analogY = 2.0f * isin(angle);
}

void zHelperAI::DoStaticCollisions()
{
    xSphere sphere;
    sphere.center = player->frame->mat.pos;

    xEntCollis* collis = player->collis;
    xCollis& coll = collis->colls[collis->idx];
    coll.flags = k_HIT_CALC_DIST;

    xBound tempBound;
    tempBound.type = k_XBOUNDTYPE_SPHERE;

    collis->stat_sidx = collis->idx;
    collis->stat_eidx = collis->idx;

    sphere.r = 3.0f;
    xQuickCullForSphere(&tempBound.qcd, &sphere);
    tempBound.sph = sphere;

    StaticObjectsCallBack checkStatics(sphere, collis->colls, collis->idx, collis->stat_sidx, collis->stat_eidx);
    xGridCheckBound(colls_grid, tempBound, tempBound.qcd, checkStatics);
    xGridCheckBound(colls_oso_grid, tempBound, tempBound.qcd, checkStatics);

    collis->npc_sidx = collis->idx;
    collis->npc_eidx = collis->idx;

    sphere.r = attackRange;
    xQuickCullForSphere(&tempBound.qcd, &sphere);
    tempBound.sph = sphere;

    StaticObjectsCallBack checkNPCs(sphere, collis->colls, collis->idx, collis->npc_sidx, collis->npc_eidx);
    xGridCheckBound(npcs_grid, tempBound, tempBound.qcd, checkNPCs);

    if (collis->stat_eidx >= collis->stat_sidx) {
        staticCollisionCount = collis->stat_eidx - collis->stat_sidx;
    } else {
        staticCollisionCount = 0;
    }

    if (collis->npc_eidx >= collis->npc_sidx) {
        npcCollisionCount = collis->npc_eidx - collis->npc_sidx;
    } else {
        npcCollisionCount = 0;
    }
}

bool zHelperAI::SwitchToAttackState(F32 dt)
{
    if (!attackStateEnabled) {
        return false;
    }

    if (((zCommonPlayer*)player)->actionManager.GetCurrentActionID() == 0x12) {
        return false;
    }

    if (attackDelay > 0.0f) {
        attackDelay -= dt;
        return false;
    }

    if (npcCollisionCount <= 0) {
        if (GetHumanPlayer()->GetPlayerInput().GetActionTimer() >= 4.0f) {
            attackRange = 0.1f;
        } else {
            switch (currentState) {
            case zHelperAIState::eHelperAIState_Follow:
                attackRange = 6.0f;
                break;
            case zHelperAIState::eHelperAIState_CloseFollow:
                attackRange = 3.0f;
                break;
            case zHelperAIState::eHelperAIState_Guard:
            default:
                attackRange = 5.0f;
                break;
            }
        }
    }

    S32 i;
    for (i = 0; i < zNPCMgrSelf()->GetInstanceCount(NPC_TYPE_ROBOTTANK); i++) {
        zNPC::zNPCInstance* inst = zNPCMgrSelf()->GetInstance(NPC_TYPE_ROBOTTANK, i);
        if (inst->ShouldHaveData()) {
            attackTarget = (zNPC::zNPCCommon*)inst->get_data();
            if (attackTarget && inst->get_flags().activated) {
                break;
            }
            attackTarget = NULL;
        } else {
            attackTarget = NULL;
        }
    }

    for (i = 0; !attackTarget && i < zNPCMgrSelf()->GetInstanceCount(NPC_TYPE_BOSSUNDERMINERDRILL); i++) {
        zNPC::zNPCInstance* inst = zNPCMgrSelf()->GetInstance(NPC_TYPE_BOSSUNDERMINERDRILL, i);
        if (inst->ShouldHaveData()) {
            attackTarget = (zNPC::zNPCCommon*)inst->get_data();
            if (attackTarget && inst->get_flags().activated) {
                break;
            }
            attackTarget = NULL;
        } else {
            attackTarget = NULL;
        }
    }

    if (zNPCMgrSelf()->GetInstanceCount(NPC_TYPE_ROBOTTANK) == 0 &&
        zNPCMgrSelf()->GetInstanceCount(NPC_TYPE_BOSSUNDERMINERDRILL) == 0) {
        attackTarget = NULL;
    }

    if (attackTarget) {
        F32 dist = player->frame->mat.pos.Distance(attackTarget->frame->mat.pos);
        F32 range = attackRange + attackTarget->bound.sph.r;
        if (dist <= range && attackTarget->GetAIHelperHintSafeDistance() <= range) {
            return npcCollisionCount <= 0;
        }
        return npcCollisionCount > 0;
    }

    return npcCollisionCount > 0;
}

bool zHelperAI::GetOutOfHumanPlayersWay(F32 dt)
{
    F32 minDistance = GetCurrentState() == zHelperAIState::eHelperAIState_Follow ? 1.5f : 1.35f;
    F32 resetTime = GetCurrentState() == zHelperAIState::eHelperAIState_Follow ? 2.0f : 2.0f;

    zPlayer* humanPlayer = GetHumanPlayer();
    if (humanDistance <= minDistance) {
        if (humanPlayer && player && strstr(humanPlayer->model->Anim->Single->State->Name, "Run")) {
            getOutOfWayTimer = -1.0f;
            return true;
        }

        if (getOutOfWayTimer < 0.0f) {
            return true;
        }

        getOutOfWayTimer -= dt;
    } else {
        getOutOfWayTimer = resetTime;
    }

    return false;
}

void zHelperAI::ClearStaticCollisions()
{
    xEntCollis* collis = player->collis;
    collis->idx = 0;
    collis->env_eidx = 0;
    collis->env_sidx = 0;
    collis->npc_eidx = 0;
    collis->npc_sidx = 0;
    collis->dyn_eidx = 0;
    collis->dyn_sidx = 0;
    collis->stat_eidx = 0;
    collis->stat_sidx = 0;
    memset(collis->colls, 0, sizeof(collis->colls));
}

bool zHelperAI::CheckJumpAndNoEnterVolumes(xVec3 direction, F32 radius, U32 triggerFilter, U32 entFilter)
{
    zEntTrigger* trigger =
        zSpecialTriggersTree::IntersectingSphere(player->frame->mat.pos, radius, triggerFilter, entFilter);
    if (trigger) {
        xTriggerAsset asset = zEntTriggerAsset(*trigger);
        if ((triggerFilter & eJumpVolume) && (asset.flags & eJumpVolume)) {
            if (zSpecialTriggersTree::xEntIntersectsJumpTrigger(*player, *trigger, direction, jumpLandingPos,
                                                               GetHumanPlayer(), &jumpDirection)) {
                jumpVolume = trigger;
                return true;
            }
        } else if ((triggerFilter & eNoEnterVolume) && (asset.flags & eNoEnterVolume)) {
            xVec3 away;
            away.Sub(player->frame->mat.pos, trigger->frame->mat.pos);
            away.normalize();

            xSphere sphere;
            xMat4x3ToLocal(&sphere.center, &trigger->frame->mat, &player->frame->mat.pos);
            sphere.r = 0.1f;

            xIsect isect;
            iBoxIsectSphere(&trigger->triggerBox, &sphere, &isect);
            if (direction.dot(away) >= -0.2f && !(isect.penned <= 0.0f)) {
                noEnterVolume = NULL;
                jumpLandingPos.assign(0.0f);
                jumpDirection.assign(0.0f);
                return false;
            }

            noEnterVolume = trigger;
            jumpLandingPos.assign(0.0f);
            jumpDirection.assign(0.0f);
            return true;
        }
    }

    if (triggerFilter & eJumpVolume) {
        jumpVolume = NULL;
    } else {
        noEnterVolume = NULL;
    }

    jumpLandingPos.assign(0.0f);
    jumpDirection.assign(0.0f);
    return false;
}

bool zHelperAI::OkToJump() const
{
    const char* noJumpAnims[] = { "Fall", "Land01", "LandHigh01", "Skid", "JumpStart" };
    U32 i;
    xAnimSingle* single = player->model->Anim->Single;
    for (i = 0; i < ARRAY_LENGTH(noJumpAnims); i++) {
        if (strstr(single->State->Name, noJumpAnims[i])) {
            return false;
        }
    }

    return true;
}

bool zHelperAI::JumpIfNeeded(zMeshPosition& start, zMeshPosition& end, xVec3& direction)
{
    zCommonPlayer* commonPlayer = (zCommonPlayer*)player;
    bool jumping = player->GetJump() != NULL;
    if (!jumping && start.Valid() && end.Valid() && commonPlayer->actionManager.GetCurrentActionID() != 0x12) {
        start.GetPoint();

        xVec3 moveDir;
        zMeshNavigationGetDirection(start, end, player->bound.sph.r, moveDir);

        jumping = CheckJumpAndNoEnterVolumes(moveDir, player->bound.sph.r, eJumpVolume, ePlayerJumpVolume);
        jumping = jumping && OkToJump();

        if (jumping) {
            zHelperAIJump* jump = &commonPlayer->helper_ai_jump;

            xVec3 boxUpper;
            xMat4x3ToWorld(&boxUpper, &jumpVolume->frame->mat, &jumpVolume->triggerBox.upper);
            xVec3 boxLower;
            xMat4x3ToWorld(&boxLower, &jumpVolume->frame->mat, &jumpVolume->triggerBox.lower);
            boxLower.y -= player->bound.sph.r;
            boxUpper.y += player->bound.sph.r;

            zMeshPosition landing(start);
            landing.UpdatePosition(jumpLandingPos, &boxLower.y, &boxUpper.y);
            if (!landing.Valid()) {
                landing.FindAnyValidAutoY(jumpLandingPos, ePlayerJumpVolume, false);
                if (!landing.Valid()) {
                    zMeshPosition::GetClosestPosition(jumpLandingPos, landing);
                }
            }

            if (landing.Valid()) {
                F32 dy = jumpLandingPos.y - landing.GetPoint().y;
                F32 height = boxUpper.y - player->frame->mat.pos.y;
                jumpLandingPos.y -= dy;
                if (dy < 0.0f) {
                    xVec3 oldLandingPos;
                    oldLandingPos = jumpLandingPos;
                    jumpLandingPos.AddScale(jumpDirection, player->bound.sph.r);
                    landing.UpdatePosition(jumpLandingPos, &boxLower.y, &boxUpper.y);
                    if (!landing.Valid()) {
                        landing.FindAnyValidAutoY(jumpLandingPos, ePlayerJumpVolume, false);
                        if (!landing.Valid()) {
                            zMeshPosition::GetClosestPosition(jumpLandingPos, landing);
                        }
                    }

                    if (!landing.Valid()) {
                        playerInput->on.jump = false;
                        playerInput->pressed.jump = false;
                        return false;
                    }
                }

                jump->Configure(player->frame->mat.pos, jumpLandingPos, 20.0f, height);
                commonPlayer->SetJump(&commonPlayer->helper_ai_jump);

                zMeshNavigationGetDirection(start, landing, player->bound.sph.r, direction);

                playerInput->stick2.x = 0.0f;
                playerInput->stick2.y = 0.0f;
                playerInput->pressed.contextMove = false;
                playerInput->on.contextMove = false;
                playerInput->pressed.actionMove = false;
                WorldToAnalogDeflection(moveDir.x, moveDir.z, &playerInput->stick1.x, &playerInput->stick1.y);
                playerInput->stick1.x = CLAMP(playerInput->stick1.x, -1.0f, 1.0f);
                playerInput->stick1.y = CLAMP(playerInput->stick1.y, -1.0f, 1.0f);
                xVec3Dist(&jumpLandingPos, &start.GetPoint());
            } else {
                playerInput->on.jump = false;
                playerInput->pressed.jump = false;
                return false;
            }
        }
    }

    return jumping;
}

bool zHelperAI::IsNearNoEnterVolume(xVec3 direction, F32 radius)
{
    player->GetValidMeshPos().GetPoint();
    return CheckJumpAndNoEnterVolumes(direction, radius, eNoEnterVolume, ePlayerJumpVolume);
}

xVec3 zHelperAI::ChooseBestMoveDirection(xVec3 direction, F32 distance, F32 minDistance, bool towardHuman)
{
    xVec3 noDisp;
    noDisp.assign(0.0f);

    xVec3 testDir, bestDir;
    bestDir = direction;
    direction.length();

    F32 angle, bestDist = 0.0001f, bestHumanDist = HUGE;
    for (angle = -1.5714285f; angle <= 1.5714285f; angle += 0.6285714f) {
        testDir.x = -(direction.x * icos(angle) - direction.z * isin(angle));
        testDir.y = 0.0f;
        testDir.z = -(direction.x * isin(angle) + direction.z * icos(angle));

        xVec3 disp;
        disp.Scale(testDir, distance);
        zMeshNavigationCommon::SimpleSweptSphereCollide(*player, player->bound.sph, noDisp, disp);
        F32 dist = disp.length();

        zMeshPosition testPos, validPos;
        validPos = player->GetValidMeshPos();
        testPos = validPos;

        xVec3 testPoint;
        testPoint = testDir;
        testPoint.Scale(dist);
        testPoint.Add(validPos.GetPoint());
        testPos.FindAnyValidAutoY(testPoint, ePlayerJumpVolume, false);

        if (testPos.IsMeshEnabled() && testPos.Valid()) {
            if (towardHuman && dist >= minDistance) {
                xVec3 endPoint;
                endPoint.assign(0.0f);
                if (bestDist > EPSILON) {
                    endPoint.AddScale(testDir, dist);
                } else {
                    endPoint.AddScale(testDir, dist);
                }
                endPoint.Add(validPos.GetPoint());

                F32 humanDist = endPoint.Distance(GetHumanPlayer()->GetValidMeshPos().GetPoint());
                if (humanDist < bestHumanDist) {
                    bestDir = testDir;
                    bestDist = dist;
                    bestHumanDist = humanDist;
                }
            } else if (bestDist <= dist) {
                bestDir = testDir;
                bestDist = dist;
            }
        }
    }

    if (bestDist > EPSILON) {
        bestDir.Scale(bestDist);
    } else {
        bestDir.Scale(0.001f);
    }

    return bestDir;
}

void zHelperAI::FreezeProjectiles(F32 dt)
{
    zNPCProjectile* projectiles[MAX_PROJECTILES];
    xVec3 projectilePos, toProjectile, toClosest;
    S32 i;
    bool found;
    S32 count;
    F32 closestDist;
    zNPCProjectileSystem<zNPCProjectileGrub, 40>* grubSystem = zNPCProjectileGrub::GetSystem();
    zNPCProjectileSystem<zNPCProjectileTrackingGrub, 40>* trackingGrubSystem = zNPCProjectileTrackingGrub::GetSystem();
    xVec3 playerPos = player->frame->mat.pos;

    if (freezeCooldown >= 0.0f) {
        freezeCooldown -= dt;
        return;
    }

    if (grubSystem->GetActiveCount() <= 0 && trackingGrubSystem->GetActiveCount() <= 0) {
        playerInput->stick2.x = 0.0f;
        playerInput->stick2.y = 0.0f;
        playerInput->pressed.contextMove = false;
        playerInput->on.contextMove = false;
        reactingToProjectile = false;
        freezeTurnTimer = -1.0f;
        freezeCooldown = -1.0f;
        return;
    }

    found = false;
    count = 0;
    for (i = 0; i < grubSystem->GetActiveCount(); i++) {
        projectiles[count++] = grubSystem->Get(i);
    }

    for (i = 0; i < trackingGrubSystem->GetActiveCount(); i++) {
        projectiles[count++] = trackingGrubSystem->Get(i);
    }

    closestDist = HUGE;
    for (i = 0; i < count; i++) {
        projectilePos = projectiles[i]->GetPosition();
        toProjectile.Sub(playerPos, projectilePos);
        F32 dist = toProjectile.length();
        if (dist > 5.5f) {
            continue;
        }

        if (5.5f >= dist) {
            closestDist = dist;
            found = true;
            toClosest = toProjectile;
            i++;
            break;
        }
    }

    for (; found && i < count; i++) {
        projectilePos = projectiles[i]->GetPosition();
        toProjectile.Sub(playerPos, projectilePos);
        F32 dist = toProjectile.length();
        if (dist > 5.5f) {
            continue;
        }

        if (dist < closestDist) {
            closestDist = dist;
            toClosest = toProjectile;
        }
    }

    if (found) {
        toClosest.negate();
        toClosest.y = 0.0f;
        toClosest.normalize();

        F32 facing = toClosest.dot(player->frame->mat.at);
        if (facing >= 0.985f && facing <= 1.0f) {
            playerInput->stick1.x = 0.0f;
            playerInput->stick1.y = 0.0f;
            playerInput->stick2.x = 0.0f;
            playerInput->stick2.y = 0.0f;
            if (!playerInput->pressed.contextMove) {
                playerInput->pressed.contextMove = true;
                playerInput->on.contextMove = true;
                freezeCooldown = 1.0f;
            }
            freezeTurnTimer = -1.0f;
        } else if (freezeTurnTimer >= 0.0f) {
            freezeTurnTimer -= dt;
            WorldToAnalogDeflection(toClosest.x, toClosest.z, &playerInput->stick1.x, &playerInput->stick1.y);
        } else {
            freezeTurnTimer = 0.3f;
            playerInput->stick1.x = 0.0f;
            playerInput->stick1.y = 0.0f;
        }

        reactingToProjectile = true;
    } else if (freezeCooldown <= 0.0f) {
        playerInput->stick2.x = 0.0f;
        playerInput->stick2.y = 0.0f;
        playerInput->pressed.contextMove = false;
        playerInput->on.contextMove = false;
        reactingToProjectile = false;
        freezeCooldown = -1.0f;
    }
}

void zHelperAI::DodgeProjectiles(F32)
{
    zNPCProjectile* projectiles[MAX_PROJECTILES];
    xVec3 projectilePos, toProjectile, dodgeDir;
    S32 i;
    bool found;
    S32 count;
    zNPCProjectileSystem<zNPCProjectileGrub, 40>* grubSystem = zNPCProjectileGrub::GetSystem();
    zNPCProjectileSystem<zNPCProjectileTrackingGrub, 40>* trackingGrubSystem = zNPCProjectileTrackingGrub::GetSystem();
    zNPCProjectileSystem<zNPCProjectileMetalSheet, 20>* metalSheetSystem = zNPCProjectileMetalSheet::GetSystem();
    zNPCProjectileSystem<zNPCProjectileExplodingGrub, 10>* explodingGrubSystem =
        zNPCProjectileExplodingGrub::GetSystem();
    xVec3 playerPos = player->frame->mat.pos;

    if (grubSystem->GetActiveCount() <= 0 && trackingGrubSystem->GetActiveCount() <= 0 &&
        metalSheetSystem->GetActiveCount() <= 0 && explodingGrubSystem->GetActiveCount() <= 0) {
        playerInput->stick2.x = 0.0f;
        playerInput->stick2.y = 0.0f;
        playerInput->pressed.contextMove = false;
        playerInput->on.contextMove = false;
        reactingToProjectile = false;
        freezeTurnTimer = -1.0f;
        return;
    }

    dodgeDir.assign(0.0f);
    found = false;
    count = 0;
    for (i = 0; i < grubSystem->GetActiveCount() && count < MAX_PROJECTILES; i++) {
        projectiles[count++] = grubSystem->Get(i);
    }

    for (i = 0; i < trackingGrubSystem->GetActiveCount() && count < MAX_PROJECTILES; i++) {
        projectiles[count++] = trackingGrubSystem->Get(i);
    }

    for (i = 0; i < metalSheetSystem->GetActiveCount() && count < MAX_PROJECTILES; i++) {
        projectiles[count++] = metalSheetSystem->Get(i);
    }

    for (i = 0; i < explodingGrubSystem->GetActiveCount() && count < MAX_PROJECTILES; i++) {
        projectiles[count++] = explodingGrubSystem->Get(i);
    }

    for (i = 0; i < count; i++) {
        projectilePos = projectiles[i]->GetPosition();
        toProjectile.Sub(playerPos, projectilePos);
        F32 dist = toProjectile.length();

        bool large =
            projectiles[i]->GetType() == eProjectileMetalSheet || projectiles[i]->GetType() == eProjectileExplodingGrub;

        if (large) {
            if (dist > 3.5f) {
                continue;
            }
        } else if (dist > 2.5f) {
            continue;
        }

        if (large) {
            if (3.5f >= dist) {
                dodgeDir = toProjectile;
                dodgeDir.normalize();
                found = true;
                i++;
                break;
            }
        } else if (2.5f >= dist) {
            dodgeDir = toProjectile;
            dodgeDir.normalize();
            found = true;
            i++;
            break;
        }
    }

    for (; found && i < count; i++) {
        projectilePos = projectiles[i]->GetPosition();
        toProjectile.Sub(playerPos, projectilePos);
        F32 dist = toProjectile.length();

        bool large =
            projectiles[i]->GetType() == eProjectileMetalSheet || projectiles[i]->GetType() == eProjectileExplodingGrub;

        if (large) {
            if (dist > 3.5f) {
                continue;
            }
        } else if (dist > 2.5f) {
            continue;
        }

        dodgeDir.Add(toProjectile);
    }

    if (found) {
        if (!reactingToProjectile) {
            dodgeDir.negate();
            xVec3 moveDir;
            moveDir = ChooseBestMoveDirection(dodgeDir, 4.25f, 2.5f, false);
            moveDir.normalize();
            WorldToAnalogDeflection(moveDir.x, moveDir.z, &playerInput->stick2.x, &playerInput->stick2.y);
            playerInput->stick2.x = CLAMP(playerInput->stick2.x, -1.0f, 1.0f);
            playerInput->stick2.y = CLAMP(playerInput->stick2.y, -1.0f, 1.0f);
            reactingToProjectile = true;
        }
    } else {
        playerInput->stick2.x = 0.0f;
        playerInput->stick2.y = 0.0f;
        playerInput->pressed.contextMove = false;
        playerInput->on.contextMove = false;
        reactingToProjectile = false;
    }
}

void zHelperAI::GetProjectileDecision(F32 dt)
{
    xVec3 toProjectile;
    S32 i;
    zNPCProjectileSystem<zNPCProjectileGrub, 40>* grubSystem = zNPCProjectileGrub::GetSystem();
    zNPCProjectileSystem<zNPCProjectileTrackingGrub, 40>* trackingGrubSystem = zNPCProjectileTrackingGrub::GetSystem();
    zNPCProjectileSystem<zNPCProjectileMetalSheet, 20>* metalSheetSystem = zNPCProjectileMetalSheet::GetSystem();
    zNPCProjectileSystem<zNPCProjectileExplodingGrub, 10>* explodingGrubSystem =
        zNPCProjectileExplodingGrub::GetSystem();

    if (grubSystem->GetActiveCount() <= 0 && trackingGrubSystem->GetActiveCount() <= 0 &&
        metalSheetSystem->GetActiveCount() <= 0 && explodingGrubSystem->GetActiveCount() <= 0) {
        projectileDecisionMade = false;
        projectileDecisionTimer = 5.0f;
        return;
    }

    if (projectileDecisionMade) {
        if (projectileDecisionTimer >= 0.0f) {
            projectileDecisionTimer -= dt;
            return;
        }

        projectileDecisionMade = false;
        projectileDecisionTimer = 5.0f;
    }

    bool approaching = false, inRange = false;
    for (i = 0; i < grubSystem->GetActiveCount(); i++) {
        toProjectile.Sub(player->frame->mat.pos, grubSystem->Get(i)->GetPosition());
        F32 dist = toProjectile.length();
        if (dist <= 5.5f) {
            approaching = true;
            if (dist <= 2.5f) {
                inRange = true;
                break;
            }
        }
    }

    for (S32 i = 0; i < trackingGrubSystem->GetActiveCount() && !inRange; i++) {
        toProjectile.Sub(player->frame->mat.pos, trackingGrubSystem->Get(i)->GetPosition());
        F32 dist = toProjectile.length();
        if (dist <= 5.5f) {
            approaching = true;
            if (dist <= 2.5f) {
                inRange = true;
                break;
            }
        }
    }

    bool large = false;
    for (S32 i = 0; i < metalSheetSystem->GetActiveCount() && !inRange; i++) {
        toProjectile.Sub(player->frame->mat.pos, metalSheetSystem->Get(i)->GetPosition());
        if (toProjectile.length() <= 3.5f) {
            inRange = true;
            approaching = false;
            large = true;
            break;
        }
    }

    for (S32 i = 0; i < explodingGrubSystem->GetActiveCount() && !inRange && !large; i++) {
        toProjectile.Sub(player->frame->mat.pos, explodingGrubSystem->Get(i)->GetPosition());
        if (toProjectile.length() <= 3.5f) {
            inRange = true;
            approaching = false;
            large = true;
            break;
        }
    }

    if (!inRange && !approaching) {
        projectileDecisionMade = false;
        projectileDecision = eProjectileDecision_None;
        return;
    }

    zCommonPlayerUpgradeLevel level = ((zCommonPlayer*)player)->GetUpgradeLevel(ezCommonPlayerUpgradeType_Distance);
    F32 noneChance = ProjectileDecisionTable[level][0];
    F32 dodgeChance = ProjectileDecisionTable[level][1];
    U32 roll = 100.0f * rand() / 32767.0f;
    projectileDecisionMade = true;

    if (player->brain_id == PLAYER_TYPE_FROZONE) {
        if (roll != 0 && roll <= noneChance) {
            projectileDecision = eProjectileDecision_None;
        }

        if (roll > noneChance && roll <= noneChance + dodgeChance) {
            projectileDecision = large ? eProjectileDecision_DodgeLarge : eProjectileDecision_Dodge;
        }

        if (roll > noneChance + dodgeChance && roll <= 100) {
            projectileDecision = large ? eProjectileDecision_DodgeLarge : eProjectileDecision_Freeze;
        }
    } else {
        if (roll > 0.0f && roll <= noneChance) {
            projectileDecision = eProjectileDecision_None;
        }

        if (roll > noneChance && roll <= 100.0f) {
            projectileDecision = eProjectileDecision_Dodge;
        }
    }
}

void zHelperAI::MakeProjectileDecision(F32 dt)
{
    if (!reactingToProjectile) {
        GetProjectileDecision(dt);
    }

    switch (projectileDecision) {
    case eProjectileDecision_None:
        break;
    case eProjectileDecision_DodgeLarge:
        if (player->brain_id != PLAYER_TYPE_FROZONE || currentState != zHelperAIState::eHelperAIState_Guard) {
            DodgeProjectiles(dt);
        }
        break;
    case eProjectileDecision_Dodge:
        if (player->brain_id == PLAYER_TYPE_FROZONE && currentState == zHelperAIState::eHelperAIState_Guard) {
            FreezeProjectiles(dt);
        } else {
            DodgeProjectiles(dt);
        }
        break;
    case eProjectileDecision_Freeze:
        FreezeProjectiles(dt);
        break;
    }
}

void zHelperAI::Update(F32 dt)
{
    if (player == NULL || player->Get_defeated()) {
        return;
    }

    DoStaticCollisions();

    if (player != NULL) {
        humanDistance =
            xVec3Dist(&player->GetValidMeshPos().GetPoint(), &GetHumanPlayer()->GetValidMeshPos().GetPoint());

        zCommonPlayer* commonPlayer = (zCommonPlayer*)player;
        offScreenTimer += dt;

        xVec3 toPlayer;
        toPlayer.Sub(commonPlayer->frame->mat.pos, globals.cam->mat.pos);
        if (toPlayer.dot(globals.cam->mat.at) > 0.0f && !player->IsDefinitelyOffScreen()) {
            offScreenTimer = 0.0f;
        }

        if (offScreenTimer >= 10.0f && currentState != zHelperAIState::eHelperAIState_Guard &&
            commonPlayer->TeleportSlightlyOffScreen()) {
            offScreenTimer = 0.0f;
        }
    }

    states[currentState]->UpdateState(dt);
    ClearStaticCollisions();
}

bool zHelperAI::IsInteractioning() const
{
    return interactioning;
}

void zHelperAI::SwitchNavMesh(F32 dt)
{
    for (S32 i = 0; i < zHelperAIState::eHelperAIState_Count; i++) {
        states[i]->SwitchNavMesh(dt);
    }
}

bool zHelperAI::IsOkToGuard()
{
    if (player != NULL) {
        zPlayer* human = GetHumanPlayer();
        if (human != NULL && human->GetJump() == NULL) {
            return true;
        }
    }

    return true;
}

void zHelperAI::Portaling(U32)
{
    if (currentState != zHelperAIState::eHelperAIState_CloseFollow &&
        currentState != zHelperAIState::eHelperAIState_Follow) {
        SetCurrentState(zHelperAIState::eHelperAIState_Follow);
    }

    noEnterVolume = NULL;
    jumpVolume = NULL;
    guardState.InvalidateGuardPosition();
}

void zHelperAI::AttackEntInTheWay()
{
    zCommonPlayer* commonPlayer = (zCommonPlayer*)player;
    xVec3 playerPos = commonPlayer->frame->mat.pos;

    if (commonPlayer->GetJump() == NULL && commonPlayer->ledge.state == zCommonPlayer::LedgeState_None) {
        xEnt* ent = NULL;
        xCollis* coll = NULL;
        S32 i;
        xEntCollis* collis = player->collis;
        xCollis* colls = collis->colls;
        playerInput->pressed.jump = false;
        playerInput->on.jump = false;
        playerInput->pressed.actionMove = false;

        if (attackTarget != NULL) {
            F32 dist = player->frame->mat.pos.Distance(attackTarget->frame->mat.pos);
            F32 range = player->bound.sph.r + attackTarget->bound.sph.r;
            if (dist <= range && attackTarget->GetAIHelperHintSafeDistance() <= range) {
                playerInput->pressed.jump = false;
                playerInput->on.jump = false;
                playerInput->pressed.actionMove = true;
                return;
            }
        }

        for (i = collis->npc_sidx; i < collis->npc_eidx; i++) {
            coll = &colls[i];
            ent = (xEnt*)coll->optr;
            if (ent != NULL) {
                zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)ent;
                if (npc->model != NULL) {
                    F32 dist = playerPos.Distance(npc->frame->mat.pos);
                    if (npc->CanHelperAITarget() && coll->dist <= 1.8f &&
                        xCollideGetCollsIdx(coll, &coll->tohit, &player->frame->mat) != k_XCOLLS_IDX_REAR) {
                        playerInput->pressed.jump = false;
                        playerInput->on.jump = false;
                        playerInput->pressed.actionMove = true;
                        break;
                    }
                }
            }
        }

        for (i = collis->stat_sidx; i < collis->stat_eidx; i++) {
            coll = &colls[i];
            ent = (xEnt*)coll->optr;
            if (ent != NULL && ent->model != NULL && xEntIsVisible(ent)) {
                xVec3* entPos;
                if (ent->frame != NULL) {
                    entPos = &ent->frame->mat.pos;
                } else {
                    entPos = (xVec3*)&ent->model->Mat->pos;
                }

                xRay3 ray;
                ray.origin = player->frame->mat.pos;
                ray.origin.y += player->bound.sph.r;
                ray.dir = player->frame->mat.at;
                ray.max_t = 1.8f;
                ray.min_t = 0.0f;
                ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

                xCollis rayColl;
                memset(&rayColl, 0, sizeof(rayColl));
                rayColl.flags = k_HIT_CALC_DIST;
                rayColl.dist = HUGE;
                xRayHitsBound(&ray, &ent->bound, &rayColl);
                if (!(rayColl.flags & k_HIT_IT)) {
                    continue;
                }

                if (ent->collLev == k_XENT_COLLLEV_MODEL) {
                    if (ent->collModel != NULL) {
                        xRayHitsModel(&ray, ent->collModel, &rayColl);
                    } else {
                        xRayHitsModel(&ray, ent->model, &rayColl);
                    }

                    if (!(rayColl.flags & k_HIT_IT)) {
                        continue;
                    }
                }

                xCollsIdx idx = xCollideGetCollsIdx(coll, &coll->tohit, &player->frame->mat);
                if (idx == k_XCOLLS_IDX_FRONT || idx == k_XCOLLS_IDX_CEIL) {
                    if (ent->model->Surf != NULL &&
                        (((zSurfaceProps*)ent->model->Surf->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE)) {
                        playerInput->pressed.jump = true;
                        playerInput->on.jump = true;
                        playerInput->pressed.actionMove = false;
                        break;
                    }

                    playerInput->pressed.jump = false;
                    playerInput->on.jump = false;
                    GetHumanPlayer();

                    zDestructible* destructible;
                    bool lastStateNotFull = false;
                    switch (ent->baseType) {
                    case eBaseTypeStatic: {
                        destructible = ((zEntSimpleObj*)ent)->destructible;
                        if (destructible != NULL && destructible->asset->nstates >= 1) {
                            lastStateNotFull = destructible->dstates[destructible->asset->nstates - 1].percent != 100;
                        }

                        if (destructible != NULL && ((destructible->hit_filter & 0x1) || !lastStateNotFull)) {
                            getOutOfWayState.SetMoveAwayParameters(1.5f, 2.5f, 4.0f, 2.0f, entPos, true, true);
                            SetCurrentState(zHelperAIState::eHelperAIState_GetOutOfHumanPlayersWay);
                            return;
                        }

                        playerInput->pressed.actionMove = destructible != NULL;
                        break;
                    }
                    case eBaseTypePlatform: {
                        destructible = ((zPlatform*)ent)->destructible;
                        if (destructible != NULL && destructible->asset->nstates >= 1) {
                            lastStateNotFull = destructible->dstates[destructible->asset->nstates - 1].percent != 100;
                        }

                        if (destructible != NULL && ((destructible->hit_filter & 0x1) || !lastStateNotFull)) {
                            getOutOfWayState.SetMoveAwayParameters(1.35f, 1.5f, 2.0f, 2.0f, entPos, true, true);
                            SetCurrentState(zHelperAIState::eHelperAIState_GetOutOfHumanPlayersWay);
                            return;
                        }

                        playerInput->pressed.actionMove = destructible != NULL;
                        break;
                    }
                    default:
                        playerInput->pressed.actionMove = false;
                        break;
                    }
                    break;
                }
            }
        }

        if (!playerInput->pressed.jump) {
            for (i = collis->env_sidx; i < collis->env_eidx; i++) {
                if (xCollideGetCollsIdx(&colls[i], &colls[i].tohit, &player->frame->mat) == k_XCOLLS_IDX_FRONT) {
                    playerInput->pressed.jump = true;
                    playerInput->on.jump = true;
                    playerInput->pressed.actionMove = false;
                    return;
                }

                playerInput->pressed.jump = false;
                playerInput->on.jump = false;
                playerInput->pressed.actionMove = false;
            }
        }
    } else {
        playerInput->pressed.jump = false;
        playerInput->on.jump = false;
        playerInput->pressed.actionMove = false;
    }
}

void zHelperAI::FaceToCameraAt(F32 dt)
{
    xMat4x3 camMat = zCamGetMatrix();
    F32 facing = camMat.at.dot(player->frame->mat.at);
    if (facing >= 0.95f && facing <= 1.0f) {
        faceCameraTurnTimer = 0.2f;
        faceCameraDelay = 5.0f;
    } else if (faceCameraDelay > 0.0f) {
        faceCameraDelay -= dt;
    } else if (faceCameraTurnTimer > 0.0f) {
        xVec3 dir;
        dir.assign(0.0f);
        dir.x = camMat.at.x;
        dir.z = camMat.at.z;
        WorldToAnalogDeflection(dir.x, dir.z, &playerInput->stick1.x, &playerInput->stick1.y);
        faceCameraTurnTimer -= dt;
    } else {
        faceCameraTurnTimer = 0.2f;
        faceCameraDelay = 5.0f;
    }
}

void zHelperAI::InvalidateGuardPosition(xEnt& ent)
{
    if (GetCurrentState() == zHelperAIState::eHelperAIState_Guard && guardState.InvalidateGuardPosition(ent)) {
        SetCurrentState(zHelperAIState::eHelperAIState_Follow);

        char msg[256];
        sprintf(msg,
                "The drivable object %s was used to drive the guard point for Helper AI. The object has been "
                "destroyed. Reverting to default state.",
                xSTAssetName(ent.id));
    }
}

void zHelperAIState::SetOwner(zHelperAI* newOwner)
{
    owner = newOwner;
}

void zHelperAIState::SetStateID(eHelperAIState id)
{
    stateID = id;
}

FollowHumanPlayerState::FollowHumanPlayerState()
{
    farDistance = 6.0f;
    nearDistance = 4.0f;
}

void FollowHumanPlayerState::SetFollowDistances(F32 farDistance, F32 nearDistance)
{
    this->farDistance = farDistance;
    this->nearDistance = nearDistance;
}

void FollowHumanPlayerState::SceneEnter()
{
}

void FollowHumanPlayerState::PlaySndEnter()
{
}

void FollowHumanPlayerState::EnterState()
{
    entered = false;
    owner->reactingToProjectile = false;
    PlaySndEnter();

    if (globals.enableHUD && owner->player != NULL) {
        switch (stateID) {
        case eHelperAIState_CloseFollow:
            if (owner->player->brain_id == PLAYER_TYPE_FROZONE) {
                if (owner->GetPrevState() <= eHelperAIState_Guard) {
                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROCloseFollow);
                }
            } else if (owner->GetPrevState() <= eHelperAIState_Guard) {
                zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRICloseFollow);
            }

            owner->attackRange = 3.0f;
            break;
        case eHelperAIState_Follow:
            if (owner->player->brain_id == PLAYER_TYPE_FROZONE) {
                if (owner->GetPrevState() <= eHelperAIState_Guard && !CURPLAYERS.GetFrozone()->Get_defeated()) {
                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROFollow);
                }
            } else if (owner->GetPrevState() <= eHelperAIState_Guard && !CURPLAYERS.GetMrI()->Get_defeated()) {
                zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIFollow);
            }

            owner->attackRange = 6.0f;
            break;
        }
    }
}

void FollowHumanPlayerState::UpdateState(F32 dt)
{
    zMeshPosition humanMeshPos, playerMeshPos;
    zPlayer* human;
    zCommonPlayer* commonPlayer = (zCommonPlayer*)owner->player;
    human = owner->GetHumanPlayer();
    xVec3 humanPos;
    humanPos = human->frame->mat.pos;
    xVec3 playerPos;
    playerPos = owner->player->frame->mat.pos;

    if (owner->interactioning) {
        owner->playerInput->on.interact = true;
        owner->interactioning = commonPlayer->IsInteractioning();
        return;
    }

    F32 radius;
    if (owner->player->brain_id == PLAYER_TYPE_FROZONE &&
        commonPlayer->actionManager.GetCurrentActionID() == ezFrozonePlayerActions_IceGlide) {
        radius = 3.25f;
    } else {
        radius = owner->player->bound.sph.r;
    }

    if (owner->IsNearNoEnterVolume(owner->player->frame->mat.at, radius)) {
        owner->SetCurrentState(eHelperAIState_GetOutOfNoEnterVolume);
        return;
    }

    if ((stateID == eHelperAIState_Follow || stateID == eHelperAIState_CloseFollow) &&
        owner->GetOutOfHumanPlayersWay(dt)) {
        if (stateID == eHelperAIState_Follow) {
            owner->getOutOfWayState.SetMoveAwayParameters(1.5f, 2.5f, 4.0f, 2.0f, &human->frame->mat.pos, false,
                                                          false);
        } else {
            owner->getOutOfWayState.SetMoveAwayParameters(1.35f, 1.5f, 2.0f, 2.0f, &human->frame->mat.pos, false,
                                                          false);
        }

        owner->SetCurrentState(eHelperAIState_GetOutOfHumanPlayersWay);
        return;
    }

    if (stateID == eHelperAIState_Follow && owner->SwitchToAttackState(dt)) {
        owner->SetCurrentState(eHelperAIState_Attack);
        return;
    }

    humanMeshPos = human->GetValidMeshPos();
    playerMeshPos = owner->player->GetValidMeshPos();
    if (owner->player->GetJump() == NULL && humanMeshPos.IsMeshEnabled() && playerMeshPos.IsMeshEnabled() &&
        humanMeshPos.Valid() && playerMeshPos.Valid()) {
        zMeshPosition startPos(playerMeshPos);
        startPos.FindAnyValidAutoY(owner->player->frame->mat.pos, ePlayerJumpVolume, false);
        xVec3 direction;
        bool jumping = owner->JumpIfNeeded(startPos, humanMeshPos, direction);
        if ((!owner->reactingToProjectile && owner->humanDistance > farDistance && !entered) ||
            (owner->humanDistance > nearDistance && entered)) {
            zMeshNavigationGetDirection(playerMeshPos, humanMeshPos, owner->player->bound.sph.r, direction);

            F32 noEnterRadius;
            if (owner->player->brain_id == PLAYER_TYPE_FROZONE &&
                commonPlayer->actionManager.GetCurrentActionID() == ezFrozonePlayerActions_IceGlide) {
                noEnterRadius = 3.25f;
            } else {
                noEnterRadius = 2.25f;
            }

            if (!jumping && owner->IsNearNoEnterVolume(direction, noEnterRadius)) {
                owner->playerInput->Clear();
                return;
            }

            entered = true;
            owner->projectileDecisionMade = false;
            owner->projectileDecisionTimer = 5.0f;
            if (jumping) {
                return;
            }

            owner->AttackEntInTheWay();
            if (!owner->playerInput->pressed.jump && stateID == eHelperAIState_Follow) {
                xVec2 dir2 = { direction.x, direction.z };
                dir2.safe_normalize(dir2);
                zMeshNavigationCommon::AvoidCircles(owner->player, &playerMeshPos, owner->player->GetMeshCircle(), dir2,
                                                    dir2);
                direction.x = dir2.x;
                direction.z = dir2.y;
                direction.NormalizeSafe();
            }

            owner->playerInput->stick2.x = 0.0f;
            owner->playerInput->stick2.y = 0.0f;
            owner->WorldToAnalogDeflection(direction.x, direction.z, &owner->playerInput->stick1.x,
                                           &owner->playerInput->stick1.y);

            F32 distFromNear = xabs(owner->humanDistance - nearDistance);
            F32 speedScale = CLAMP(distFromNear, 0.3f, 1.0f);
            if (speedScale >= 1.0f) {
                commonPlayer->TweakHelperAISpeeds();
            } else {
                commonPlayer->ResetHelperAISpeeds();
            }

            owner->playerInput->stick1.x *= speedScale;
            owner->playerInput->stick1.y *= speedScale;
            owner->playerInput->stick1.x = CLAMP(owner->playerInput->stick1.x, -1.0f, 1.0f);
            owner->playerInput->stick1.y = CLAMP(owner->playerInput->stick1.y, -1.0f, 1.0f);
        } else {
            owner->attackStateEnabled = true;
            if (owner->player->GetJump() == NULL && !owner->reactingToProjectile) {
                owner->playerInput->stick1.x = 0.0f;
                owner->playerInput->stick1.y = 0.0f;
                owner->playerInput->stick2.x = 0.0f;
                owner->playerInput->stick2.y = 0.0f;
                owner->playerInput->pressed.contextMove = false;
                owner->playerInput->on.contextMove = false;
                owner->playerInput->pressed.actionMove = false;
            }

            owner->playerInput->pressed.jump = false;
            entered = false;

            switch (stateID) {
            case eHelperAIState_CloseFollow:
                if (owner->SwitchToAttackState(dt)) {
                    owner->SetCurrentState(eHelperAIState_Attack);
                    return;
                }
                break;
            case eHelperAIState_WalkOnScreen:
                owner->SetCurrentState(eHelperAIState_Follow);
                break;
            }

            owner->MakeProjectileDecision(dt);
            if (owner->projectileDecision == zHelperAI::eProjectileDecision_None) {
                owner->FaceToCameraAt(dt);
            }
        }
    }
}

void FollowHumanPlayerState::ExitState()
{
    owner->playerInput->Clear();
}

void FollowHumanPlayerState::SwitchNavMesh(F32)
{
}

GuardPositionState::GuardPositionState()
{
    keepGuardPos = false;
}

void GuardPositionState::SceneEnter()
{
    keepGuardPos = false;
    driveEnt = NULL;
}

void GuardPositionState::PlaySndEnter()
{
}

bool GuardPositionState::MovingToGuardPos()
{
    movingToGuardPos = xVec3Dist(&owner->player->GetValidMeshPos().GetPoint(), &guardPos.GetPoint()) > 2.5f;
    return movingToGuardPos;
}

void GuardPositionState::EnterState()
{
    movingToGuardPos = false;
    owner->attackStateEnabled = true;
    owner->attackRange = 5.0f;

    if (!keepGuardPos) {
        guardPos = owner->GetHumanPlayer()->GetValidMeshPos();
        if (owner->GetHumanPlayer()->GetDrive() != NULL) {
            driveEnt = owner->GetHumanPlayer()->GetDrive()->driver;
            if (driveEnt != NULL) {
                if (driveEnt->baseType == eBaseTypeStatic || driveEnt->baseType == eBaseTypePlatform) {
                    if (driveEnt->frame != NULL) {
                        driveMat = driveEnt->frame->mat;
                    } else if (driveEnt->model != NULL) {
                        driveMat = *(xMat4x3*)driveEnt->model->Mat;
                    } else {
                        xMat4x3Identity(&driveMat);
                        driveEnt = NULL;
                    }
                } else {
                    char msg[256];
                    sprintf(msg,
                            "Trying to drive guard position with an object (%s) that is not a plaform or simple "
                            "object.",
                            xSTAssetName(driveEnt->id));
                    driveEnt = NULL;
                }
            }
        } else {
            driveEnt = NULL;
        }

        PlaySndEnter();
    }

    if (globals.enableHUD && owner->player != NULL) {
        if (owner->player->brain_id == PLAYER_TYPE_FROZONE) {
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROGuard);
        } else {
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIGuard);
        }
    }

    blockedTimer = 3.0f;
}

void GuardPositionState::UpdateState(F32 dt)
{
    if (owner->IsNearNoEnterVolume(owner->player->frame->mat.at, owner->player->bound.sph.r)) {
        keepGuardPos = true;
        owner->SetCurrentState(eHelperAIState_GetOutOfNoEnterVolume);
        return;
    }

    if (owner->GetOutOfHumanPlayersWay(dt)) {
        owner->getOutOfWayState.SetMoveAwayParameters(1.35f, 1.5f, 2.0f, 2.0f,
                                                      &owner->GetHumanPlayer()->frame->mat.pos, false, false);
        keepGuardPos = true;
        owner->SetCurrentState(eHelperAIState_GetOutOfHumanPlayersWay);
        return;
    }

    keepGuardPos = false;
    zMeshPosition playerMeshPos(owner->player->GetValidMeshPos());
    zMeshPosition startPos, newGuardPos;
    xVec3 direction;
    if (driveEnt != NULL) {
        if (driveEnt->baseType == eBaseTypeStatic || driveEnt->baseType == eBaseTypePlatform) {
            xVec3 newPoint;
            xMat4x3ToLocal(&newPoint, &driveMat, &guardPos.GetPoint());
            if (driveEnt->frame != NULL) {
                xMat4x3ToWorld(&newPoint, &driveEnt->frame->mat, &newPoint);
            } else if (driveEnt->model != NULL) {
                xMat4x3ToWorld(&newPoint, (xMat4x3*)driveEnt->model->Mat, &newPoint);
            } else {
                InvalidateGuardPosition();
                owner->SetCurrentState(eHelperAIState_Follow);
                return;
            }

            newGuardPos = guardPos;
            newGuardPos.FindAnyValidAutoY(newPoint, ePlayerJumpVolume, false);
            if (newGuardPos.Valid()) {
                guardPos = newGuardPos;
            }

            if (driveEnt->frame != NULL) {
                driveMat = driveEnt->frame->mat;
            } else if (driveEnt->model != NULL) {
                driveMat = *(xMat4x3*)driveEnt->model->Mat;
            } else {
                InvalidateGuardPosition();
            }
        } else {
            InvalidateGuardPosition();
            owner->SetCurrentState(eHelperAIState_Follow);
            return;
        }
    }

    if (playerMeshPos.GetMesh() != guardPos.GetMesh() || !guardPos.IsMeshEnabled()) {
        owner->SetCurrentState(eHelperAIState_Follow);
        return;
    }

    zMeshNavigationGetDirection(playerMeshPos, guardPos, owner->player->bound.sph.r, direction);
    startPos = playerMeshPos;
    startPos.FindAnyValidAutoY(owner->player->frame->oldmat.pos, ePlayerJumpVolume, false);
    bool jumping = owner->JumpIfNeeded(startPos, guardPos, direction);
    if (!jumping && owner->IsNearNoEnterVolume(direction, 2.25f) && MovingToGuardPos()) {
        blockedTimer -= dt;
        if (blockedTimer > 0.0f) {
            owner->playerInput->Clear();
            return;
        }

        blockedTimer = 3.0f;
        owner->SetCurrentState(eHelperAIState_Follow);
        return;
    }

    if (MovingToGuardPos() && guardPos.IsMeshEnabled() && guardPos.Valid()) {
        if (!jumping) {
            owner->AttackEntInTheWay();
            owner->playerInput->stick2.x = 0.0f;
            owner->playerInput->stick2.y = 0.0f;
            owner->playerInput->pressed.contextMove = false;
            owner->playerInput->on.contextMove = false;
            owner->WorldToAnalogDeflection(direction.x, direction.z, &owner->playerInput->stick1.x,
                                           &owner->playerInput->stick1.y);
        }

        blockedTimer = 3.0f;
        return;
    }

    if (owner->player->GetJump() == NULL && !owner->reactingToProjectile) {
        owner->playerInput->stick1.x = 0.0f;
        owner->playerInput->stick1.y = 0.0f;
        owner->playerInput->stick2.x = 0.0f;
        owner->playerInput->stick2.y = 0.0f;
        owner->playerInput->pressed.contextMove = false;
        owner->playerInput->on.contextMove = false;
        owner->playerInput->pressed.actionMove = false;
    }

    owner->playerInput->pressed.jump = false;
    owner->playerInput->on.jump = false;
    if (owner->humanDistance >= 30.0f) {
        owner->SetCurrentState(eHelperAIState_Follow);
        xSndMgrPlay(xSndMgrGetSoundGroup("COMMAND_SND"), 0, NULL, NULL, NULL, NULL, &FOLLOW_SND_PITCH);
        return;
    }

    if (owner->SwitchToAttackState(dt)) {
        keepGuardPos = true;
        owner->SetCurrentState(eHelperAIState_Attack);
    }
}

bool GuardPositionState::InvalidateGuardPosition(xEnt& ent)
{
    if (driveEnt != NULL && driveEnt->id == ent.id) {
        InvalidateGuardPosition();
        return true;
    }

    return false;
}

void GuardPositionState::InvalidateGuardPosition()
{
    driveEnt = NULL;
    xMat4x3Identity(&driveMat);
}

void GuardPositionState::ExitState()
{
}

void GuardPositionState::SwitchNavMesh(F32 dt)
{
    guardPos.SwitchNavMesh(dt, ePlayerJumpVolume, true);
}

AttackState::AttackState()
{
    blockedTimer = 3.0f;
    blocked = false;
}

void AttackState::SceneEnter()
{
}

void AttackState::PlaySndEnter()
{
}

void AttackState::PlaySndDoSpecialMove()
{
}

void AttackState::PlaySndDisengageAttackState()
{
}

void AttackState::EnterState()
{
    zCommonPlayerUpgradeLevel level = ((zCommonPlayer*)owner->player)->GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee);
    target = NULL;
    specialMoveTimer = -1.0f;
    jumpAttackTimer = -1.0f;
    comboTimer = -1.0f;
    specialMoveAttacks = level + 2;
    attackInterval = 1.5f / (level + 1);
    owner->attackCount = 0;
    owner->attackDelay = attackInterval;
    PlaySndEnter();
}

void AttackState::UpdateState(F32 dt)
{
    xVec3 playerPos = owner->player->frame->mat.pos;
    zMeshPosition playerMeshPos(owner->player->GetValidMeshPos());
    zCommonPlayer* commonPlayer = (zCommonPlayer*)owner->player;

    if (FinishedAttacking(dt)) {
        owner->SetCurrentState(owner->GetPrevState());
        return;
    }

    if (jumpAttackTimer > 0.0f) {
        if (jumpAttackTimer < 1.0f) {
            owner->playerInput->pressed.actionMove = true;
            owner->playerInput->on.actionMove = true;
            owner->playerInput->on.jump = false;
            owner->playerInput->pressed.jump = false;
        }

        jumpAttackTimer -= dt;
    }

    if (blocked && blockedTimer > 0.0f) {
        blockedTimer -= dt;
    }

    if (owner->attackTarget != NULL) {
        F32 safeDist = owner->attackTarget->GetAIHelperHintSafeDistance();
        F32 dist = playerPos.Distance(owner->attackTarget->frame->mat.pos);
        if (safeDist > dist) {
            owner->getOutOfWayState.SetMoveAwayParameters(dist, safeDist, 4.0f, 0.0f,
                                                          &owner->attackTarget->frame->mat.pos, false, true);
            target = NULL;
            owner->SetCurrentState(eHelperAIState_GetOutOfHumanPlayersWay);
            return;
        }
    }

    bool specialMoveFinished = FinishedSpecialMove();
    xEntCollis* collis = owner->player->collis;
    xCollis* colls = collis->colls;
    if (DoSpecialMove(dt) && owner->player->GetJump() == NULL) {
        target = NULL;
        owner->playerInput->pressed.jump = true;
        owner->playerInput->on.jump = true;
        owner->playerInput->pressed.actionMove = false;
        owner->playerInput->on.actionMove = false;
        jumpAttackTimer = 1.5f;
        return;
    }

    if (specialMoveFinished) {
        owner->playerInput->pressed.actionMove = false;
        owner->playerInput->pressed.jump = false;
        owner->playerInput->on.jump = false;
        owner->playerInput->on.actionMove = false;
    }

    if (playerMeshPos.GetMesh() == NULL) {
        owner->playerInput->pressed.actionMove = false;
        owner->playerInput->pressed.jump = false;
        owner->playerInput->on.jump = false;
        owner->playerInput->on.actionMove = false;
        target = NULL;
        return;
    }

    if (target == NULL) {
        target = owner->attackTarget;
    }

    if (target != NULL) {
        xVec3 direction, targetPos;
        targetPos = target->frame->mat.pos;
        F32 dist = targetPos.Distance(playerPos);
        zMeshPosition* targetMeshPos = target->GetMeshPosition();
        if (targetMeshPos != NULL && targetMeshPos->IsMeshEnabled() && targetMeshPos->Valid()) {
            F32 safeDist = target->GetAIHelperHintSafeDistance();
            if (safeDist > dist) {
                owner->getOutOfWayState.SetMoveAwayParameters(dist, safeDist, 4.0f, 0.0f, &target->frame->mat.pos,
                                                              false, true);
                target = NULL;
                owner->SetCurrentState(eHelperAIState_GetOutOfHumanPlayersWay);
                return;
            }

            zMeshNavigationGetDirection(playerMeshPos, *targetMeshPos, owner->player->bound.sph.r, direction);
            owner->playerInput->stick2.x = 0.0f;
            owner->playerInput->stick2.y = 0.0f;
            owner->playerInput->pressed.contextMove = false;
            owner->playerInput->on.contextMove = false;
            owner->WorldToAnalogDeflection(direction.x, direction.z, &owner->playerInput->stick1.x,
                                           &owner->playerInput->stick1.y);

            if (owner->player->brain_id == PLAYER_TYPE_FROZONE &&
                commonPlayer->actionManager.GetCurrentActionID() == ezFrozonePlayerActions_IceGlide &&
                owner->IsNearNoEnterVolume(owner->player->frame->mat.at, 3.25f)) {
                owner->SetCurrentState(eHelperAIState_GetOutOfNoEnterVolume);
                return;
            }

            F32 gap = 0.25f * xabs(dist - target->bound.sph.r - owner->player->bound.sph.r);
            F32 speedScale = CLAMP(gap, 0.3f, 1.0f);
            owner->playerInput->stick1.x *= speedScale;
            owner->playerInput->stick1.y *= speedScale;
            owner->playerInput->stick1.x = CLAMP(owner->playerInput->stick1.x, -1.0f, 1.0f);
            owner->playerInput->stick1.y = CLAMP(owner->playerInput->stick1.y, -1.0f, 1.0f);

            if (specialMoveFinished && dist - target->bound.sph.r <= 1.8f) {
                owner->playerInput->pressed.actionMove = DecideToAttack(dt);
                owner->playerInput->on.actionMove = false;
                owner->playerInput->pressed.jump = false;
                owner->playerInput->on.jump = false;
            }
        }
    } else {
        target = NULL;
        for (S32 i = collis->npc_sidx; i < collis->npc_eidx; i++) {
            xEnt* ent = (xEnt*)colls[i].optr;
            if (ent != NULL) {
                if (ent->baseType == eBaseTypeNPC) {
                    target = (zNPC::zNPCCommon*)ent;
                    behavior* current = target->manager.getCurrentBehavior();
                    bool frozen = target->IsFrozen();
                    bool blocking = current == target->manager.getBlockBehavior();
                    if (blocking || frozen) {
                        if (frozen && !blocked) {
                            blockedTimer = 3.0f;
                            blocked = true;
                        }

                        if (frozen && blocked && blockedTimer < 0.0f) {
                            break;
                        }

                        if (frozen && owner->attackTarget == target) {
                            break;
                        }

                        target = NULL;
                    } else {
                        blocked = false;
                        blockedTimer = 3.0f;
                        break;
                    }
                } else {
                    target = NULL;
                }
            }
        }

        if (target != NULL) {
            blockedTimer = 3.0f;
        }
    }
}

void AttackState::ExitState()
{
    specialMoveTimer = -1.0f;
}

bool AttackState::FinishedAttacking(F32)
{
    if (owner->humanDistance > 20.0f) {
        owner->attackCount = 0;
        owner->attackDelay = attackInterval;
        if (owner->GetPrevState() == eHelperAIState_Follow) {
            owner->attackStateEnabled = false;
            PlaySndDisengageAttackState();
            return true;
        }

        owner->attackStateEnabled = true;
    }

    if (owner->comboEnabled && owner->attackCount > specialMoveAttacks && FinishedSpecialMove()) {
        owner->attackCount = 0;
        owner->attackDelay = attackInterval;
        return true;
    }

    if (owner->attackTarget != NULL) {
        blocked = false;
        blockedTimer = 3.0f;
        F32 dist = owner->player->frame->mat.pos.Distance(owner->attackTarget->frame->mat.pos);
        F32 range = owner->attackRange + owner->attackTarget->bound.sph.r;
        if (dist <= range && owner->attackTarget->GetAIHelperHintSafeDistance() <= range) {
            return owner->npcCollisionCount > 0;
        }

        owner->attackTarget = NULL;
        return owner->npcCollisionCount <= 0;
    }

    return owner->npcCollisionCount <= 0;
}

bool AttackState::DecideToAttack(F32 dt)
{
    if (specialMoveTimer <= 0.0f) {
        if (owner->comboEnabled && comboTimer < 0.0f) {
            owner->attackCount++;
            comboTimer = 0.2f;
        }

        comboTimer -= dt;
        return owner->player->GetJump() == NULL;
    }

    return owner->npcCollisionCount <= 3 && owner->player->GetJump() == NULL;
}

bool AttackState::DoSpecialMove(F32 dt)
{
    if (specialMoveTimer > 0.0f) {
        specialMoveTimer -= dt;
    } else if (owner->npcCollisionCount >= 3) {
        if (specialMoveTimer <= 0.0f) {
            specialMoveTimer = 1.0f;
        }

        owner->attackCount += specialMoveAttacks;
        comboTimer = -1.0f;
        PlaySndDoSpecialMove();
        return true;
    }

    return false;
}

bool AttackState::FinishedSpecialMove()
{
    if (owner->player->brain_id == PLAYER_TYPE_FROZONE) {
        if (((zCommonPlayer*)owner->player)->actionManager.GetCurrentActionID() == ezFrozonePlayerActions_IceGlide) {
            return false;
        }
    } else if (((zCommonPlayer*)owner->player)->actionManager.GetCurrentActionID() == ezMrIPlayerActions_Slam) {
        return false;
    }

    return specialMoveTimer <= 0.0f;
}

void AttackState::SwitchNavMesh(F32)
{
}

void GetOutOfHumanPlayersWayState::SceneEnter()
{
    minDistance = 1.5f;
    maxDistance = 2.5f;
    moveTime = 4.0f;
    getOutOfWayDelay = 2.0f;
    awayFrom = NULL;
}

void GetOutOfHumanPlayersWayState::PlaySndEnter()
{
}

void GetOutOfHumanPlayersWayState::SetMoveAwayParameters(F32 minDistance, F32 maxDistance, F32 moveTime,
                                                         F32 getOutOfWayDelay, xVec3* awayFrom, bool reverse,
                                                         bool towardHuman)
{
    this->minDistance = minDistance;
    this->maxDistance = maxDistance;
    this->moveTime = moveTime;
    this->getOutOfWayDelay = getOutOfWayDelay;
    this->awayFrom = awayFrom;
    this->reverse = reverse;
    this->towardHuman = towardHuman;
}

void GetOutOfHumanPlayersWayState::EnterState()
{
    moving = false;
    owner->attackStateEnabled = true;
    moveTimer = moveTime;
    owner->getOutOfWayTimer = getOutOfWayDelay;
    PlaySndEnter();
}

void GetOutOfHumanPlayersWayState::UpdateState(F32 dt)
{
    if (FinishedMovingAway(dt)) {
        owner->SetCurrentState(owner->GetPrevState());
        return;
    }

    zMeshPosition playerMeshPos(owner->player->GetValidMeshPos());
    xVec3 away, move;
    if (moving) {
        xVec3 direction = { 0.0f, 0.0f, 1.0f };
        if (playerMeshPos.IsMeshEnabled() && playerMeshPos.Valid()) {
            zMeshNavigationGetDirection(playerMeshPos, targetPos, owner->player->bound.sph.r, direction);
        }

        if (owner->JumpIfNeeded(playerMeshPos, targetPos, direction)) {
            return;
        }

        away.Sub(*awayFrom, owner->player->frame->mat.pos);
        if (away.length() < minDistance && moveTimer < moveTime - 0.4f) {
            away.y = 0.0f;
            away.safe_normalize(owner->player->frame->mat.at);
            if (reverse) {
                away.negate();
            }

            moveTimer = moveTime;
            move = owner->ChooseBestMoveDirection(away, maxDistance, minDistance, towardHuman);
            xVec3 diff, moveDir, toTarget;
            toTarget.Sub(targetPos.GetPoint(), owner->player->frame->mat.pos);
            moveDir = move;
            moveDir.normalize();
            diff.Sub(moveDir, direction);
            F32 change = diff.length();
            xDrawSetColor(g_WHITE);
            if (move.length() >= minDistance && change > EPSILON) {
                zMeshPosition newPos;
                newPos = playerMeshPos;
                move.Add(playerMeshPos.GetPoint());
                newPos.FindAnyValidAutoY(move, ePlayerJumpVolume, false);
                if (newPos.IsMeshEnabled() && newPos.Valid()) {
                    moving = true;
                    targetPos = newPos;
                    move.normalize();
                }
            }
        }

        owner->playerInput->stick2.x = 0.0f;
        owner->playerInput->stick2.y = 0.0f;
        owner->playerInput->pressed.contextMove = false;
        owner->playerInput->on.contextMove = false;
        owner->playerInput->pressed.actionMove = false;
        owner->WorldToAnalogDeflection(direction.x, direction.z, &owner->playerInput->stick1.x,
                                       &owner->playerInput->stick1.y);

        F32 gap = 0.25f * xabs(maxDistance - playerMeshPos.GetPoint().Distance(targetPos.GetPoint()));
        F32 speedScale = CLAMP(gap, 0.3f, 1.0f);
        owner->playerInput->stick1.x *= speedScale;
        owner->playerInput->stick1.y *= speedScale;
        owner->AttackEntInTheWay();
        return;
    }

    away.Sub(*awayFrom, owner->player->frame->mat.pos);
    away.y = 0.0f;
    away.safe_normalize(owner->player->frame->mat.at);
    if (reverse) {
        away.negate();
    }

    move = owner->ChooseBestMoveDirection(away, maxDistance, minDistance, towardHuman);
    if (move.length() >= EPSILON) {
        zMeshPosition newPos;
        newPos = playerMeshPos;
        move.Add(playerMeshPos.GetPoint());
        newPos.FindAnyValidAutoY(move, ePlayerJumpVolume, false);
        if (newPos.IsMeshEnabled() && newPos.Valid()) {
            moving = true;
            targetPos = newPos;
            move.normalize();
        } else {
            moving = false;
            return;
        }
    } else {
        moving = false;
    }

    if (moving) {
        owner->playerInput->pressed.jump = false;
        owner->playerInput->on.jump = false;
        owner->WorldToAnalogDeflection(move.x, move.z, &owner->playerInput->stick1.x, &owner->playerInput->stick1.y);
    }

    owner->playerInput->stick2.x = 0.0f;
    owner->playerInput->stick2.y = 0.0f;
    owner->playerInput->stick1.x = 0.0f;
    owner->playerInput->stick1.y = 0.0f;
    owner->playerInput->pressed.contextMove = false;
    owner->playerInput->on.contextMove = false;
}

void GetOutOfHumanPlayersWayState::ExitState()
{
    owner->getOutOfWayTimer = getOutOfWayDelay;
}

void GetOutOfHumanPlayersWayState::SwitchNavMesh(F32 dt)
{
    targetPos.SwitchNavMesh(dt, ePlayerJumpVolume, true);
}

bool GetOutOfHumanPlayersWayState::FinishedMovingAway(F32 dt)
{
    if (moving) {
        moving = xVec3Dist(&owner->player->GetValidMeshPos().GetPoint(), &targetPos.GetPoint()) >= 0.8f;
        if (moving) {
            moveTimer -= dt;
        } else {
            moveTimer = moveTime;
        }

        return !moving || moveTimer < 0.0f;
    }

    return false;
}

void GetOutOfNoEnterVolumeState::SceneEnter()
{
}

void GetOutOfNoEnterVolumeState::PlaySndEnter()
{
}

void GetOutOfNoEnterVolumeState::EnterState()
{
    moving = false;
    timeLeft = 6.0f;
    owner->attackStateEnabled = true;
    if (owner->player->brain_id == PLAYER_TYPE_FROZONE) {
        zEntEvent(owner->player, eEventStopIceGlide);
    }

    PlaySndEnter();
}

void GetOutOfNoEnterVolumeState::UpdateState(F32 dt)
{
    if (FinishedGettingOut(dt)) {
        owner->SetCurrentState(owner->GetPrevState());
        return;
    }

    zMeshPosition playerMeshPos(owner->player->GetValidMeshPos());
    if (moving) {
        xVec3 direction;
        zMeshNavigationGetDirection(playerMeshPos, targetPos, owner->player->bound.sph.r, direction);
        zMeshPosition startPos(playerMeshPos);
        startPos.FindAnyValidAutoY(owner->player->frame->oldmat.pos, ePlayerJumpVolume, false);
        if (owner->JumpIfNeeded(startPos, targetPos, direction)) {
            return;
        }

        owner->playerInput->stick2.x = 0.0f;
        owner->playerInput->stick2.y = 0.0f;
        owner->playerInput->pressed.contextMove = false;
        owner->playerInput->on.contextMove = false;
        owner->playerInput->pressed.actionMove = false;
        owner->AttackEntInTheWay();
        owner->WorldToAnalogDeflection(direction.x, direction.z, &owner->playerInput->stick1.x,
                                       &owner->playerInput->stick1.y);
    } else if (owner->noEnterVolume != NULL) {
        playerMeshPos.GetPoint();
        xTriggerAsset asset = zEntTriggerAsset(*owner->noEnterVolume);
        targetPos = playerMeshPos;
        targetPos.FindAnyValidAutoY(asset.safeAreaCenter, ePlayerJumpVolume, false);
        if (!targetPos.Valid()) {
            moving = false;
        } else {
            moving = true;
        }
    } else {
        owner->SetCurrentState(owner->GetPrevState());
    }
}

void GetOutOfNoEnterVolumeState::ExitState()
{
}

void GetOutOfNoEnterVolumeState::SwitchNavMesh(F32 dt)
{
    targetPos.SwitchNavMesh(dt, ePlayerJumpVolume, true);
}

bool GetOutOfNoEnterVolumeState::FinishedGettingOut(F32 dt)
{
    if (owner->noEnterVolume == NULL) {
        return true;
    }

    if (moving) {
        F32 dist = xVec3Dist(&owner->player->GetValidMeshPos().GetPoint(), &targetPos.GetPoint());
        xTriggerAsset asset = zEntTriggerAsset(*owner->noEnterVolume);
        F32 safeRadius = asset.safeAreaRadius / 100.0f - owner->player->bound.sph.r;
        if (dist >= (safeRadius < 0.0f ? 0.1f : safeRadius)) {
            moving = true;
            timeLeft -= dt;
        } else {
            moving = false;
            timeLeft = 6.0f;
            owner->noEnterVolume = NULL;
        }

        return !moving || timeLeft < 0.0f;
    }

    return false;
}
