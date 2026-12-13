#include "xCommon.h"
#include "zMrIncrediblePlayer.h"

#include "zMrIncrediblePlayerActions.h"
#include "zCommonPlayerActions.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zCombatAttack.h"
#include "zCombatCombo.h"
#include "zFXPunchStars.h"
#include "zIncrediSlam.h"
#include "zHudHealthMeter.h"
#include "zHudSuperMoveVials.h"
#include "zHudExperiencePointMeter.h"
#include "xRumbleEmitter.h"
#include "xRumbleManager.h"
#include "xFX.h"
#include "zFXRibbonPool.h"
#include "xModelAsset.h"
#include "xColor.h"
#include "xString.h"
#include "xSndMgr.h"
#include "xTRC.h"
#include "zCombatEffects.h"
#include "xSpacePartitionTree.h"

#include <stdio.h>

#define MAX_MULTIATOMICS_COUNT 12
#define NUM_MRI_ATTACK_STATES 20 // GUESSED NAME

struct HitFX
{
    U32 anim;
    F32 start;
    F32 end;
    U32 flags;
    void* data;
};

struct alpha_value
{
    F32 a;
};

struct alpha_curve_node
{
    F32 time;
    alpha_value value;
};

struct HFXSlamInfo
{
    F32 damage_radius;
    U32 damage;
    zIncrediSlam::config* config;
};

