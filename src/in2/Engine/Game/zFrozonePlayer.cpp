#include "xCommon.h"
#include "zFrozonePlayer.h"

#include "zFrozonePlayerActions.h"
#include "zCommonPlayerActions.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zCombatAttack.h"
#include "zFXPunchSnow.h"
#include "zFXFrozoneSkis.h"
#include "zFrozoneBlast.h"
#include "zShrapnel.h"
#include "zEvent.h"
#include "zEntTrigger.h"
#include "zHudHealthMeter.h"
#include "zHudSuperMoveVials.h"
#include "zHudExperiencePointMeter.h"
#include "xRumbleEmitter.h"
#include "xRumbleManager.h"
#include "xModel.h"
#include "xstransvc.h"
#include "xString.h"
#include "xSndMgr.h"
#include "xTRC.h"

#define NUM_FRO_ATTACK_STATES 21

struct fist_curve_node
{
    F32 time;
    F32 alpha;
    xVec3 scale;
};

namespace {

S32 lastUsedPadFRO = -1;
xTWEAKABLE F32 PLSBOUND_RADIUS = 0.65f;
xTWEAKABLE F32 PLSBOUND_MIDRADIUS = 0.58f;
xTWEAKABLE F32 PLSBOUND_SCOOT_BACK = 0.4f;

zCombatAttack frozoneAttackStates[NUM_FRO_ATTACK_STATES];
zFX::punch_snow::config punch_snow_config;
zFX::punch_snow::config finish_snow_config;
zShrapnelAsset* iceHitList[2] = { NULL, NULL };
zShrapnelAsset* iceWhiff;
xModelInstance* FistModel;
xResponseCurve FistCurve;
U32 AttackFXModels;
zFrozoneBlast::blastStream cfgBlast;

zCommonPlayer::AttackFX AttackFXList[] = {
    { HASH_AttackPunch1L01, 0.14f, 0.27f, 0x0041, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1R01, 0.14f, 0.27f, 0x0081, 0x07, 0x15, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2L01, 0.14f, 0.27f, 0x0041, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2R01, 0.14f, 0.27f, 0x0081, 0x07, 0x15, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3L01, 0.14f, 0.27f, 0x0041, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3R01, 0.14f, 0.27f, 0x0081, 0x07, 0x15, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4L01, 0.1f, 0.24f, 0x0041, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4R01, 0.1f, 0.24f, 0x0081, 0x07, 0x15, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5L01, 0.14f, 0.27f, 0x0041, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5R01, 0.14f, 0.27f, 0x0081, 0x07, 0x15, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch6L01, 0.14f, 0.27f, 0x0041, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch6R01, 0.14f, 0.27f, 0x0081, 0x07, 0x15, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1L01, 0.14f, 0.22f, 0x0044, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1R01, 0.14f, 0.22f, 0x0084, 0x07, 0x15, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2L01, 0.14f, 0.22f, 0x0044, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2R01, 0.14f, 0.22f, 0x0084, 0x07, 0x15, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3L01, 0.19f, 0.23f, 0x0020, 0x07, 0x2A, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3R01, 0.19f, 0.23f, 0x0020, 0x07, 0x1E, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4L01, 0.15f, 0.18f, 0x0060, 0x07, 0x2A, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4R01, 0.15f, 0.18f, 0x00A0, 0x07, 0x1E, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5L01, 0.14f, 0.28f, 0x0020, 0x07, 0x2A, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5R01, 0.14f, 0.28f, 0x0020, 0x07, 0x1E, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch6L01, 0.18f, 0.46f, 0x0050, 0x07, 0x00, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch6R01, 0.18f, 0.46f, 0x0090, 0x07, 0x00, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1L01, 0.14f, 0.27f, 0x0042, 0x06, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2R01, 0.14f, 0.27f, 0x0082, 0x06, 0x15, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3L01, 0.14f, 0.27f, 0x0042, 0x06, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4L01, 0.18f, 0.46f, 0x0048, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4R01, 0.18f, 0.46f, 0x0088, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5L01, 0.18f, 0.46f, 0x0048, 0x07, 0x21, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5R01, 0.18f, 0.46f, 0x0088, 0x07, 0x21, 0.004f, NULL, 0, NULL },
};

void whiffFragCB(zFrag* frag, zFragAsset*)
{
    frag->info.projectile.angVel *= 3.0f;
    frag->info.projectile.path.initVel.y = -0.5f * xurand();
}

void hitFragCB(zFrag* frag, zFragAsset*)
{
    frag->info.projectile.angVel *= 3.0f;
}

void FrozoneHit(xEnt* hitter, const zCombatAttack* runningAttack, xEnt* hittee, const xVec3* hit_loc, const xVec3* hit_norm)
{
    if (!hittee) {
        return;
    }

    switch (runningAttack->hitEffect) {
    case zAHE_PUNCH_NORMAL:
        ((zFrozonePlayer*)hitter)->Rumble(ezCommonPlayerRumbleType_Small);
        break;
    case zAHE_PUNCH_HUGE:
        ((zFrozonePlayer*)hitter)->Rumble(ezCommonPlayerRumbleType_Medium);
        break;
    }

    zShrapnelAsset* shrap;
    if (((zFrozonePlayer*)hitter)->GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee) == ezCommonPlayerUpgradeLevel_Normal) {
        shrap = iceHitList[0];
    } else {
        shrap = iceHitList[1];
    }
    if (shrap && shrap->initCB && (xEntGetAnimFlags(hitter) & 0xF) != 6) {
        xVec3 vel;
        xVec3ScaleC(vel, *hit_norm, 2.5f);
        vel.Add(0.0f, 2.0f, 0.0f);

        xVec3 offset;
        offset.Sub(*hit_loc, *(xVec3*)&hittee->model->Mat->pos);
        shrap->initCB(shrap, hittee->model, &offset, &vel, hitFragCB);
    }
}

