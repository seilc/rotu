#include "xCommon.h"
#include "zInteraction.h"

#include "xAnim.h"
#include "xCollide.h"
#include "xEnt.h"
#include "xFXHighDynamicRange.h"
#include "xGrid.h"
#include "xGroup.h"
#include "xLight.h"
#include "xMemory.h"
#include "xModel.h"
#include "xRenderState.h"
#include "xSplineAsset.h"
#include "xString.h"
#include "xstransvc.h"
#include "zCommonPlayer.h"
#include "zEntSimpleObj.h"
#include "zEntTrigger.h"
#include "zEnv.h"
#include "zEvent.h"
#include "zFrozoneIce.h"
#include "zGlobals.h"
#include "zProgressScript.h"
#include "zRenderState.h"
#include "zReticle.h"
#include "zScene.h"
#include "zSparkEmitter.h"

#include <string.h>

namespace {
    F32 sLogoAngle;
    S32 sLiftBoneIndex = 34;
    xVec3 sLiftBoneOffset = { 0.0f, 0.0f, 0.0f };
    zFrozoneIceConfig defaultBridgeConfig = { 10.0f, 1.2f, 1.8f, 2.0f, 5.0f, 0.4f, 1.0f, 0.75f, 0.2f, MeltType_NONE };
} // namespace

void zInteraction_SceneInit(zScene* zsc)
{
    zLift::SceneInit(zsc);
}

void zInteraction_SceneReset(zScene* zsc)
{
    zLift::SceneReset(zsc);
    zIceBridge::SceneReset(zsc);
    zSwitchLever::SceneReset(zsc);
}

void zInteraction_Update(F32 dt)
{
    S32 count;
    sLogoAngle = zReticle_RotateSwirl(sLogoAngle, dt);

    zScene* zsc = globals.sceneCur;

    count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        liftList[i].Update(dt);
    }

    count = zsc->baseCount[eBaseTypeIceBridge];
    zIceBridge* bridgeList = (zIceBridge*)zsc->baseList[eBaseTypeIceBridge];
    for (S32 i = 0; i < count; i++) {
        bridgeList[i].Update(dt);
    }

    count = zsc->baseCount[eBaseTypeSwitchLever];
    zSwitchLever* switchList = (zSwitchLever*)zsc->baseList[eBaseTypeSwitchLever];
    for (S32 i = 0; i < count; i++) {
        switchList[i].Update(dt);
    }
}

void zInteraction_PostUpdate(F32 dt)
{
    zScene* zsc = globals.sceneCur;

    S32 count = zsc->baseCount[eBaseTypeIceBridge];
    zIceBridge* bridgeList = (zIceBridge*)zsc->baseList[eBaseTypeIceBridge];
    for (S32 i = 0; i < count; i++) {
        bridgeList[i].PostUpdate(dt);
    }
}

void zInteraction_RenderIcons()
{
    S32 count;
    zScene* zsc = globals.sceneCur;

    xRenderStateSetAlphaDiscard(1);

    count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        liftList[i].RenderIcon();
    }

    count = zsc->baseCount[eBaseTypeIceBridge];
    zIceBridge* bridgeList = (zIceBridge*)zsc->baseList[eBaseTypeIceBridge];
    for (S32 i = 0; i < count; i++) {
        bridgeList[i].RenderIcon();
    }

    count = zsc->baseCount[eBaseTypeSwitchLever];
    zSwitchLever* switchList = (zSwitchLever*)zsc->baseList[eBaseTypeSwitchLever];
    for (S32 i = 0; i < count; i++) {
        switchList[i].RenderIcon();
    }

    xRenderStateResetAlphaDiscard();
}

void zInteraction_RenderModels()
{
    zScene* zsc = globals.sceneCur;

    zRenderState(eRenderStateOpaqueModels);

    S32 count = zsc->baseCount[eBaseTypeSwitchLever];
    zSwitchLever* switchList = (zSwitchLever*)zsc->baseList[eBaseTypeSwitchLever];
    for (S32 i = 0; i < count; i++) {
        switchList[i].RenderModels();
    }
}

zInteraction::zInteraction(zInteractionAsset* theAsset)
{
    asset = theAsset;
    xBaseInit(this, asset);
    trigger = (zEntTrigger*)zSceneFindObject(asset->triggerID);
}

void zInteraction::Reset()
{
    interactingPlayer = NULL;
    activated = asset->initiallyActive;
    available = true;
    logoAlpha = 0.0f;
    baseFlags = asset->baseFlags;
}