namespace {

S32 lastUsedPadMRI = -1;
xTWEAKABLE F32 PLSBOUND_RADIUS = 0.65f;
xTWEAKABLE F32 PLSBOUND_MIDRADIUS = 0.58f;
xTWEAKABLE F32 PLSBOUND_SCOOT_BACK = 0.4f;

zCombatAttack mrIAttackStates[NUM_MRI_ATTACK_STATES];
U32 NUM_HIT_STARS = 20;
zFX::punch_stars::config punch_stars_config;
zFX::punch_stars::config hit_stars_config;
zIncrediSlam::config uppercut_slam_config;
zIncrediSlam::config finish_slam_config;
xFXRibbon::config_type punch_streak_cfg;
xFXRibbon::config_type punch_streak_upg_cfg;

xFXRibbon::curve_node punch_streak_ribbon_curve[] = {
    { 0.0f, { 0xFF, 0xFF, 0xFF, 0x20 }, 0.5f },
    { 0.6f, { 0xFF, 0xFF, 0xFF, 0x3C }, 0.2f },
    { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.0f },
};

xFXRibbon::curve_node punch_streak_upg_ribbon_curve[] = {
    { 0.0f, { 0xFF, 0xFF, 0xFF, 0x20 }, 1.0f },
    { 0.6f, { 0xFF, 0xFF, 0xFF, 0x3C }, 0.4f },
    { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.0f },
};

HFXSlamInfo uppercut_slam = { 1.0f, 10, &uppercut_slam_config };
HFXSlamInfo finish_slam = { 3.0f, 30, &finish_slam_config };

zCommonPlayer::AttackFX AttackFXList[] = {
    { HASH_AttackPunch1L01, 0.14f, 0.24f, 0x0101, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1R01, 0.14f, 0.24f, 0x0201, 0x07, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2L01, 0.07f, 0.14f, 0x0101, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2R01, 0.07f, 0.14f, 0x0201, 0x07, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3L01, 0.07f, 0.26f, 0x0101, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3R01, 0.07f, 0.26f, 0x0101, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4L01, 0.14f, 0.25f, 0x0101, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4R01, 0.14f, 0.25f, 0x0201, 0x07, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5L01, 0.11f, 0.23f, 0x0201, 0x07, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5R01, 0.11f, 0.23f, 0x0101, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch6L01, 0.14f, 0.25f, 0x0201, 0x07, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch6R01, 0.14f, 0.25f, 0x0101, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1L01, 0.14f, 0.24f, 0x0102, 0x06, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1R01, 0.14f, 0.24f, 0x0202, 0x06, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2L01, 0.07f, 0.14f, 0x0102, 0x06, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2R01, 0.07f, 0.14f, 0x0202, 0x06, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3L01, 0.07f, 0.26f, 0x0102, 0x06, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3R01, 0.07f, 0.26f, 0x0102, 0x06, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4L01, 0.14f, 0.25f, 0x0102, 0x06, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4R01, 0.14f, 0.25f, 0x0202, 0x06, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5L01, 0.11f, 0.23f, 0x0202, 0x06, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5R01, 0.11f, 0.23f, 0x0102, 0x06, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1L01, 0.14f, 0.24f, 0x0104, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1R01, 0.14f, 0.24f, 0x0204, 0x07, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2L01, 0.14f, 0.24f, 0x0104, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2R01, 0.14f, 0.24f, 0x0204, 0x07, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3L01, 0.07f, 0.26f, 0x0104, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3R01, 0.07f, 0.26f, 0x0104, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4L01, 0.14f, 0.25f, 0x0104, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4R01, 0.14f, 0.25f, 0x0204, 0x07, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5L01, 0.11f, 0.23f, 0x0204, 0x07, 0x22, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch5R01, 0.11f, 0.23f, 0x0104, 0x07, 0x14, 0.004f, NULL, 0, NULL },
    { HASH_AttackSlamLand01, 0.0f, 0.5f, 0x0204, 0x07, 0x22, 0.004f, NULL, 0, NULL },
};

HitFX HitFXList[] = {
    { HASH_AttackPunch3L01, 0.0f, 0.26f, 1, &uppercut_slam },
    { HASH_AttackPunch4R01, 0.14f, 0.25f, 1, &finish_slam },
};

void reset_punch_streak();

void MrIMeleeHit(xEnt* hitter, const zCombatAttack* runningAttack, xEnt* hittee, const xVec3* hit_loc, const xVec3* hit_norm)
{
    if (!hittee) {
        zMrIncrediblePlayer* player = (zMrIncrediblePlayer*)CURPLAYERS[0];

        U32 anim = player->model->Anim->Single->State->ID;
        HitFX* hfx = HitFXList;
        HitFX* end = HitFXList + ARRAY_LENGTH(HitFXList);
        while (hfx < end) {
            F32 time = player->model->Anim->Single->Time;
            if (anim == hfx->anim && time >= hfx->start && time <= hfx->end) {
                if (hfx->flags & 1) {
                    HFXSlamInfo* info = (HFXSlamInfo*)hfx->data;
                }
            }

            hfx++;
        }
        return;
    }

    switch (runningAttack->hitEffect) {
    case zAHE_PUNCH_NORMAL:
        ((zMrIncrediblePlayer*)hitter)->Rumble(ezCommonPlayerRumbleType_Small);
        break;
    case zAHE_PUNCH_HUGE:
        ((zMrIncrediblePlayer*)hitter)->Rumble(ezCommonPlayerRumbleType_Medium);
        break;
    }

    xVec3 nrm = *hit_norm;
    xVec3Inv(nrm);
    xVec3 pos = *hit_loc;
    F32 dt = 1.0f / 60.0f;
    for (U32 i = 0; i < NUM_HIT_STARS; i++) {
        xVec3 vel = *hit_norm;
        xVec3Inv(vel);
        vel.x += hit_stars_config.cone_rnd * (xurand() - 0.5f);
        vel.y += hit_stars_config.cone_rnd * (xurand() - 0.5f);
        vel.z += hit_stars_config.cone_rnd * (xurand() - 0.5f);
        vel *= hit_stars_config.cone_vel;
        zFX::punch_stars::emit(pos, nrm, hit_stars_config.emit, vel, dt, &hit_stars_config);
    }
}

xRumble::compositeEffect rumbleEffects[2];

xRumble::compositeEffect& GetRumble(U32 type)
{
    return rumbleEffects[type - 3];
}

} // namespace