xRumble::compositeEffect rumbleEffects[2];

xRumble::compositeEffect& GetRumble(U32 type)
{
    return rumbleEffects[type - 3];
}

} // namespace

void zPlayerFROCreatePartAtPort(S32 port)
{
    zPlayer* player = CURPLAYERS.GetFrozone();
    zPad* pad = player->GetPad();
    if (port == -1) {
        pad = zPad::GetUnusedPad(false);
    } else {
        if (pad) {
            pad->ReleasePad();
        }
        pad = zPad::CreatePadAtPort(port, false);
    }

    if (pad) {
        player->SetPad(pad);
        player->GetPlayerInput().SetPad(pad);
    }
}

void zPlayerFROSetLastUsedPad(S32 port)
{
    lastUsedPadFRO = port;
}

S32 zPlayerFROGetLastUsedPad()
{
    return lastUsedPadFRO;
}

void zFrozonePlayer::Exit()
{
    if (pad)
        lastUsedPadFRO = pad->GetPadPort();
    else
        lastUsedPadFRO = -1;

    zCommonPlayer::Exit();
}

void zFrozonePlayer::SetupRumbles()
{
    zCommonPlayer::SetupRumbles();

    xRumble::compositeEffect& slam = GetRumble(4);
    slam.asset.time = 0.5f;
    slam.asset.intensity = 0.25f;
    slam.asset.id = IDTAG('P','L','Y','R');
    slam.asset.type = 0;

    xRumble::compositeEffect& punch = GetRumble(3);
    punch.asset.time = 0.3f;
    punch.asset.intensity = 0.5f;
    punch.asset.id = IDTAG('P','L','Y','R');
    punch.asset.type = 3;
    punch.asset.param1 = 0.1f;
}

void zFrozonePlayer::Rumble(U32 rumbleType)
{
    if (Get_humanPlayer()) {
        if (rumbleType < 3) {
            zCommonPlayer::Rumble(rumbleType);
            return;
        }

        xRumble::Manager::Get().Add(pad->GetXPad(), &GetRumble(rumbleType));
    }
}