bool zInteraction::CheckTrigger(zCommonPlayer* player)
{
    if (!xEntIsEnabled(trigger)) {
        return false;
    }

    xVec3 playerPos;
    xBoundGetCenter(&player->bound, &playerPos);

    switch (trigger->subType) {
    case eEntTriggerTypeBox:
    {
        xVec3 pos;
        xMat4x3ToLocal(&pos, &trigger->frame->mat, &playerPos);
        return xPointInBox(&trigger->triggerBox, &pos) != 0;
    }
    case eEntTriggerTypeSphere:
    {
        xTriggerAsset* tasset = (xTriggerAsset*)(((U8*)trigger->asset) + sizeof(xEntAsset));
        const xVec3& center = tasset->p[0];
        F32 radius = tasset->p[1].x;

        return center.Distance2(playerPos) <= xsqr(radius);
    }
    default:
        return false;
    }
}

bool zInteraction::StartInteracting(zCommonPlayer* player)
{
    if (!activated || !available) {
        return false;
    }

    if (CheckTrigger(player)) {
        DisplayHud(player);
        if (player->GetPlayerInput().pressed.interact) {
            Start(player);
            return true;
        }
    }

    return false;
}

void zInteraction::DisplayHud(zCommonPlayer* player)
{
    if (player->brain_id == PLAYER_TYPE_FROZONE) {
        xprintf("Press/hold the action button to have Frozone interact\n");
    } else {
        xprintf("Press/hold the action button to have Mr.I interact\n");
    }
}

void zInteraction::Update(F32 dt)
{
    logoAlpha = zIcon_GetNewAlpha(logoAlpha, dt, trigger->frame->mat.pos, activated && !interactingPlayer, 40.0f);
    if (!available) {
        logoAlpha *= 0.8f;
    }
}

void zInteraction::RenderIcon()
{
    const xMat4x3& triggerMat = trigger->frame->mat;

    xMat4x3 mat;
    mat.at = triggerMat.up;
    mat.right = triggerMat.right;
    mat.up = triggerMat.at;

    mat.flags = triggerMat.flags;

    if (trigger->subType == eEntTriggerTypeBox) {
        mat.pos = trigger->frame->mat.pos;
        mat.pos.y += 0.1f + trigger->triggerBox.lower.y;
    }
    else if (trigger->subType == eEntTriggerTypeSphere) {
        xTriggerAsset* tasset = (xTriggerAsset*)(((U8*)trigger->asset) + sizeof(xEntAsset));
        mat.pos = tasset->p[0];
    }

    bool wasBright = xFXHighDynamicRangeIsBright();
    xFXHighDynamicRangeBrighten(true);
    xFXHighDynamicRangeSetGlowClamp(2);

    zIcon_Render(mat, logoAlpha, type);

    xFXHighDynamicRangeBrighten(wasBright);
    xFXHighDynamicRangeResetGlowClamp();
}

void zInteraction::Stop()
{
    if (interactingPlayer) {
        interactingPlayer->StopInteraction(this);
        interactingPlayer = NULL;
    }
}

void zLift::SceneInit(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        xEnt* ent = liftList[i].object;
        if (ent->baseType == eBaseTypeStatic) {
            zEntSimpleObj* simp = (zEntSimpleObj*)ent;
            simp->sflags |= 0x8;
            simp->move = zEntSimpleObj_CustomMove;
        }
    }
}

void zLift::SceneReset(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeLift];
    zLift* liftList = (zLift*)zsc->baseList[eBaseTypeLift];
    for (S32 i = 0; i < count; i++) {
        liftList[i].Reset();
    }
}

void zLift::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    new (&data) zLift((zLiftAsset*)&asset);
}

zLift::zLift(zLiftAsset* theAsset) : zInteraction(theAsset)
{
    eventFunc = EventCB;
    type = eInteractionTypeLift;

    if (linkCount)
        link = (xLinkAsset*)(GetAsset() + 1);
    else
        link = NULL;

    object = (xEnt*)zSceneFindObject(GetAsset()->liftObject);
    object->moreFlags |= 0x100;

    if (GetAsset()->forwardScript) {
        forward = (zProgressScript*)zSceneFindObject(GetAsset()->forwardScript);
    } else {
        forward = NULL;
    }

    stand = (pointer_asset*)xSTFindAsset(GetAsset()->standPointer);

    Reset();
}

void zLift::ResetLift()
{
    info.lift.origHeight = object->model->Mat->pos.y;
    runFlags = 0;
}