void zPlayerMRICreatePartAtPort(S32 port)
{
    zPlayer* player = CURPLAYERS.GetMrI();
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

void zPlayerMRISetLastUsedPad(S32 port)
{
    lastUsedPadMRI = port;
}

S32 zPlayerMRIGetLastUsedPad()
{
    return lastUsedPadMRI;
}

void zMrIncrediblePlayer::Exit()
{
    if (pad)
        lastUsedPadMRI = pad->GetPadPort();
    else
        lastUsedPadMRI = -1;

    zCommonPlayer::Exit();
}

void zMrIncrediblePlayer::SetupRumbles()
{
    zCommonPlayer::SetupRumbles();

    xRumble::compositeEffect& punch = GetRumble(3);
    punch.asset.time = 0.7f;
    punch.asset.intensity = 1.0f;
    punch.asset.id = IDTAG('P','L','Y','R');
    punch.asset.type = 3;
    punch.asset.param1 = punch.asset.time;

    xRumble::compositeEffect& slam = GetRumble(4);
    slam.asset.time = 0.8f;
    slam.asset.intensity = 0.33f;
    slam.asset.id = IDTAG('P','L','Y','R');
    slam.asset.type = 0;
}

void zMrIncrediblePlayer::Rumble(U32 rumbleType)
{
    if (Get_humanPlayer()) {
        if (rumbleType < 3) {
            zCommonPlayer::Rumble(rumbleType);
            return;
        }

        xRumble::Manager::Get().Add(pad->GetXPad(), &GetRumble(rumbleType));
    }
}

void zMrIncrediblePlayer::Init(xEntAsset* asset)
{
    zCommonPlayer::Init(asset);

    if (pad) {
        lastUsedPadMRI = pad->GetPadPort();
        if (xTRCPadCountWereActiveTotal() == 1) {
            xPadRumbleEnable(lastUsedPadMRI, globals.option_vibration_p1);
        }
    }

    InitAtomicRenderOrder();

    zccombo.init();

    new zIncrediSlam;
    new zIncrediSlam;
    new zIncrediSlam;

    prev_at = frame->mat.at;
    prev_bi_normal.x = prev_bi_normal.z = 0.0f;
    prev_bi_normal.y = 1.0f;
    x_lean = y_lean = 1.0f;
    last_sign = 0.0f;

    xVec3Init(&leftFoot.offset, 0.0f, -0.005f, 0.0f);
    leftFoot.bone = 0x3A;
    xVec3Init(&leftFoot.lockPos, 0.0f, 0.0f, 0.0f);

    xVec3Init(&rightFoot.offset, 0.0f, -0.005f, 0.0f);
    rightFoot.bone = 0x3E;
    xVec3Init(&rightFoot.lockPos, 0.0f, 0.0f, 0.0f);

    zMrIPlayerPunch* punch = (zMrIPlayerPunch*)actionManager.GetAction(ezCommonPlayerActions_Punch);
    punch->AddAttacks(mrIAttackStates, MrIMeleeHit);

    zMrIPlayerSlam* slam = (zMrIPlayerSlam*)actionManager.GetAction(ezMrIPlayerActions_Slam);
    slam->AddAttacks(mrIAttackStates);

    zPlayerDodge* dodge = (zPlayerDodge*)actionManager.GetAction(ezCommonPlayerActions_Dodge);
    dodge->AddAttacks(mrIAttackStates, 2, MrIMeleeHit);

    zPlayerLedge* ledge = (zPlayerLedge*)actionManager.GetAction(ezCommonPlayerActions_Ledge);
    ledge->AddAttacks(mrIAttackStates, 2, MrIMeleeHit);

    InitCombat(mrIAttackStates, NUM_MRI_ATTACK_STATES);
    LoadSetupUpgrades();

    frozenThrowDamage = FALSE;

    zFX::punch_stars::setup();
    punch_stars_config = zFX::punch_stars::default_config;
    punch_stars_config.emit_rate = 40.0f;
    punch_stars_config.emit_radius = 0.1f;
    punch_stars_config.fade_start = 0.0f;
    punch_stars_config.min_life = 0.4f;
    punch_stars_config.max_life = 0.4f;
    punch_stars_config.min_size = 0.8f;
    punch_stars_config.max_size = 0.8f;
    punch_stars_config.min_rot = 0.0f;
    punch_stars_config.max_rot = 0.0f;
    punch_stars_config.size_delta = -8.0f;
    punch_stars_config.vel_at = 0.0f;
    punch_stars_config.vel_up = 0.0f;
    punch_stars_config.vel_right = 1.0f;
    punch_stars_config.nrm_at = 0.0f;
    punch_stars_config.nrm_up = 0.0f;
    punch_stars_config.nrm_right = 0.0f;
    punch_stars_config.gravity = 0.0f;
    punch_stars_config.glow = 0.25f;
    punch_stars_config.r = 0xFF;
    punch_stars_config.g = 0x80;
    punch_stars_config.b = 0x40;

    hit_stars_config = zFX::punch_stars::default_config;
    hit_stars_config.emit_rate = 60.0f;
    hit_stars_config.fade_start = 0.1f;
    hit_stars_config.min_life = 0.2f;
    hit_stars_config.max_life = 0.4f;
    hit_stars_config.min_size = 0.25f;
    hit_stars_config.max_size = 0.5f;
    hit_stars_config.min_rot = 15.0f;
    hit_stars_config.max_rot = -15.0f;
    hit_stars_config.size_delta = 0.0f;
    hit_stars_config.cone_rnd = 1.0f;
    hit_stars_config.cone_vel = 10.0f;
    hit_stars_config.gravity = 0.0f;
    hit_stars_config.glow = 0.5f;

    uppercut_slam_config = zIncrediSlam::default_config;
    uppercut_slam_config.use_scroll = false;
    uppercut_slam_config.shake_camera = false;
    uppercut_slam_config.decal_size = 1.0f;
    uppercut_slam_config.num_waves = 1;
    uppercut_slam_config.start_alpha = 1.0f;
    uppercut_slam_config.waveParams.height = 0.8f;
    uppercut_slam_config.waveParams.speed = 40.0f;
    uppercut_slam_config.center.velAdd.y = 4.0f;

    finish_slam_config = zIncrediSlam::default_config;
    finish_slam_config.use_scroll = false;
    finish_slam_config.shake_camera = false;
    finish_slam_config.decal_size = 3.0f;
    finish_slam_config.waveParams.height = 1.2f;
    finish_slam_config.waveParams.speed = 120.0f;

    static const alpha_curve_node alphaCurve[] = {
        { 0.0f, { 0.0f } },
        { 0.4f, { 0.9f } },
        { 0.85f, { 0.5f } },
        { 1.0f, { 0.0f } },
    };

    mShockWaveAlphaCurve.reset(1, alphaCurve, ARRAY_LENGTH(alphaCurve));

    punch_streak_cfg.flags = 5;
    punch_streak_cfg.blend_src = 5;
    punch_streak_cfg.blend_dst = 2;
    punch_streak_cfg.life_time = 0.25f;
    punch_streak_cfg.pivot = 0.5f;
    punch_streak_cfg.curve = punch_streak_ribbon_curve;
    punch_streak_cfg.curve_size = ARRAY_LENGTH(punch_streak_ribbon_curve);
    punch_streak_cfg.raster = xFXRibbon::get_raster("Punch_streak");

    punch_streak_upg_cfg.flags = 5;
    punch_streak_upg_cfg.blend_src = 5;
    punch_streak_upg_cfg.blend_dst = 2;
    punch_streak_upg_cfg.life_time = 0.25f;
    punch_streak_upg_cfg.pivot = 0.5f;
    punch_streak_upg_cfg.curve = punch_streak_upg_ribbon_curve;
    punch_streak_upg_cfg.curve_size = ARRAY_LENGTH(punch_streak_upg_ribbon_curve);
    punch_streak_upg_cfg.raster = xFXRibbon::get_raster("Punch_streak");

    InitAttackFX(AttackFXList, ARRAY_LENGTH(AttackFXList));

    pHealthMeter->m_nCharacter = 1;
    pExperiencePointMeter->m_nCharacter = 1;
    pSuperMoveVials->m_nCharacter = 1;

    visuallyIdentifyDecal.Setup(HASH_MrIIdentifier);
}

void zMrIncrediblePlayer::InitAtomicRenderOrder()
{
    atomics_count = 0;
    atomics_order = NULL;
    U32 assetID = asset->modelInfoID;
    atomics_order = (U32*)xMEMALLOC(MAX_MULTIATOMICS_COUNT * sizeof(U32), 0);

    for (U32 i = 0; i < MAX_MULTIATOMICS_COUNT; i++)
        atomics_order[i] = i;

    U16 size;
    xModelAssetParam* param = zEntGetModelParams(assetID, &size);
    while (param) {
        char buffer[256];
        sprintf(buffer, "Atomic%d", atomics_count);
        if (param->HashID == xStrHash(buffer)) {
            buffer[0] = '\0';
            sprintf(buffer, "%s", param->String);
            U32 idx = buffer[0] - '0';
            atomics_order[atomics_count++] = idx;
        }

        param = zParamGetNext(param, &size);
    }
}

void zMrIncrediblePlayer::SceneSetup()
{
    zCombatEffects::PunchEffect::SetPunchEffectColor(g_RED);
    zPlayer::SceneSetup();

    reset_punch_streak();
}

void zMrIncrediblePlayer::Reset()
{
    zCommonPlayer::Reset();

    surfSlickness = 1;
    surfFriction = 1.0f;
    surfDamping = minVelmag;
    lastSlickness = 1;
    surfSticky = 0;
    surfSticky = 0;
}

void zMrIncrediblePlayer::DefaultBeginUpdate(F32 dt)
{
    S32 num_bones = model->Anim->BoneCount;
    xModelInstance* m = model;
    while (m) {
        for (S32 i = 0; i < num_bones; i++) {
            m->Mat[i + 1].pos.x -= bone_adjust.x;
            m->Mat[i + 1].pos.y -= bone_adjust.y;
            m->Mat[i + 1].pos.z -= bone_adjust.z;
        }

        m = m->Next;
    }

    zCommonPlayer::DefaultBeginUpdate(dt);
}

void zMrIncrediblePlayer::DefaultUpdate(F32 dt, bool defeated)
{
    zCommonPlayer::DefaultUpdate(dt, defeated);

    zccombo.update(dt);

    stepfx.Update_StepFX(dt, 0x2F, 0x30, 0x33, 0x34, this);

    Update_Particles(dt);

    Update_FX(dt);
}

void zMrIncrediblePlayer::RenderEffects()
{
    zPlayer::RenderEffects();
}

void zMrIncrediblePlayer::BoundUpdate(xVec3* _pos)
{
    BoundUpdateBottomSphere(PLSBOUND_RADIUS);

    numExtraSpheres = 0;

    U32 animFlags = xEntGetAnimFlags(this);
    U32 playerMove = animFlags & 0xF;
    if (playerMove != 6 && numExtraSpheres + 1 <= MAX_EXTRA_SPHERES && !OnLedge() &&
        (!currAction || currAction->GetType() != eInteractionTypeLift)) {
        BoundUpdateMidSphere(4, PLSBOUND_MIDRADIUS);
    }

    zMrIPlayerCarry* carry = (zMrIPlayerCarry*)actionManager.GetAction(ezMrIPlayerActions_Carry);
    if (carry->ExtraCarrySphere() && numExtraSpheres + 1 <= MAX_EXTRA_SPHERES) {
        numExtraSpheres++;
        xSphere* itemSphere = &extraSpheres[numExtraSpheres - 1];
        itemSphere->center = get_bone_world_position(6);
        itemSphere->center += GetBoundOffset();
        itemSphere->center.y += 1.5f * carry->GetRadius();
        itemSphere->r = carry->GetRadius();
    }

    if ((currAction && currAction->GetType() == eInteractionTypeLift) || OnLedge()) {
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->at, -PLSBOUND_SCOOT_BACK);
    }

    zCommonPlayer::BoundUpdate(_pos);
}