namespace {

const S32 headBones[] = { 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, -1 };

} // namespace

S32* zFrozonePlayer::GetHeadBones()
{
    return (S32*)headBones;
}

xHierarchyBoundInitData* zFrozonePlayer::GetHierarchyBoundInitData() const
{
    static xHierarchyBoundInitData bounds[] = {
        { 6, 0.2f, 1 },
        { 4, 0.3f, 1 },
        { 2, 0.3f, 1 },
        { 42, 0.3f, 1 },
        { 46, 0.3f, 1 },
        { -2, 0.0f, 0 },
    };

    return bounds;
}

void zFrozonePlayer::BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone)
{
    MoveJaw(exJawSpeaker_Frozone, &tran[7], &quat[7]);
    zPlayer::BeforeAnimMatrices(play, quat, tran, bone);
}

void zFrozonePlayer::Init(xEntAsset* asset)
{
    zCommonPlayer::Init(asset);

    if (pad) {
        lastUsedPadFRO = pad->GetPadPort();
        if (xTRCPadCountWereActiveTotal() == 1) {
            xPadRumbleEnable(lastUsedPadFRO, globals.option_vibration_p1);
        }
    }

    zFrozonePlayerPunch* punch = (zFrozonePlayerPunch*)actionManager.GetAction(ezCommonPlayerActions_Punch);
    punch->AddAttacks(frozoneAttackStates, FrozoneHit);

    zPlayerDodge* dodge = (zPlayerDodge*)actionManager.GetAction(ezCommonPlayerActions_Dodge);
    dodge->AddAttacks(frozoneAttackStates, 3, FrozoneHit);

    zPlayerLedge* ledge = (zPlayerLedge*)actionManager.GetAction(ezCommonPlayerActions_Ledge);
    ledge->AddAttacks(frozoneAttackStates, 3, FrozoneHit);

    zFrozonePlayerIceGlide* glide = (zFrozonePlayerIceGlide*)actionManager.GetAction(ezFrozonePlayerActions_IceGlide);
    glide->AddAttacks(frozoneAttackStates);

    InitCombat(frozoneAttackStates, NUM_FRO_ATTACK_STATES);
    LoadSetupUpgrades();

    zFX::punch_snow::setup();
    punch_snow_config = zFX::punch_snow::default_config;
    punch_snow_config.emit_rate = 40.0f;
    punch_snow_config.fade_start = 0.2f;
    punch_snow_config.min_life = 0.5f;
    punch_snow_config.max_life = 1.0f;
    punch_snow_config.min_size = 0.05f;
    punch_snow_config.max_size = 0.15f;
    punch_snow_config.size_delta = -0.1f;
    punch_snow_config.min_rot = -5.0f;
    punch_snow_config.max_rot = 5.0f;
    punch_snow_config.vel_right = 0.3f;
    punch_snow_config.vel_up = 0.0f;
    punch_snow_config.vel_at = 0.0f;
    punch_snow_config.nrm_right = 0.0f;
    punch_snow_config.nrm_up = 0.0f;
    punch_snow_config.nrm_at = 0.0f;
    punch_snow_config.cone_rnd = 0.5f;
    punch_snow_config.cone_vel = 2.0f;
    punch_snow_config.gravity = -2.0f;
    punch_snow_config.glow = 0.8f;

    finish_snow_config = zFX::punch_snow::default_config;
    finish_snow_config.emit_rate = 40.0f;
    finish_snow_config.fade_start = 0.2f;
    finish_snow_config.min_life = 0.5f;
    finish_snow_config.max_life = 1.0f;
    finish_snow_config.min_size = 0.05f;
    finish_snow_config.max_size = 0.15f;
    finish_snow_config.size_delta = -0.1f;
    finish_snow_config.min_rot = -5.0f;
    finish_snow_config.max_rot = 5.0f;
    finish_snow_config.vel_right = 0.3f;
    finish_snow_config.vel_up = 0.0f;
    finish_snow_config.vel_at = 0.0f;
    finish_snow_config.nrm_right = 0.0f;
    finish_snow_config.nrm_up = 0.0f;
    finish_snow_config.nrm_at = 0.0f;
    finish_snow_config.cone_rnd = 0.5f;
    finish_snow_config.cone_vel = 2.0f;
    finish_snow_config.gravity = -2.0f;
    finish_snow_config.glow = 0.8f;

    iceHitList[0] = (zShrapnelAsset*)xSTFindAsset(xStrHash("ice_hit"), NULL);
    iceHitList[1] = (zShrapnelAsset*)xSTFindAsset(xStrHash("ice_hit_big"), NULL);
    iceWhiff = (zShrapnelAsset*)xSTFindAsset(xStrHash("ice_whiff"), NULL);

    FistModel = xModelInstanceAlloc((RpAtomic*)xSTFindAsset(HASH_iced_foe_iceblooms, NULL), NULL, 0, 0, NULL);
    FistModel->modelID = HASH_iced_foe_iceblooms;

    static const fist_curve_node fistCurve[] = {
        { 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f } },
        { 0.05f, 0.3f, { 0.1f, 0.1f, 0.1f } },
        { 0.4f, 0.4f, { 0.2f, 0.2f, 0.2f } },
        { 0.85f, 0.5f, { 0.45f, 0.6f, 0.45f } },
        { 1.0f, 0.5f, { 0.45f, 0.6f, 0.45f } },
    };

    FistCurve.reset(4, fistCurve, ARRAY_LENGTH(fistCurve));

    InitAttackFX(AttackFXList, ARRAY_LENGTH(AttackFXList));

    zFXFrozoneSkis::Init(this);

    pHealthMeter->m_nCharacter = 2;
    pExperiencePointMeter->m_nCharacter = 2;
    pSuperMoveVials->m_nCharacter = 2;

    visuallyIdentifyDecal.Setup(HASH_frozoneIdentifier);
}