void zLift::ResetTilt()
{
    xMat4x3* mat = (xMat4x3*)object->model->Mat;
    xMat3x3Copy(&info.tilt.origMat, mat);

    xVec3 dir;
    dir.y = 0.0f;
    F32 radYaw = DEG2RAD(stand->yaw);
    dir.x = isin(radYaw);
    dir.z = icos(radYaw);

    F32 rightDot = xabs(xVec3Dot(&mat->right, &dir));
    F32 atDot = xabs(xVec3Dot(&mat->at, &dir));

    xVec3 offset;
    xVec3Sub(&offset, &stand->loc, &mat->pos);

    if (rightDot < atDot) {
        if (xVec3Dot(&mat->at, &offset) > 0.0f) {
            xVec3Init(&info.tilt.rotVec, -1.0f, 0.0f, 0.0f);
        } else {
            xVec3Init(&info.tilt.rotVec, 1.0f, 0.0f, 0.0f);
        }
    } else {
        if (xVec3Dot(&mat->right, &offset) > 0.0f) {
            xVec3Init(&info.tilt.rotVec, 0.0f, 0.0f, 1.0f);
        } else {
            xVec3Init(&info.tilt.rotVec, 0.0f, 0.0f, -1.0f);
        }
    }
}

void zLift::Reset()
{
    zInteraction::Reset();
    liftState = eLiftStateIdle;

    if (GetAsset()->liftFlags & k_ZLIFT_TILT) {
        ResetTilt();
    } else {
        ResetLift();
    }
}

void zLift::Start(zCommonPlayer* player)
{
    if (player->GotoInteraction(this, stand)) {
        interactingPlayer = player;
    }
}

void zLift::Stop()
{
    if (liftState == eLiftStateStruggle) {
        liftState = eLiftStateDrop;
    }

    zInteraction::Stop();
}

void zLift::Completed()
{
    liftState = eLiftStateIdle;
    interactingPlayer = NULL;
    activated = false;
    zEntEvent(this, eEventSuccess);
    runFlags |= k_ZLIFT_COMPLETED;
}

void zLift::Ready()
{
    zLiftAsset* asset = GetAsset();
    liftState = eLiftStateStruggle;
    if (forward) {
        zProgressScript_JumpTo(forward, 0.0f);
    }

    speed = 0.0f;

    xMat4x3 tmpMat;
    xMat4x3Mul(&tmpMat, (xMat4x3*)&CURPLAYERS[0]->model->Mat[sLiftBoneIndex],
               (xMat4x3*)CURPLAYERS[0]->model->Mat);

    xVec3 hand;
    xMat3x3RMulVec(&hand, &tmpMat, &sLiftBoneOffset);
    xVec3AddTo(&hand, &tmpMat.pos);

    xMat3x3 objMat;
    xMat3x3Normalize(&objMat, (xMat3x3*)object->model->Mat);
    xVec3SubFrom(&hand, (xVec3*)&object->model->Mat->pos);

    contactOffset.x = xVec3Dot(&hand, &objMat.right);
    contactOffset.y = xVec3Dot(&hand, &objMat.up);
    contactOffset.z = xVec3Dot(&hand, &objMat.at);

    EvaluateContact();

    zEntEvent(this, eEventStart);
}

void zLift::EvaluateContact()
{
    xMat4x3 tmpMat;
    xMat4x3Mul(&tmpMat, (xMat4x3*)&interactingPlayer->model->Mat[sLiftBoneIndex],
               (xMat4x3*)interactingPlayer->model->Mat);

    xMat3x3RMulVec(&contactPoint, &tmpMat, &sLiftBoneOffset);
    xVec3AddTo(&contactPoint, &tmpMat.pos);
}