void zMrIncrediblePlayer::BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone)
{
    MoveJaw(exJawSpeaker_MrIncredible, &tran[7], &quat[7]);
    zPlayer::BeforeAnimMatrices(play, quat, tran, bone);
}

void zMrIncrediblePlayer::Update_Particles(F32)
{
}

void zMrIncrediblePlayer::Update_FX(F32 dt)
{
    UpdateAttackFX(dt);
}

bool zMrIncrediblePlayer::AllowInteraction(zInteraction*)
{
    if (currAction) {
        return false;
    }

    if (currentHitType != eHitType_None) {
        return false;
    }

    zMrIPlayerCarry* carry = (zMrIPlayerCarry*)actionManager.GetAction(ezMrIPlayerActions_Carry);
    if (carry->Carrying()) {
        return false;
    }

    if (GetCombat()->runningAttack) {
        return false;
    }

    U32 id = model->Anim->Single->State->ID;
    if (id == xStrHash("CrouchDodgeFront01") || id == xStrHash("CrouchDodgeBack01") || id == xStrHash("CrouchDodgeLeft01") ||
        id == xStrHash("CrouchDodgeRight01")) {
        return false;
    }

    return true;
}

bool zMrIncrediblePlayer::SuperSlamming() const
{
    return actionManager.GetCurrentActionID() == ezMrIPlayerActions_Slam;
}