F32 zFrozonePlayer::GetHierarchyMasterRadius() const
{
    return 1.0f;
}

void zFrozonePlayer::InitActions()
{
    actionManager.Init(ezFrozonePlayerActions_Count);

    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerIdle);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerSkidStop);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerWalk);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerRun);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerSlip);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerJumpStart);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerFall);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerLand);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerTriggered);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerDodge);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerLedge);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerHit);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerLaunch);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerDefeated);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerPunch);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerSwitchLever(16.0f / 60.0f));
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerCheat);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerNuke);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerFreeze);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerIceGlide);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zFrozonePlayerBridge);
}

void zFrozonePlayer::Reset()
{
    zCommonPlayer::Reset();

    Set_nearEnemyPrevious(false);
    Set_nearEnemy(false);

    zFXFrozoneSkis::Reset();
}

void zFrozonePlayer::RenderEffects()
{
    zPlayer::RenderEffects();

    if (AttackFXModels & 2) {
        xModelRender(FistModel);
    }
}

void zFrozonePlayer::BoundUpdate(xVec3* _pos)
{
    BoundUpdateBottomSphere(PLSBOUND_RADIUS);

    numExtraSpheres = 0;

    U32 animFlags = xEntGetAnimFlags(this);
    U32 playerMove = animFlags & 0xF;
    if (numExtraSpheres + 1 <= MAX_EXTRA_SPHERES && !OnLedge()) {
        BoundUpdateMidSphere(4, PLSBOUND_MIDRADIUS);
    }

    if (OnLedge()) {
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->at, -PLSBOUND_SCOOT_BACK);
    }

    zCommonPlayer::BoundUpdate(_pos);
}