void zLift::Update(F32 dt)
{
    zInteraction::Update(dt);

    zLiftAsset* asset = GetAsset();

    if (interactingPlayer) {
        DisplayHud(interactingPlayer);
    }

    if (liftState == eLiftStateIdle) {
        if (!interactingPlayer) {
            StartInteracting((zCommonPlayer*)CURPLAYERS.GetMrI());
        }
    } else if (liftState == eLiftStateStruggle) {
        if (interactingPlayer->GetPlayerInput().on.interact) {
            xAnimSingle* single = interactingPlayer->model->Anim->Single;
            F32 dur = single->State->Data->Duration;
            single->Time += asset->progressSpeed * dt;
            if (single->Time > dur) {
                single->Time = dur;
                liftState = eLiftStateToss;
                if (forward) {
                    zProgressScript_MoveTo(forward, 100.0f);
                }

                zEntEvent(this, eEventThrown);
            }
        } else {
            zEntEvent(this, eEventFailure);
            Stop();
            return;
        }

        EvaluateContact();

        if (asset->liftFlags & k_ZLIFT_TILT) {
            CalcTilt();
            MoveTilt();
        } else {
            MoveLift();
        }
    } else if (liftState == eLiftStateToss) {
        if (asset->liftFlags & k_ZLIFT_TILT) {
            info.tilt.currAngle += DEG2RAD(asset->tossSpeed) * dt;
            F32 rFinal = DEG2RAD(asset->finalPos);
            if (info.tilt.currAngle > rFinal) {
                info.tilt.currAngle = rFinal;
                MoveTilt();
                Completed();
            } else {
                MoveTilt();
            }
        } else {
            contactPoint.y += asset->tossSpeed * dt;
            MoveLift();
            if (object->model->Mat->pos.y - info.lift.origHeight > asset->finalPos) {
                object->model->Mat->pos.y = asset->finalPos + info.lift.origHeight;
                Completed();
            }
        }
    } else if (liftState == eLiftStateDrop) {
        if (asset->liftFlags & k_ZLIFT_TILT) {
            speed -= DEG2RAD(asset->dropGravity) * dt;
            info.tilt.currAngle += speed * dt;
            if (info.tilt.currAngle < 0.0f) {
                info.tilt.currAngle = 0.0f;
                MoveTilt();
                liftState = eLiftStateIdle;
                if (forward) {
                    zProgressScript_JumpTo(forward, 0.0f);
                }

                zEntEvent(this, eEventStopMoving);
            } else {
                MoveTilt();
            }
        } else {
            speed -= asset->dropGravity * dt;
            contactPoint.y += speed * dt;
            MoveLift();
            if (object->model->Mat->pos.y < info.lift.origHeight) {
                object->model->Mat->pos.y = info.lift.origHeight;
                liftState = eLiftStateIdle;
                if (forward) {
                    zProgressScript_JumpTo(forward, 0.0f);
                }

                zEntEvent(this, eEventStopMoving);
            }
        }
    }
}

void zLift::MoveLift()
{
    xMat3x3 mat;
    xMat3x3Normalize(&mat, (xMat3x3*)object->model->Mat);

    F32 offsetY = mat.right.y * contactOffset.x;
    offsetY += mat.up.y * contactOffset.y;
    offsetY += mat.at.y * contactOffset.z;
    object->model->Mat->pos.y = contactPoint.y - offsetY;
}

void zLift::CalcTilt()
{
    zLiftRotate* rot = &info.tilt;
    xVec3 local, contact;

    xVec3Sub(&contact, &contactPoint, (xVec3*)&object->model->Mat->pos);

    local.x = xVec3Dot(&rot->origMat.right, &contact);
    local.y = xVec3Dot(&rot->origMat.up, &contact);
    local.z = xVec3Dot(&rot->origMat.at, &contact);
    local.AddScale(rot->rotVec, -xVec3Dot(&local, &rot->rotVec));

    xVec3SMul(&contact, &rot->rotVec, -xVec3Dot(&contactOffset, &rot->rotVec));
    xVec3AddTo(&contact, &contactOffset);

    xVec3SMulBy(&contact, 1.0f / xVec3Length(&contact));
    xVec3SMulBy(&local, 1.0f / xVec3Length(&local));

    rot->currAngle = xacos(xVec3Dot(&contact, &local));

    xVec3 cross;
    xVec3Cross(&cross, &contact, &local);
    if (xVec3Dot(&cross, &rot->rotVec) < 0.0f) {
        rot->currAngle = -rot->currAngle;
    }
}

void zLift::MoveTilt()
{
    zLiftRotate* rot = &info.tilt;

    xMat3x3 mat;
    xMat3x3Rot(&mat, &rot->rotVec, rot->currAngle);
    xMat3x3Mul((xMat3x3*)object->model->Mat, &mat, &rot->origMat);
}

void zLift::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventActivate:
        activated = true;
        break;

    case eEventDeactivate:
        activated = false;
        break;

    case eEventAvailable:
        available = true;
        break;

    case eEventUnavailable:
        available = false;
        break;

    case eEventStop:
        Stop();
        break;
    }
}

void zLift::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                    U32 toParamWidgetID)
{
    ((zLift*)to)->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zIceBridge::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    new (&data) zIceBridge((zIceBridgeAsset*)&asset);
}

zIceBridge::zIceBridge(zIceBridgeAsset* theAsset) : zInteraction(theAsset)
{
    eventFunc = EventCB;
    type = eInteractionTypeIceBridge;

    if (linkCount)
        link = (xLinkAsset*)(GetAsset() + 1);
    else
        link = NULL;

    object = (xEnt*)zSceneFindObject(GetAsset()->bridgeObject);
    path = (xNurbs*)xSTFindAsset(GetAsset()->pathID);
    stand = (pointer_asset*)xSTFindAsset(GetAsset()->standPointer);

    config = defaultBridgeConfig;
    config.path_width = GetAsset()->pathWidth;

    zInteraction::Reset();
}