namespace {

F32 time;
F32 lastTime;
xFXRibbon* up;
F32 distance;
xVec3 averageWidth;
xTWEAKABLE F32 segmentLayDist = 0.2f;
xTWEAKABLE S32 averagePrevNormals = 4;

void fix_punch_streak_ribbon(xFXRibbon* effect, const xVec3* diff)
{
    for (xFXRibbon::joint_iterator it = effect->begin(); it != effect->end(); ++it) {
        xVec3 dir;
        if (effect->size() > 1) {
            if (it + 1 == effect->end()) {
                dir.Sub(it->loc, (it - 1)->loc);
            }
            else if (it == effect->begin()) {
                dir.Sub((it + 1)->loc, it->loc);
            } else {
                dir.Sub((it + 1)->loc, (it - 1)->loc);
            }

            dir.safe_normalize(xVec3::m_Null);
            it->norm.cross(dir, globals.cam->mat.at);
        }

        if (diff) {
            it->loc += *diff;
        }
    }
}

void start_punch_streak(bool upgraded)
{
    time = 0.0f;
    lastTime = 0.0f;
    if (up && up->visible())
        zFXRibbonPoolDelete(up);
    up = zFXRibbonPoolNew();
    if (up) {
        if (upgraded) {
            up->set_config(&punch_streak_upg_cfg);
        } else {
            up->set_config(&punch_streak_cfg);
        }
    }
}

void stop_punch_streak()
{
    time = -1.0f;
}

void update_and_add_to_punch_streak(xFXRibbon* effect, xMat4x3* mat, U32 count, xEntFrame* frame)
{
    xVec3 prevElement;
    if (effect->size()) {
        xVec3* cacheElement = &(mat - 1)->pos;
        xMat3x3RMulVec(&prevElement, &frame->mat, cacheElement);
        xVec3Add(&prevElement, &prevElement, &frame->oldmat.pos);
    }

    xQuat oldOrient, newOrient;
    xQuatFromMat(&oldOrient, &frame->oldmat);
    xQuatFromMat(&newOrient, &frame->mat);
    for (U32 i = 0; i < count; i++) {
        xVec3* cacheElement = &mat[i].pos;
        xVec3 center;
        F32 percent = 1.0f;
        xVec3 pos;
        if (count > 1) {
            percent = (F32)i / (count - 1);
        }
        pos.Lerp(frame->oldmat.pos, frame->mat.pos, percent);

        xQuat orient;
        xMat3x3 orientMat;
        xQuatSlerp(&orient, &oldOrient, &newOrient, percent);
        xQuatToMat(&orient, &orientMat);
        xMat3x3RMulVec(&center, &orientMat, cacheElement);
        xVec3Add(&center, &center, &pos);

        if (effect->size() == 0) {
            effect->insert(center, xVec3::m_Null, 0.0f, 0.0f, 0);
            distance = 0.0f;
            averageWidth = xVec3::m_Null;
        } else {
            xVec3 dir;
            dir.Sub(center, prevElement);
            distance += center.Distance(prevElement);

            xVec3* prevWidth = &up->begin()->norm;

            if (xfeq0(dir.length2())) {
                continue;
            }

            dir.normalize();

            xVec3 widthDir, negWidthDir;
            widthDir.cross(dir, globals.cam->mat.at);
            if (xfeq0(widthDir.length2())) {
                continue;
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

                for (S32 ct = 0; ct < (S32)up->size() && ct < averagePrevNormals; ct++) {
                    norm += (up->begin() + ct)->norm;
                }

                norm.normalize();
                up->insert(center, norm, 1.0f, 1.0f, 0);
                averageWidth = xVec3::m_Null;
                distance = 0.0f;
            }
        }

        prevElement = center;
    }
}

void update_punch_streak(xMat4x3* mat, U32 count, xEntFrame* frame, F32 dt)
{
    time += dt;
    if (up && up->visible()) {
        xVec3 diff;
        diff.Sub(frame->mat.pos, frame->oldmat.pos);
        fix_punch_streak_ribbon(up, &diff);
    }

    update_and_add_to_punch_streak(up, mat, count, frame);
}

void reset_punch_streak()
{
    up = NULL;
}

} // namespace