void zFrozonePlayer::UpdateAttackFX(F32 dt)
{
    AttackFXModels = 0;

    if (xEntGetAnimFlags(this) & 0x4000000) {
        zCommonPlayerUpgradeLevel meleeUpgrade = GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee);
        U8 upgrade = 1 << meleeUpgrade;

        AttackFX* atk = AttackFXList;
        AttackFX* end = AttackFXList + ARRAY_LENGTH(AttackFXList);
        while (atk < end) {
            F32 time = model->Anim->Single->Time;
            U32 anim = model->Anim->Single->State->ID;
            bool attackStart = time - atk->start < dt;
            bool attackStop = atk->end - time <= dt;
            if (anim == atk->anim && time >= atk->start && time <= atk->end && (atk->upgrade & upgrade)) {
                const xModelInstance* playerModel = model;
                xMat4x3 boneMat;
                fist_curve_node value;
                xVec3 pos, nrm;
                F32 frac = (time - atk->start) / (atk->end - atk->start);

                xModelGetBoneMat(boneMat, *playerModel, atk->bone);
                pos = boneMat.pos;
                xVec3Inv(nrm, boneMat.right);

                if (atk->flags & 0x1) {
                    S32 start = (time - atk->start - dt) / atk->dt;
                    S32 end = (time - atk->start) / atk->dt;
                    if (start < 0)
                        start = 0;
                    if (end >= (S32)atk->num)
                        end = atk->num - 1;

                    xMat4x3* atk_mat = &atk->mat[start];
                    for (S32 i = start; i < end; i++, atk_mat++) {
                        xMat4x3 mat;
                        xMat4x3Mul(&mat, atk_mat, (xMat4x3*)model->Mat);

                        xVec3 vel;
                        xVec3ScaleC(vel, mat.at, punch_snow_config.vel_at);
                        xVec3AddScaled(vel, mat.up, punch_snow_config.vel_up);
                        xVec3AddScaled(vel, mat.right, punch_snow_config.vel_right);
                        xVec3 nrm;
                        xVec3ScaleC(nrm, mat.at, punch_snow_config.nrm_at);
                        xVec3AddScaled(nrm, mat.up, punch_snow_config.nrm_up);
                        xVec3AddScaled(nrm, mat.right, punch_snow_config.nrm_right);
                        xVec3 pos = mat.pos;
                        if (atk->flags & 0x40) {
                            xVec3Inv(vel);
                        }

                        zFX::punch_snow::emit(pos, nrm, punch_snow_config.emit, vel, dt, &punch_snow_config);
                    }
                }

                if (atk->flags & 0x4) {
                    xModelInstance* fist = FistModel;
                    xVec3Copy((xVec3*)&fist->Mat->right, &boneMat.at);
                    xVec3Copy((xVec3*)&fist->Mat->up, &boneMat.up);
                    xVec3Copy((xVec3*)&fist->Mat->at, &boneMat.right);
                    xVec3Copy((xVec3*)&fist->Mat->pos, &boneMat.pos);
                    if (atk->flags & 0x80) {
                        xVec3Inv(*(xVec3*)&fist->Mat->at);
                    }

                    FistCurve.eval_smooth(frac, &value.alpha);
                    fist->Alpha = value.alpha;
                    fist->Data->geometry->matList.materials[0]->color.alpha = 255.0f * value.alpha;
                    if (upgrade & 0x6) {
                        xVec3ScaleC(value.scale, 1.5f);
                    }

                    xMat3x3 scaleMat;
                    xMat3x3ScaleC(&scaleMat, value.scale.x, value.scale.y, value.scale.z);
                    xMat4x3RMul3x3((xMat4x3*)fist->Mat, &scaleMat, (xMat4x3*)fist->Mat);
                    AttackFXModels |= 2;

                    if (attackStop && iceWhiff && iceWhiff->initCB) {
                        xVec3 vel;
                        xVec3ScaleC(vel, *(xVec3*)&fist->Mat->up, 1.0f);
                        iceWhiff->initCB(iceWhiff, fist, NULL, &vel, whiffFragCB);
                    }
                }

                if (atk->flags & 0x8) {
                    S32 start = (time - atk->start - dt) / atk->dt;
                    S32 end = (time - atk->start) / atk->dt;
                    if (start < 0)
                        start = 0;
                    if (end >= (S32)atk->num)
                        end = atk->num - 1;

                    xMat4x3* atk_mat = &atk->mat[start];
                    for (S32 i = start; i < end; i++, atk_mat++) {
                        xMat4x3 mat;
                        xMat4x3Mul(&mat, atk_mat, (xMat4x3*)model->Mat);

                        xVec3 vel;
                        xVec3ScaleC(vel, mat.at, finish_snow_config.vel_at);
                        xVec3AddScaled(vel, mat.up, finish_snow_config.vel_up);
                        xVec3AddScaled(vel, mat.right, finish_snow_config.vel_right);
                        xVec3 nrm;
                        xVec3ScaleC(nrm, mat.at, finish_snow_config.nrm_at);
                        xVec3AddScaled(nrm, mat.up, finish_snow_config.nrm_up);
                        xVec3AddScaled(nrm, mat.right, finish_snow_config.nrm_right);
                        xVec3 pos = mat.pos;
                        if (atk->flags & 0x40) {
                            xVec3Inv(vel);
                        }

                        zFX::punch_snow::emit(pos, nrm, finish_snow_config.emit, vel, dt, &finish_snow_config);
                    }
                }

                if (atk->flags & 0x10) {
                    if (attackStart) {
                        cfgBlast.emitTimer = 0.0f;
                        cfgBlast.initSize = 5.0f;
                        cfgBlast.upgradeLevel = 0;
                        cfgBlast.active = true;
                        cfgBlast.colliding = true;
                        cfgBlast.singleBlast = false;
                        cfgBlast.light = NULL;
                        cfgBlast.velMultiplier = 1.0f;
                    }

                    xVec3 left, right;
                    xModelGetBoneLocation(left, *playerModel, 0x1B);
                    xModelGetBoneLocation(right, *playerModel, 0x27);
                    cfgBlast.direction.origin.Average(left, right);
                    cfgBlast.direction.dir = *(xVec3*)&playerModel->Mat->at;
                    cfgBlast.direction.max_t = 0.75f;
                    zFrozoneBlast::EmitBlastParticles(cfgBlast, dt);

                    xVec3 splashNrm = *(xVec3*)&playerModel->Mat->at;
                    xVec3 splashPos = cfgBlast.direction.origin;
                    splashPos.AddScale(splashNrm, 0.75f);
                    splashNrm.Negate();
                    zFrozoneBlast::CollisionSplash(&splashPos, &splashNrm, dt);
                }

                if (atk->flags & 0x20) {
                    if (attackStart) {
                        cfgBlast.emitTimer = 0.0f;
                        cfgBlast.initSize = 3.0f;
                        cfgBlast.upgradeLevel = 0;
                        cfgBlast.active = true;
                        cfgBlast.colliding = true;
                        cfgBlast.singleBlast = false;
                        cfgBlast.light = NULL;
                        cfgBlast.velMultiplier = 0.2f;
                    }

                    xVec3 splashNrm = *(xVec3*)&playerModel->Mat->at;
                    xVec3 splashPos;
                    xModelGetBoneLocation(splashPos, *playerModel, atk->bone);
                    splashPos.AddScale(splashNrm, 0.5f);
                    splashNrm.Negate();
                    zFrozoneBlast::CollisionSplash(&splashPos, &splashNrm, dt);

                    xVec3 dir;
                    if (atk->flags & 0x40) {
                        dir.assign(0.6f, 0.0f, 0.8f);
                    } else if (atk->flags & 0x80) {
                        dir.assign(-0.6f, 0.0f, 0.8f);
                    } else {
                        dir.assign(0.0f, 0.0f, 1.0f);
                    }

                    xVec3* origin = &cfgBlast.direction.origin;
                    xMat3x3RMulVec(&cfgBlast.direction.dir, (xMat3x3*)playerModel->Mat, &dir);
                    cfgBlast.direction.max_t = 1.5f;

                    S32 start = (time - atk->start - dt) / atk->dt;
                    S32 end = (time - atk->start) / atk->dt;
                    if (start < 0)
                        start = 0;
                    if (end >= (S32)atk->num)
                        end = atk->num - 1;

                    if (end > start) {
                        xMat4x3* atk_mat = &atk->mat[start];
                        F32 blastDt = dt / (end - start);
                        for (S32 i = start; i < end; i++, atk_mat++) {
                            xMat4x3ToWorld(origin, (xMat4x3*)model->Mat, &atk_mat->pos);
                            zFrozoneBlast::EmitBlastParticles(cfgBlast, blastDt);
                        }
                    }
                }
            }

            atk++;
        }
    }
}