void zIceBridge::Start(zCommonPlayer* player)
{
    if (player->GotoInteraction(this, stand)) {
        interactingPlayer = player;
    }
}

void zIceBridge::Stop()
{
    if (bridgeState != eIceBridgeStateIdle) {
        if (time < GetAsset()->buildTime) {
            zFrozoneIceBridgeMelt();
            bridgeState = eIceBridgeStateIdle;
            collisionPending = false;
        } else {
            activated = false;
        }
    }

    zInteraction::Stop();
}

void zIceBridge::Completed()
{
    zFrozoneIceBridgeMelt();
    bridgeState = eIceBridgeStateIdle;
    zInteraction::Stop();
    activated = false;
    object->model->Flags &= (U16)~ModelInstance_ExternalColor;
    object->model->Alpha = 1.0f;
    zEntEvent(this, eEventSuccess);
}

void zIceBridge::Update(F32 dt)
{
    zInteraction::Update(dt);

    if (interactingPlayer) {
        DisplayHud(interactingPlayer);
    }

    if (bridgeState == eIceBridgeStateIdle) {
        if (!interactingPlayer) {
            StartInteracting((zCommonPlayer*)CURPLAYERS.GetFrozone());
        }
        return;
    }

    F32 buildTime = GetAsset()->buildTime;
    if (time < buildTime) {
        if (!interactingPlayer->GetPlayerInput().on.interact) {
            Stop();
            return;
        }

        if (time + dt >= buildTime) {
            collisionPending = true;
            xEntShow(object);
            object->model->Flags |= ModelInstance_ExternalColor;
            object->model->Alpha = 0.0f;
        }
    }

    time += dt;

    if (time >= GetAsset()->buildTime) {
        F32 alpha = time - GetAsset()->buildTime;
        if (alpha >= 1.0f) {
            Completed();
        } else {
            object->model->Alpha = alpha;
        }
    } else {
        F32 percent = time / GetAsset()->buildTime;
        F32 range = path->end() - path->start();
        endPos = path->evaluate(path->end() - percent * range);
        zFrozoneIceBridgeMove(endPos, endPos, false);
    }
}

void zIceBridge::PostUpdate(F32)
{
    if (!collisionPending) {
        return;
    }

    const xSphere* spheres[zPlayer::MAX_EXTRA_SPHERES];
    S32 count = CURPLAYERS.GetMrI()->GetCollisionSpheres(spheres);

    xSphere avg = { 0.0f, 0.0f, 0.0f, 0.0f };
    bool hit = false;

    for (S32 i = 0; i < count; i++) {
        const xSphere* sphere = spheres[i];
        avg.center.Add(sphere->center);

        xBound bound;
        xBoundFromSphere(bound, *sphere);
        if (xBoundHitsBound(object->bound, bound)) {
            xCollis coll;
            memset(&coll, 0, sizeof(coll));
            if (xSphereHitsModel(sphere, object->model, &coll)) {
                hit = true;
                break;
            }
        }
    }

    if (!hit && count != 0) {
        avg.r = 0.6f;
        avg.center.Scale(1.0f / count);

        xBound bound;
        xBoundFromSphere(bound, avg);
        if (xBoundHitsBound(object->bound, bound)) {
            xCollis coll;
            memset(&coll, 0, sizeof(coll));
            if (xSphereHitsModel(&avg, object->model, &coll)) {
                hit = true;
            }
        }
    }

    if (!hit) {
        collisionPending = false;
        object->chkby = k_XENT_COLLTYPE_UNK_0x80 | k_XENT_COLLTYPE_PC | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_DYN |
                        k_XENT_COLLTYPE_TRIG;
        object->penby = k_XENT_COLLTYPE_PC | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_DYN;
        object->bupdate(object, (xVec3*)&object->model->Mat->pos);
    }
}

void zIceBridge::Ready()
{
    zEntEvent(this, eEventStart);
    bridgeState = eIceBridgeStateBuild;
    time = 0.0f;
    zFrozoneIceSetConfig(&config);
    zFrozoneIceBridgeStart(true);
    endPos = path->evaluate(path->end());
    collisionPending = false;
}

void zIceBridge::SceneReset(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeIceBridge];
    zIceBridge* bridgeList = (zIceBridge*)zsc->baseList[eBaseTypeIceBridge];
    for (S32 i = 0; i < count; i++) {
        bridgeList[i].Reset();
    }
}

void zIceBridge::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventActivate:
        activated = true;
        break;

    case eEventDeactivate:
        activated = false;
        break;

    case eEventAvailable:
        available = true;
        break;

    case eEventUnavailable:
        available = false;
        break;

    case eEventStop:
        Stop();
        break;
    }
}