void zMrIncrediblePlayer::UpdateAttackFX(F32 dt)
{
    if (xEntGetAnimFlags(this) & 0x4000000) {
        modelRender = 0;

        zCommonPlayerUpgradeLevel meleeUpgrade = GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee);
        U8 upgrade = 1 << meleeUpgrade;

        AttackFX* atk = AttackFXList;
        AttackFX* end = AttackFXList + ARRAY_LENGTH(AttackFXList);
        while (atk < end) {
            F32 time = model->Anim->Single->Time;
            U32 anim = model->Anim->Single->State->ID;
            bool attackStart = time >= atk->start && time - atk->start < dt;
            bool attackStop = atk->end - time <= dt;
            if (anim == atk->anim && time >= atk->start && time <= atk->end && (atk->upgrade & upgrade)) {
                const xModelInstance* playerModel = model;
                xMat4x3 boneMat;
                xVec3 pos, nrm;
                F32 frac = (time - atk->start) / (atk->end - atk->start);

                xModelGetBoneMat(boneMat, *playerModel, atk->bone);
                pos = boneMat.pos;
                xVec3Inv(nrm, boneMat.right);

                if (atk->flags & 1) {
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
                        xVec3ScaleC(vel, mat.at, punch_stars_config.vel_at);
                        xVec3AddScaled(vel, mat.up, punch_stars_config.vel_up);
                        xVec3AddScaled(vel, mat.right, punch_stars_config.vel_right);
                        xVec3 nrm;
                        xVec3ScaleC(nrm, mat.at, punch_stars_config.nrm_at);
                        xVec3AddScaled(nrm, mat.up, punch_stars_config.nrm_up);
                        xVec3AddScaled(nrm, mat.right, punch_stars_config.nrm_right);
                        xVec3 pos = mat.pos;
                        pos.x += punch_stars_config.emit_radius * (xurand() - 0.5f);
                        pos.y += punch_stars_config.emit_radius * (xurand() - 0.5f);
                        pos.z += punch_stars_config.emit_radius * (xurand() - 0.5f);
                        zFX::punch_stars::emit(pos, nrm, punch_stars_config.emit, vel, dt, &punch_stars_config);
                    }
                }

                if (atk->flags & 4) {
                    if (attackStart) {
                        start_punch_streak(meleeUpgrade != ezCommonPlayerUpgradeLevel_Normal);
                    }

                    S32 start = (time - atk->start - dt) / atk->dt;
                    S32 end = (time - atk->start) / atk->dt;
                    if (start < 0)
                        start = 0;
                    if (end >= (S32)atk->num)
                        end = atk->num - 1;

                    xMat4x3* atk_mat = &atk->mat[start];
                    U32 count = end - start;
                    update_punch_streak(atk_mat, count, frame, dt);

                    if (attackStop) {
                        stop_punch_streak();
                    }
                }
            }

            atk++;
        }
    }
}