void zFrozonePlayer::Update(F32 dt)
{
    zCommonPlayer::Update(dt);

    stepfx.Update_StepFX(dt, 0x2D, 0x2E, 0x31, 0x32, this);

    UpdateAttackFX(dt);
}

void zFrozonePlayer::EndUpdate(F32 dt)
{
    zCommonPlayer::EndUpdate(dt);

    zFXFrozoneSkis::Update(dt, this);
}

void zFrozonePlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventStopIceGlide:
        zFrozonePlayerIceGlide* glide = (zFrozonePlayerIceGlide*)actionManager.GetAction(ezFrozonePlayerActions_IceGlide);
        glide->Stop();
        if (from && from->baseType == eBaseTypeTrigger && !toParam[0]) {
            glide->SetNoGlideTrigger((zEntTrigger*)from);
        }
        break;
    }

    zCommonPlayer::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zFrozonePlayer::SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level)
{
    switch (forThisType) {
    case ezCommonPlayerUpgradeType_Melee:
        ((zFrozonePlayerPunch*)actionManager.GetAction(ezCommonPlayerActions_Punch))->SetUpgradeLevel(frozoneAttackStates, level);
        break;
    case ezCommonPlayerUpgradeType_AirMelee:
        ((zFrozonePlayerIceGlide*)actionManager.GetAction(ezFrozonePlayerActions_IceGlide))->SetUpgradeLevel(frozoneAttackStates, level);
        break;
    case ezCommonPlayerUpgradeType_Distance:
        ((zFrozonePlayerFreeze*)actionManager.GetAction(ezFrozonePlayerActions_Freeze))->SetUpgradeLevel(NULL, level);
        break;
    }

    zCommonPlayer::SetUpgrade(forThisType, level);
}