void zIceBridge::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                         U32 toParamWidgetID)
{
    ((zIceBridge*)to)->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

namespace {
    xTWEAKABLE xFColor LIGHT_OFF_COLOR = { 1.0f, 0.0f, 0.0f, 1.0f };
    xTWEAKABLE xFColor LIGHT_ON_COLOR = { 0.0f, 1.0f, 0.0f, 1.0f };
    const xVec3 BOUND_UPPER = { 0.6f, 4.0f, 1.0f };
    const xVec3 BOUND_LOWER = { -0.6f, 1.0f, 0.5f };
    xTWEAKABLE F32 SWITCH_COMPLETE_PERCENT = 0.7f;

    struct SwitchObject : xEnt
    {
        zSwitchLever* lever;
    };

    void SetupEnt(xEnt* ent, zSwitchLeverAsset* asset)
    {
        static xEntAsset fakeAsset;
        xMemorySetV32A32(&fakeAsset, 0, sizeof(fakeAsset));
        fakeAsset.id = xStrHashCat(asset->id, "Ent");
        fakeAsset.baseType = eBaseTypeSwitchObject;
        fakeAsset.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VISIBLE_IN_CUTSCENES;
        fakeAsset.flags = k_XENT_IS_VISIBLE | k_XENT_NO_SHADOW;
        fakeAsset.redMult = 1.0f;
        fakeAsset.greenMult = 1.0f;
        fakeAsset.blueMult = 1.0f;
        fakeAsset.scale.assign(1.0f);
        fakeAsset.seeThru = 1.0f;
        fakeAsset.modelInfoID = asset->modelID;

        xEntInit(ent, &fakeAsset);
        ent->miscflags |= 0x40;
        zEntParseModelInfo(ent, asset->modelID);
        xEntSetup(ent);
        ent->collType = k_XENT_COLLTYPE_STAT;
        ent->collLev = k_XENT_COLLLEV_OBB;

        ent->bound.type = k_XBOUNDTYPE_OBB;
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
        xEntInitForType(ent);
    }

    U32 SwitchingOnCheck(xAnimTransition*, xAnimSingle*, void* object)
    {
        return ((SwitchObject*)object)->lever->GetState() == eSwitchLeverSwitchingOn;
    }

    U32 SwitchingOffCheck(xAnimTransition*, xAnimSingle*, void* object)
    {
        return ((SwitchObject*)object)->lever->GetState() == eSwitchLeverSwitchingOff;
    }

    U32 SwitchedOffCB(xAnimTransition*, xAnimSingle*, void* object)
    {
        ((SwitchObject*)object)->lever->SwitchedOff(true);
        return 0;
    }

    U32 SwitchedOnCB(xAnimTransition*, xAnimSingle*, void* object)
    {
        ((SwitchObject*)object)->lever->SwitchedOn(true);
        return 0;
    }

    U32 SwitchChangeCB(xAnimTransition* tran, xAnimSingle* anim, void* object)
    {
        ((SwitchObject*)object)->lever->SwitchChangeCB(tran, anim);
        return 0;
    }

    void AddAnim(xAnimTable* table, const char* stateName, U32 assetID, U32 animID)
    {
        animID = xStrHashCat(animID, ".anm");
        void* buffer = xSTFindAsset(animID);

        xAnimFile* afile = xAnimFileNew(buffer, "");
        xAnimTableAddFile(table, afile, stateName);
    }

    void SetupAnimTable(xEnt* ent, zSwitchLeverAsset* asset)
    {
        xAnimTransition* tran = NULL;
        xAnimTable* table = xAnimTableNew("SwitchLever");

        xAnimTableNewState(table, "OffIdle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
        xAnimTableNewState(table, "OnIdle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
        xAnimTableNewState(table, "SwitchingOff", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
        xAnimTableNewState(table, "SwitchingOn", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);

        xAnimTableNewTransition(table, "SwitchingOff", "OffIdle", NULL, SwitchedOffCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "SwitchingOn", "OnIdle", NULL, SwitchedOnCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "OnIdle", "SwitchingOff", SwitchingOffCheck, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "OffIdle", "SwitchingOn", SwitchingOnCheck, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "SwitchingOff", "SwitchingOn", SwitchingOnCheck, SwitchChangeCB, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "SwitchingOn", "SwitchingOff", SwitchingOffCheck, SwitchChangeCB, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);

        AddAnim(table, "OffIdle", asset->id, asset->offIdleAnimID);
        AddAnim(table, "OnIdle", asset->id, asset->onIdleAnimID);
        AddAnim(table, "SwitchingOff", asset->id, asset->switchOffAnimID);
        AddAnim(table, "SwitchingOn", asset->id, asset->switchOnAnimID);

        xAnimPoolAlloc(&globals.sceneCur->mempool, ent, table, ent->model);
    }
} // namespace

void zSwitchLever::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    new (&data) zSwitchLever((zSwitchLeverAsset*)&asset);
}

zSwitchLever::zSwitchLever(zSwitchLeverAsset* theAsset) : zInteraction(theAsset)
{
    eventFunc = EventCB;
    type = eInteractionTypeSwitchLever;

    if (linkCount)
        link = (xLinkAsset*)(GetAsset() + 1);
    else
        link = NULL;

    SwitchObject* switchObject = (SwitchObject*)xMEMALLOC(sizeof(SwitchObject), 0);
    switchObject->lever = this;
    object = switchObject;
    SetupEnt(object, GetAsset());
    SetupAnimTable(object, GetAsset());

    playerLocation.loc = GetAsset()->location;
    playerLocation.yaw = RAD2DEG(GetAsset()->yaw);
    playerLocation.pitch = 0.0f;
    playerLocation.roll = 0.0f;

    light = NULL;
    if (GetAsset()->lightID) {
        light = (xLight*)zSceneFindObject(GetAsset()->lightID);
    }

    if (GetAsset()->sparkOffID) {
        sparksOff = zSceneFindObject(GetAsset()->sparkOffID);
    }

    if (GetAsset()->sparkOnID) {
        sparksOn = zSceneFindObject(GetAsset()->sparkOnID);
    }

    Reset();
}

void zSwitchLever::SwitchedOn(bool sendEvent)
{
    state = eSwitchLeverOn;
    if (light) {
        xLightSetColor(light, LIGHT_ON_COLOR, 0.0f);
    }

    if (sparksOn) {
        if (sparksOn->baseType == eBaseTypeGroup) {
            xGroup* sparkGroup = (xGroup*)sparksOn;
            U32 count = xGroupGetCount(sparkGroup);

            while (count) {
                count--;
                zSparkEmitter* sparkPtr = (zSparkEmitter*)xGroupGetItemPtr(sparkGroup, count);

                sparkPtr->EmitOnce(object);
            }
        } else {
            zSparkEmitter* sparkPtr = (zSparkEmitter*)sparksOn;
            sparkPtr->EmitOnce(object);
        }
    }

    if (sendEvent) {
        zEntEvent(this, eEventLeverSwitchTurnedOn);
    }

    interactingPlayer = NULL;

    if (object->collType == k_XENT_COLLTYPE_STAT) {
        object->chkby |= k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
    }
}

void zSwitchLever::SwitchedOff(bool sendEvent)
{
    state = eSwitchLeverOff;
    if (light) {
        xLightSetColor(light, LIGHT_OFF_COLOR, 0.0f);
    }

    if (sparksOff) {
        if (sparksOff->baseType == eBaseTypeGroup) {
            xGroup* sparkGroup = (xGroup*)sparksOff;
            U32 count = xGroupGetCount(sparkGroup);

            while (count) {
                count--;
                zSparkEmitter* sparkPtr = (zSparkEmitter*)xGroupGetItemPtr(sparkGroup, count);

                sparkPtr->EmitOnce(object);
            }
        } else {
            zSparkEmitter* sparkPtr = (zSparkEmitter*)sparksOff;
            sparkPtr->EmitOnce(object);
        }
    }

    if (sendEvent) {
        zEntEvent(this, eEventLeverSwitchTurnedOff);
    }

    interactingPlayer = NULL;

    if (object->collType == k_XENT_COLLTYPE_STAT) {
        object->chkby |= k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
    }
}

void zSwitchLever::SwitchChangeCB(xAnimTransition*, xAnimSingle* anim)
{
    anim->Time = anim->State->Data->Duration * (1.0f - animPercent);
}

void zSwitchLever::Reset()
{
    zInteraction::Reset();

    lockedEntity = NULL;

    xVec3 ang = { GetAsset()->yaw, 0.0f, 0.0f };
    xEntReset(object, GetAsset()->location, ang);

    object->bound.box.box.upper = BOUND_UPPER;
    object->bound.box.box.lower = BOUND_LOWER;

    if (GetAsset()->initiallyOn) {
        SwitchedOn(false);
        xAnimPlaySetState(object->model->Anim->Single, xAnimTableGetState(object->model->Anim->Table, "OnIdle"));
    } else {
        SwitchedOff(false);
        xAnimPlaySetState(object->model->Anim->Single, xAnimTableGetState(object->model->Anim->Table, "OffIdle"));
    }

    Activate(GetAsset()->initiallyActive);
}

void zSwitchLever::CollisionOn()
{
    object->collType = k_XENT_COLLTYPE_STAT;
    object->chkby |= k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;

    xGridRemove(&object->gridb);
    xEntDefaultBoundUpdate(object, (xVec3*)&object->model->Mat->pos);
}

void zSwitchLever::CollisionOff()
{
    object->collType = k_XENT_COLLTYPE_NONE;
    object->chkby = k_XENT_COLLTYPE_NONE;
    xEntDefaultBoundUpdate(object, (xVec3*)&object->model->Mat->pos);
}

void zSwitchLever::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventDeactivate:
    case eEventActivate:
        Activate(toEvent == eEventActivate);
        break;

    case eEventAvailable:
        available = true;
        break;

    case eEventUnavailable:
        available = false;
        break;

    case eEventStop:
        Stop();
        break;

    case eEventOn:
        if (activated && state == eSwitchLeverOff) {
            state = eSwitchLeverSwitchingOn;
        }
        break;

    case eEventOff:
        if (activated && state == eSwitchLeverOn) {
            state = eSwitchLeverSwitchingOff;
        }
        break;

    case eEventDebugReset:
        Reset();
        break;

    case eEventVisible:
    case eEventFastVisible:
        xEntShow(object);
        break;

    case eEventInvisible:
    case eEventFastInvisible:
        xEntHide(object);
        break;

    case eEventCollision_Visible_On:
        xEntShow(object);

    case eEventCollisionOn:
        CollisionOn();
        break;

    case eEventCollisionReset:
        CollisionOn();
        break;

    case eEventCollision_Visible_Off:
        xEntHide(object);

    case eEventCollisionOff:
        CollisionOff();
        break;
    }
}

void zSwitchLever::Activate(bool active)
{
    activated = active;
    if (light && ((light->flags & f_XLIGHT_ON) != 0) != activated) {
        xLightOn(light, activated, 0.0f);
    }

    CollisionOff();

    if (globals.sceneCur->zen->easset->objectLightKit) {
        xModelSetLightKit(object->model, (xLightKit*)xSTFindAsset(globals.sceneCur->zen->easset->objectLightKit),
                          0.0f);
    }
}

void zSwitchLever::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                           U32 toParamWidgetID)
{
    ((zSwitchLever*)to)->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zSwitchLever::SceneReset(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeSwitchLever];
    zSwitchLever* switchList = (zSwitchLever*)zsc->baseList[eBaseTypeSwitchLever];
    for (S32 i = 0; i < count; i++) {
        switchList[i].Reset();
    }
}