F32 zMrIncrediblePlayer::InitialDepenetrationVelocity()
{
    if (((xEntGetAnimFlags(this) & 0x4000000) != 0) == true) {
        return 20.0f;
    }

    return zPlayer::InitialDepenetrationVelocity();
}

void zMrIncrediblePlayer::BreakGrab()
{
    zMrIPlayerCarry* carry = (zMrIPlayerCarry*)actionManager.GetAction(ezMrIPlayerActions_Carry);
    carry->BreakGrab();
}

xVec3 zMrIncrediblePlayer::get_target()
{
    xVec3 centerPos = zCommonPlayer::get_target();
    zMrIPlayerCarry* carry = (zMrIPlayerCarry*)actionManager.GetAction(ezMrIPlayerActions_Carry);
    if (carry->Carrying()) {
        centerPos.y -= 0.5f;
    }

    return centerPos;
}

namespace {

const S32 headBones[] = { 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -1 };

} // namespace

S32* zMrIncrediblePlayer::GetHeadBones()
{
    return (S32*)headBones;
}

void zMrIncrediblePlayer::InitActions()
{
    actionManager.Init(ezMrIPlayerActions_Count);

    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerIdle);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerSkidStop);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerWalk);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerRun);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerSlip);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerJumpStart);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerFall);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerLand);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerTriggered);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerDodge);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerLedge);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerHit);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerLaunch);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerDefeated);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerPunch);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerSwitchLever(16.0f / 60.0f));
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerNuke);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerCarry);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerCarriedHit);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerGrabWhif);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerLift);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zMrIPlayerSlam);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerCheat);
}