void zFrozonePlayer::LoadUpgrades()
{
    zFrozonePlayerPunch* punch = (zFrozonePlayerPunch*)actionManager.GetAction(ezCommonPlayerActions_Punch);
    punch->SetUpgradeLevel(frozoneAttackStates, (zCommonPlayerUpgradeLevel)powerUpTbl[ezCommonPlayerUpgradeType_Melee]);

    zFrozonePlayerIceGlide* glide = (zFrozonePlayerIceGlide*)actionManager.GetAction(ezFrozonePlayerActions_IceGlide);
    glide->SetUpgradeLevel(frozoneAttackStates, (zCommonPlayerUpgradeLevel)powerUpTbl[ezCommonPlayerUpgradeType_AirMelee]);

    zFrozonePlayerFreeze* freeze = (zFrozonePlayerFreeze*)actionManager.GetAction(ezFrozonePlayerActions_Freeze);
    freeze->SetUpgradeLevel(NULL, (zCommonPlayerUpgradeLevel)powerUpTbl[ezCommonPlayerUpgradeType_Distance]);

    zCommonPlayer::LoadUpgrades();
}

void zFrozonePlayer::LoadSetupUpgrades()
{
    zCommonPlayer::LoadSetupUpgrades();
}

F32 zFrozonePlayer::GetFreezeRayRange() const
{
    return ((const zFrozonePlayerFreeze*)actionManager.GetAction(ezFrozonePlayerActions_Freeze))->GetFreezeRayRange();
}

void zFrozonePlayer::PlayGetHitSound()
{
    xSndMgrPlay(xSndMgrGetSoundGroup("fro_gethit"), 0x800000, &frame->mat.pos, NULL, this);
}