void zSwitchLever::Start(zCommonPlayer* thePlayer)
{
    if (thePlayer->GotoInteraction(this, &playerLocation)) {
        interactingPlayer = thePlayer;
        zEntEvent(this, eEventSwitchLeverStart);
    }
}

void zSwitchLever::Stop()
{
    if (Switching()) {
        const xAnimSingle* single = object->model->Anim->Single;
        animPercent = single->Time / single->State->Data->Duration;
        if (animPercent < SWITCH_COMPLETE_PERCENT) {
            state = (state == eSwitchLeverSwitchingOn) ? eSwitchLeverSwitchingOff : eSwitchLeverSwitchingOn;
        }
    }

    zEntEvent(this, eEventSwitchLeverStop);
    zInteraction::Stop();
}

void zSwitchLever::Update(F32 dt)
{
    logoAlpha = zIcon_GetNewAlpha(logoAlpha, dt, trigger->frame->mat.pos,
                                  activated && !Switching() && !interactingPlayer && !lockedEntity, 40.0f);
    if (!available) {
        logoAlpha *= 0.8f;
    }

    if (Available()) {
        for (S32 i = 0; i < CURPLAYERS.size() && !interactingPlayer; i++) {
            StartInteracting((zCommonPlayer*)CURPLAYERS[i]);
        }
    }

    object->update(object, globals.sceneCur, dt);
}

void zSwitchLever::RenderModels()
{
    object->render(object);
}

void zSwitchLever::Ready()
{
    object->chkby = k_XENT_COLLTYPE_NONE;
    if (state == eSwitchLeverOff) {
        state = eSwitchLeverSwitchingOn;
    } else {
        state = eSwitchLeverSwitchingOff;
    }
}

bool zSwitchLever::Available()
{
    return activated && available && !Switching() && !interactingPlayer && !lockedEntity;
}

bool zSwitchLever::Lock(xEnt* ent)
{
    if (Available()) {
        lockedEntity = ent;
        return true;
    }

    return false;
}

void zSwitchLever::Unlock(xEnt* ent)
{
    lockedEntity = NULL;
}