xHierarchyBoundInitData* zMrIncrediblePlayer::GetHierarchyBoundInitData() const
{
    static xHierarchyBoundInitData bounds[] = {
        { 2, 0.425f, 1 },
        { 5, 0.3f, 1 },
        { 4, 0.35f, 1 },
        { 45, 0.2f, 3 },
        { 49, 0.2f, 4 },
        { 46, 0.15f, 3 },
        { 50, 0.15f, 4 },
        { 18, 0.2f, 3 },
        { 32, 0.2f, 4 },
        { 19, 0.15f, 3 },
        { 33, 0.15f, 4 },
        { 17, 0.2f, 3 },
        { 31, 0.2f, 4 },
        { -2, 0.0f, 0 },
    };

    return bounds;
}

F32 zMrIncrediblePlayer::GetHierarchyMasterRadius() const
{
    return 1.15f;
}

void zMrIncrediblePlayer::SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level)
{
    zMrIPlayerPunch* punch = NULL;
    zMrIPlayerSlam* slam = NULL;

    switch (forThisType) {
    case ezCommonPlayerUpgradeType_Melee:
        punch = (zMrIPlayerPunch*)actionManager.GetAction(ezCommonPlayerActions_Punch);
        punch->SetUpgradeLevel(mrIAttackStates, level);
        break;
    case ezCommonPlayerUpgradeType_AirMelee:
        slam = (zMrIPlayerSlam*)actionManager.GetAction(ezMrIPlayerActions_Slam);
        slam->SetUpgradeLevel(mrIAttackStates, level);
        break;
    }

    zCommonPlayer::SetUpgrade(forThisType, level);
}

void zMrIncrediblePlayer::LoadUpgrades()
{
    zMrIPlayerPunch* punch = (zMrIPlayerPunch*)actionManager.GetAction(ezCommonPlayerActions_Punch);
    punch->SetUpgradeLevel(mrIAttackStates, (zCommonPlayerUpgradeLevel)powerUpTbl[ezCommonPlayerUpgradeType_Melee]);

    zMrIPlayerSlam* slam = (zMrIPlayerSlam*)actionManager.GetAction(ezMrIPlayerActions_Slam);
    slam->SetUpgradeLevel(mrIAttackStates, (zCommonPlayerUpgradeLevel)powerUpTbl[ezCommonPlayerUpgradeType_AirMelee]);

    zCommonPlayer::LoadUpgrades();
}

void zMrIncrediblePlayer::LoadSetupUpgrades()
{
    zCommonPlayer::LoadSetupUpgrades();
}

bool zMrIncrediblePlayer::CollideWithNPC()
{
    U32 id = model->Anim->Single->State->ID;
    bool collide = true;
    if (id == HASH_AttackSlamFall01 || id == HASH_AttackSlam01 || id == HASH_AttackSlamLand01) {
        collide = false;
    }

    return collide;
}

void zMrIncrediblePlayer::PlayGetHitSound()
{
    xSndMgrPlay(xSndMgrGetSoundGroup("MrI_Get_Hit_SGRP"), 0x800000, &frame->mat.pos, NULL, this);
}

xEnt* zMrIncrediblePlayer::GetCarriedEntity()
{
    if (actionManager.GetCurrentActionID() != ezMrIPlayerActions_Carry) {
        return NULL;
    }

    zMrIPlayerCarry* carry = (zMrIPlayerCarry*)actionManager.GetAction(ezMrIPlayerActions_Carry);
    return carry->GetCarried();
}
