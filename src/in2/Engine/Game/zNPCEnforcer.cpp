#include "xCommon.h"
#include "zNPCEnforcer.h"

#include "xCam.h"
#include "zCineFXShared.h"
#include "zEvent.h"
#include "zFXLightDust.h"
#include "zFXShockwave.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zNPCCombat.h"
#include "zNPCDrillMovementDust.h"
#include "zNPCLevelSpecific.h"
#include "zSparkEmitter.h"

namespace zNPC {

static zFX::zNPCDrillMovementDust::config sNPCEnforcerElitePlumeDirtConfig;
static zFX::zNPCDrillMovementDust::config sNPCEnforcerMovementDirtConfig;
static zFX::zNPCDrillMovementDust::config sNPCEnforcerFallingSpawnDirtConfig;
static zFX::zNPCDrillMovementDust::config sNPCEnforcerFallingSpawnRocksConfig;
static zFX::zNPCDrillMovementDust::config sNPCEnforcerFallingSpawnDustRingConfig;
static zFX::light_dust::config sNPCEnforcerExhaustConfig;
static zSparkEmitterAsset sNPCEnforcerBladeSparks;
static zCombatAttack sEnforcerCombatAttackBasic[10];
static zCombatAttack sEnforcerCombatAttackElite[11];
static zFXShockwaveConfig zNPCEnforcerShockWave;

void zNPCEnforcerMeleeAttack::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "RA_T_AttackCharge", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCEnforcerMeleeAttack::setup()
{
    zNPCMeleeMeleeAttack::setup();

    if (owner->GetVariant() == 0) {
        attackAnim = xStrHash("RA_T_AttackCharge");
    } else {
        U32 swing = xStrHash("RA_T_AttackSwing");
        U32 multi = xStrHash("RA_T_AttackMulti");
        if (xrand_RandomInt32() & 1) {
            attackAnim = swing;
        } else {
            attackAnim = multi;
        }
    }
}

void zNPCEnforcerMeleeAttack::enterBehavior(const zNPCCommonBehavior*)
{
    sparkEmitRemaining = 0.0f;

    xMat4x3 mat;
    xMat4x3Mul(&mat, (xMat4x3*)&owner->model->Mat[9], (xMat4x3*)owner->model->Mat);
    lastSparkPos = mat.pos;

    xEnt* target = owner->perception.GetPriorityTarget();
    if (target) {
        owner->SetAttackingPlayerEnt(target, 2.0f);
    }

    if (owner->GetVariant() == 0) {
        U32 charge = xStrHash("RA_T_AttackCharge");
        setAnimState(charge, 0.3f, NULL);
        attackAnim = charge;
    } else if (owner->GetVariant() == 1) {
        U32 swing = xStrHash("RA_T_AttackSwing");
        U32 multi = xStrHash("RA_T_AttackMulti");
        if (attackAnim == swing) {
            setAnimState(multi, 0.3f, NULL);
            attackAnim = multi;
        } else {
            setAnimState(swing, 0.3f, NULL);
            attackAnim = swing;
        }
    }

    widget.enter((zNPCMelee*)owner);
    shockwaveDone = 0;
    ((zNPCEnforcer*)owner)->bladeRumbleDone = false;
}

void zNPCEnforcerMeleeAttack::updateBehavior(F32 dt)
{
    zNPCMeleeMeleeAttack::updateBehavior(dt);

    if (owner->GetVariant() == 0 && inAnimState(xStrHash("RA_T_AttackCharge"), 0.0f, NULL) &&
        owner->model->Anim->Single->Time > 0.4f && owner->model->Anim->Single->Time < 4.3f) {
        xMat4x3 mat;
        xMat4x3Mul(&mat, (xMat4x3*)&owner->model->Mat[9], (xMat4x3*)owner->model->Mat);
        while (sparkEmitRemaining > 0.03333f) {
            zSparkEmitter::EmitSparksLine(sNPCEnforcerBladeSparks, lastSparkPos, mat.pos, *xEntGetUpDirection(owner),
                                          sparkEmitRemaining, sparkEmitRemaining - 0.03333f, -1, -1,
                                          ISND_INVALID_SND_GROUP_HANDLE);
            sparkEmitRemaining -= 0.03333f;
        }
        lastSparkPos = mat.pos;
        sparkEmitRemaining += dt;

        if (!((zNPCEnforcer*)owner)->bladeRumbleDone) {
            ((zNPCEnforcer*)owner)->bladeRumbleDone = true;
            owner->StartRumble(ezNPCRT_Small, &mat.pos);
        }
    }

    if (owner->GetVariant() == 1 && inAnimState(xStrHash("RA_T_AttackSwing"), 0.0f, NULL)) {
        F32 emitRate, shockwaveTime;
        switch (shockwaveDone) {
        case 0:
            shockwaveTime = 1.6f;
            break;
        case 1:
            shockwaveTime = 1.95f;
            break;
        case 2:
            shockwaveTime = 2.4f;
            break;
        case 3:
            shockwaveTime = -1.0f;
            break;
        }

        if (shockwaveTime != -1.0f && owner->model->Anim->Single->Time < shockwaveTime &&
            owner->model->Anim->Single->Time + dt * owner->model->Anim->Single->CurrentSpeed > shockwaveTime) {
            xMat4x3 mat;
            xMat4x3Copy(&mat, (xMat4x3*)&owner->model->Mat[9]);
            xMat4x3Mul(&mat, &mat, (xMat4x3*)owner->model->Mat);
            xMat3x3SMul(&mat, &owner->frame->mat, 0.6f);
            mat.pos.y = owner->frame->mat.pos.y;

            if (zNPCEnforcerShockWave.modelFile) {
                zFXShockwaveStart(&zNPCEnforcerShockWave, mat.pos, 1.0f);
            }

            ((zNPCMelee*)owner)->EmitShockwaveDecal(mat.pos);

            emitRate = sNPCEnforcerElitePlumeDirtConfig.emit_rate;
            sNPCEnforcerElitePlumeDirtConfig.emit_rate = emitRate / dt;
            zFX::zNPCDrillMovementDust::emit(mat.pos, *xEntGetUpDirection(owner), plumeEmitRemaining, g_O3, dt,
                                             &sNPCEnforcerElitePlumeDirtConfig, -1);
            sNPCEnforcerElitePlumeDirtConfig.emit_rate = emitRate;

            owner->StartRumble(ezNPCRT_Small, &mat.pos);
            shockwaveDone++;
        }
    }
}

bool zNPCEnforcer_FallingSpawnToShuffleAndTauntTest(xEnt*, behavior* current, behavior*)
{
    if (current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

void zNPCEnforcerFallingSpawn::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "FA_T_Fall01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCEnforcerFallingSpawn::setup()
{
    sNPCEnforcerFallingSpawnDirtConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCEnforcerFallingSpawnDirtConfig.emit_rate = 200.0f;
    sNPCEnforcerFallingSpawnDirtConfig.fade_start = 0.7f;
    sNPCEnforcerFallingSpawnDirtConfig.glow = 0.5f;
    sNPCEnforcerFallingSpawnDirtConfig.max_life = 0.6f;
    sNPCEnforcerFallingSpawnDirtConfig.min_life = 0.6f;
    sNPCEnforcerFallingSpawnDirtConfig.max_size = 2.0f;
    sNPCEnforcerFallingSpawnDirtConfig.min_size = 1.5f;
    sNPCEnforcerFallingSpawnDirtConfig.size_delta = 1.5f;
    sNPCEnforcerFallingSpawnDirtConfig.slow = 10.0f;
    sNPCEnforcerFallingSpawnDirtConfig.velocity_min = 1.0f;
    sNPCEnforcerFallingSpawnDirtConfig.velocity_max = 2.0f;
    sNPCEnforcerFallingSpawnDirtConfig.gravity = 0.0f;
    sNPCEnforcerFallingSpawnDirtConfig.start_velocity.assign(0.0f, 25.0f, 0.0f);

    sNPCEnforcerFallingSpawnRocksConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCEnforcerFallingSpawnRocksConfig.emit_rate = 30.0f;
    sNPCEnforcerFallingSpawnRocksConfig.fade_start = 0.0f;
    sNPCEnforcerFallingSpawnRocksConfig.glow = 1.0f;
    sNPCEnforcerFallingSpawnRocksConfig.max_life = 1.0f;
    sNPCEnforcerFallingSpawnRocksConfig.min_life = 1.0f;
    sNPCEnforcerFallingSpawnRocksConfig.max_size = 1.5f;
    sNPCEnforcerFallingSpawnRocksConfig.min_size = 1.0f;
    sNPCEnforcerFallingSpawnRocksConfig.size_delta = 0.0f;
    sNPCEnforcerFallingSpawnRocksConfig.slow = 0.0f;
    sNPCEnforcerFallingSpawnRocksConfig.velocity_min = 0.0f;
    sNPCEnforcerFallingSpawnRocksConfig.velocity_max = 2.0f;
    sNPCEnforcerFallingSpawnRocksConfig.gravity = 15.0f;
    sNPCEnforcerFallingSpawnRocksConfig.start_velocity.assign(0.0f, 7.0f, 0.0f);

    sNPCEnforcerFallingSpawnDustRingConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCEnforcerFallingSpawnDustRingConfig.emit_rate = 300.0f;
    sNPCEnforcerFallingSpawnDustRingConfig.fade_start = 0.5f;
    sNPCEnforcerFallingSpawnDustRingConfig.glow = 0.6f;
    sNPCEnforcerFallingSpawnDustRingConfig.max_life = 0.7f;
    sNPCEnforcerFallingSpawnDustRingConfig.min_life = 0.7f;
    sNPCEnforcerFallingSpawnDustRingConfig.max_size = 1.0f;
    sNPCEnforcerFallingSpawnDustRingConfig.min_size = 0.5f;
    sNPCEnforcerFallingSpawnDustRingConfig.size_delta = 1.5f;
    sNPCEnforcerFallingSpawnDustRingConfig.slow = 10.0f;
    sNPCEnforcerFallingSpawnDustRingConfig.velocity_min = 8.0f;
    sNPCEnforcerFallingSpawnDustRingConfig.velocity_max = 10.0f;
    sNPCEnforcerFallingSpawnDustRingConfig.gravity = 0.0f;
    sNPCEnforcerFallingSpawnDustRingConfig.start_velocity.assign(0.0f, 0.0f, 0.0f);
    sNPCEnforcerFallingSpawnDustRingConfig.velocity_dir_scale.assign(1.0f, 0.0f, 1.0f);
}

void zNPCEnforcerFallingSpawn::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState(xStrHash("FA_T_Fall01"), 0.0f, NULL);
    owner->SetRandomAnimSpeed(0.8f, 1.2f);
    dirtEmitRemaining = 0.0f;
    dustRingEmitRemaining = 0.0f;
    rocksEmitRemaining = 0.0f;
}

void zNPCEnforcerFallingSpawn::exitBehavior()
{
    owner->ExitingSpawnState();
}

void zNPCEnforcerFallingSpawn::updateBehavior(F32 dt)
{
    if (owner->model->Anim->Single->Time < 0.8f &&
        owner->model->Anim->Single->Time + dt * owner->model->Anim->Single->CurrentSpeed < 0.8f) {
        owner->StartRumble(ezNPCRT_Medium, NULL);
    }

    if (owner->model->Anim->Single->Time < 0.8f &&
        owner->model->Anim->Single->Time + dt * owner->model->Anim->Single->CurrentSpeed > 0.8f) {
        owner->StartRumble(ezNPCRT_Medium, NULL);
        ((zNPCMelee*)owner)->EmitShockwaveDecal(*(xVec3*)xEntGetPos(owner));
    }

    if (owner->model->Anim->Single->Time < 1.0f &&
        owner->model->Anim->Single->Time + dt * owner->model->Anim->Single->CurrentSpeed > 0.8f) {
        zFX::zNPCDrillMovementDust::emit(*xEntGetPos(owner), *xEntGetUpDirection(owner), dustRingEmitRemaining, g_O3,
                                         dt, &sNPCEnforcerFallingSpawnDustRingConfig, -1);
    }

    if (spawnSurface != 0 && owner->model->Anim->Single->Time < 0.9f) {
        xVec3 pos = *xEntGetPos(owner);
        xVec3 dir = *xEntGetUpDirection(owner);
        dir.negate();

        RwCamera* cam = globals.screen->icam;
        xVec3 normal;
        normal.assign(cam->frustumPlanes[3].plane.normal.x, cam->frustumPlanes[3].plane.normal.y,
                      cam->frustumPlanes[3].plane.normal.z);
        F32 denom = normal.dot(g_Y3);
        pos.AddScale(g_Y3, -(normal.dot(pos) - cam->frustumPlanes[3].plane.distance) / denom);

        F32 emitRate = sNPCEnforcerFallingSpawnDirtConfig.emit_rate;
        if (emitRate > 0.0f) {
            zFX::zNPCDrillMovementDust::emit(pos, dir, dirtEmitRemaining, g_O3, dt, &sNPCEnforcerFallingSpawnDirtConfig, 0);
        }
        sNPCEnforcerFallingSpawnDirtConfig.emit_rate = emitRate;
        zFX::zNPCDrillMovementDust::emit(pos, dir, rocksEmitRemaining, g_O3, dt, &sNPCEnforcerFallingSpawnRocksConfig, 1);
    }
}

zNPCEnforcer::zNPCEnforcer()
{
    nukeBoneHeight = 0.0f;
    fallingSpawnState = NULL;
}

zNPCBlurInstance* zNPCEnforcer::AddDrillBitBlur()
{
    return zNPCBlurFXAddInstance(1, xStrHash("fx_enf_mvmt.dff"), 12, 0.0f, -0.2f, 0.0f);
}

void zNPCEnforcer::init(zNPCInstance* init_inst)
{
    zNPCMelee::init(init_inst);

    lastExhaustPos = get_bone_world_position(10);
    lastEliteExhaustPos = get_bone_world_position(9);
    lastDebrisPos = frame->mat.pos;
    debrisEmitRemaining = 0.0f;
    idleSparkEmitRemaining = 0.0f;
    idleSparkState = -1;

    static const xDecal::curve_node decalCurve[] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } }
    };

    memset(&decalContext, 0, sizeof(decalContext));
    decalResponseCurve.reset(sizeof(xDecal::animix) / sizeof(F32), decalCurve, ARRAY_LENGTH(decalCurve));

    decalContext.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
    decalContext.blend_mode = xDecal::BLEND_MODE_AVERAGE;
    decalContext.uv[0].assign(0.0f, 0.0f);
    decalContext.uv[1].assign(1.0f, 1.0f);
    if (zNPCLevelSpecificIsIceLevel()) {
        decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_crater_decal_icy"));
    }
    if (zNPCLevelSpecificIsMetalLevel()) {
        decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_crater_decal_metal"));
    }
    if (zNPCLevelSpecificIsDirtLevel()) {
        decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_crater_decal"));
    }
    decalContext.curve = &decalResponseCurve;
    decalContext.life = 5.0f;
    decalContext.max_dist = 3.0f;
    decalContext.size.assign(1.0f, 1.0f);

    if (GetNPCType() == eNPCType_Enforcer && GetVariant() == 1) {
        exhaustStart.x = -0.8f;
        exhaustStart.y = -1.4f;
        exhaustStart.z = -0.3f;
        exhaustEnd.x = -3.0f;
        exhaustEnd.y = -3.0f;
        exhaustEnd.z = 0.0f;
        eliteExhaustStart.x = -0.8f;
        eliteExhaustStart.y = -0.1f;
        eliteExhaustStart.z = -1.4f;
        eliteExhaustEnd.x = -3.0f;
        eliteExhaustEnd.y = 0.0f;
        eliteExhaustEnd.z = -3.0f;

        zNPCEnforcerShockWave.maxTime = 0.3f;
        zNPCEnforcerShockWave.maxScale.assign(3.0f, 3.0f, 3.0f);
        if (zNPCLevelSpecificIsIceLevel()) {
            zNPCEnforcerShockWave.modelFile = xModelFindAtomic(xStrHash("fx_molebot_slam_shock_icy"));
        }
        if (zNPCLevelSpecificIsMetalLevel()) {
            zNPCEnforcerShockWave.modelFile = xModelFindAtomic(xStrHash("fx_molebot_slam_shock"));
        }
        if (zNPCLevelSpecificIsDirtLevel()) {
            zNPCEnforcerShockWave.modelFile = xModelFindAtomic(xStrHash("fx_molebot_slam_shock"));
        }
        zNPCEnforcerShockWave.surface = (xSurface*)xSTFindAsset(xStrHash("TEMP_SHOCKWAVE_SURF"));
    }

    if (GetVariant() == 0) {
        exhaustStart.y = 0.55f;
        exhaustStart.z = 0.0f;
        exhaustStart.x = -1.15f;
        exhaustEnd.y = 0.0f;
        exhaustEnd.z = 0.0f;
        exhaustEnd.x = -2.0f;

        blurInstance = zNPCBlurFXAddInstance(0, xStrHash("enforcer_blur_saw.dff"), 8, 0.3f, 0.227f, 0.0f);
        blurInstance->next = zNPCBlurFXAddInstance(0, xStrHash("enforcer_blur_saw.dff"), 8, 0.3f, -0.227f, 0.0f);
        blurInstance->next->next = AddDrillBitBlur();

        static const xDecal::curve_node scarDecalCurve[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f } },
            { 0.05f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
            { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
            { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } }
        };

        memset(&scarDecalContext, 0, sizeof(scarDecalContext));
        // BUG: decalCurve's length, not scarDecalCurve's
        scarDecalResponseCurve.reset(sizeof(xDecal::animix) / sizeof(F32), scarDecalCurve, ARRAY_LENGTH(decalCurve));

        scarDecalContext.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
        scarDecalContext.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        scarDecalContext.uv[0].assign(0.0f, 0.0f);
        scarDecalContext.uv[1].assign(1.0f, 1.0f);
        if (zNPCLevelSpecificIsIceLevel()) {
            scarDecalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_scar_icy"));
        }
        if (zNPCLevelSpecificIsMetalLevel()) {
            scarDecalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_scar_metal"));
        }
        if (zNPCLevelSpecificIsDirtLevel()) {
            scarDecalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_scar"));
        }
        // BUG: decalResponseCurve, not scarDecalResponseCurve
        scarDecalContext.curve = &decalResponseCurve;
        scarDecalContext.life = 5.0f;
        scarDecalContext.max_dist = 3.0f;
        scarDecalContext.size.assign(2.0f, 2.0f);
    } else {
        blurInstance = AddDrillBitBlur();
    }

    exhaustEmitRemaining = 0.0f;
    eliteExhaustEmitRemaining = 0.0f;
    dirtEmitRemaining = 0.0f;

    xVec3 pos = get_bone_world_position_offset(10, exhaustStart);
    lastExhaustPos = pos;

    zCombatAttack* attacks;
    S16 numAttacks;
    if (GetVariant() == 0) {
        attacks = sEnforcerCombatAttackBasic;
        numAttacks = ARRAY_LENGTH(sEnforcerCombatAttackBasic);
        zNPCSpinBoneSetup(&spinBone, 0.0f, 0.0f, 80.0f, 80.0f, 80.0f, 80.0f, 0.0f, 0.0f);
    } else {
        attacks = sEnforcerCombatAttackElite;
        numAttacks = ARRAY_LENGTH(sEnforcerCombatAttackElite);
    }

    for (S16 i = 0; i < numAttacks; i++) {
        xAnimTableGetStateID(model->Anim->Table, attacks[i].state)->UserFlags |= 0x4000000;
    }

    sNPCEnforcerMovementDirtConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCEnforcerMovementDirtConfig.emit_rate = 50.0f;
    sNPCEnforcerMovementDirtConfig.fade_start = 0.4f;
    sNPCEnforcerMovementDirtConfig.glow = 0.5f;
    sNPCEnforcerMovementDirtConfig.max_life = 0.4f;
    sNPCEnforcerMovementDirtConfig.min_life = 0.4f;
    sNPCEnforcerMovementDirtConfig.max_size = 1.0f;
    sNPCEnforcerMovementDirtConfig.min_size = 0.5f;
    sNPCEnforcerMovementDirtConfig.size_delta = 5.5f;
    sNPCEnforcerMovementDirtConfig.slow = 20.0f;
    sNPCEnforcerMovementDirtConfig.velocity_min = 2.0f;
    sNPCEnforcerMovementDirtConfig.velocity_max = 3.0f;
    sNPCEnforcerMovementDirtConfig.gravity = 15.0f;
    sNPCEnforcerMovementDirtConfig.start_velocity.assign(0.0f, 1.0f, 0.0f);

    sNPCEnforcerExhaustConfig = zFX::light_dust::default_config;
    sNPCEnforcerExhaustConfig.emit_rate = 60.0f;
    sNPCEnforcerExhaustConfig.fade_start = 0.8f;
    sNPCEnforcerExhaustConfig.glow = 0.9f;
    sNPCEnforcerExhaustConfig.max_life = 0.7f;
    sNPCEnforcerExhaustConfig.min_life = 0.5f;
    sNPCEnforcerExhaustConfig.max_size = 0.25f;
    sNPCEnforcerExhaustConfig.min_size = 0.25f;
    sNPCEnforcerExhaustConfig.size_delta = 1.2f;
    sNPCEnforcerExhaustConfig.slow = 5.0f;
    sNPCEnforcerExhaustConfig.velocity_min = 1.0f;
    sNPCEnforcerExhaustConfig.velocity_max = 1.0f;
    sNPCEnforcerExhaustConfig.r = 128;
    sNPCEnforcerExhaustConfig.g = 128;
    sNPCEnforcerExhaustConfig.b = 128;

    sNPCEnforcerElitePlumeDirtConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCEnforcerElitePlumeDirtConfig.emit_rate = 10.0f;
    sNPCEnforcerElitePlumeDirtConfig.fade_start = 0.2f;
    sNPCEnforcerElitePlumeDirtConfig.glow = 0.4f;
    sNPCEnforcerElitePlumeDirtConfig.max_life = 0.8f;
    sNPCEnforcerElitePlumeDirtConfig.min_life = 0.4f;
    sNPCEnforcerElitePlumeDirtConfig.max_size = 0.2f;
    sNPCEnforcerElitePlumeDirtConfig.min_size = 0.1f;
    sNPCEnforcerElitePlumeDirtConfig.size_delta = 2.0f;
    sNPCEnforcerElitePlumeDirtConfig.slow = 20.0f;
    sNPCEnforcerElitePlumeDirtConfig.velocity_min = 2.0f;
    sNPCEnforcerElitePlumeDirtConfig.velocity_max = 10.0f;
    sNPCEnforcerElitePlumeDirtConfig.velocity_dir_scale.assign(0.2f, 1.0f, 0.2f);
    sNPCEnforcerElitePlumeDirtConfig.start_velocity.assign(0.0f, 2.0f, 0.0f);

    sNPCEnforcerBladeSparks.SetDefaults();
    sNPCEnforcerBladeSparks.num_sparks = 5;
    sNPCEnforcerBladeSparks.period = 0.3f;
}

void zNPCEnforcer::reset()
{
    zNPCMelee::reset();
    lastDebrisPos = frame->mat.pos;
    debrisEmitRemaining = 0.0f;
    lastExhaustPos = get_bone_world_position(10);
    lastEliteExhaustPos = get_bone_world_position(9);
}

static xHierarchyBoundInitData sNPCEnforcerCharacterBounds[] = {
    { 2, 1.2f, zHT_FRONT },
    { 11, 1.0f, zHT_FRONT },
    { 4, 0.5f, zHT_RIGHT },
    { 5, 0.5f, zHT_RIGHT },
    { 6, 0.5f, zHT_RIGHT },
    { 7, 0.5f, zHT_RIGHT },
    { 8, 0.7f, zHT_RIGHT },
    { 10, 0.9f, zHT_BACK },
    { 9, 0.9f, zHT_BACK },
    { -2, 0.0f, 0 },
};

static zNPCCombatInitData sEnforcerCombatInitDataBasic = {
    sNPCEnforcerCharacterBounds, 1.3f, sEnforcerCombatAttackBasic, ARRAY_LENGTH(sEnforcerCombatAttackBasic)
};
static zNPCCombatInitData sEnforcerCombatInitDataElite = {
    sNPCEnforcerCharacterBounds, 1.3f, sEnforcerCombatAttackElite, ARRAY_LENGTH(sEnforcerCombatAttackElite)
};

static void SetUpCombatAttacks()
{
    sEnforcerCombatAttackBasic[0].state = xStrHash("RA_T_AttackCharge");
    sEnforcerCombatAttackBasic[0].attackStart = 0.0f;
    sEnforcerCombatAttackBasic[0].attackEnd = 10.0f;
    sEnforcerCombatAttackBasic[0].attackRadius = 1.2f;
    sEnforcerCombatAttackBasic[0].damage = 20;
    sEnforcerCombatAttackBasic[0].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackBasic[0].velocityAway = 8.0f;
    sEnforcerCombatAttackBasic[0].hitBones[0].bone = 8;
    sEnforcerCombatAttackBasic[0].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackBasic[1].state = xStrHash("NT_S_Notice");
    sEnforcerCombatAttackBasic[1].attackStart = 0.0f;
    sEnforcerCombatAttackBasic[1].attackEnd = 10.0f;
    sEnforcerCombatAttackBasic[1].attackRadius = 1.2f;
    sEnforcerCombatAttackBasic[1].damage = 20;
    sEnforcerCombatAttackBasic[1].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackBasic[1].velocityAway = 8.0f;
    sEnforcerCombatAttackBasic[1].hitBones[0].bone = 8;
    sEnforcerCombatAttackBasic[1].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackBasic[2].state = xStrHash("CS_L_Run01");
    sEnforcerCombatAttackBasic[2].attackStart = 0.0f;
    sEnforcerCombatAttackBasic[2].attackEnd = 10.0f;
    sEnforcerCombatAttackBasic[2].attackRadius = 1.2f;
    sEnforcerCombatAttackBasic[2].damage = 20;
    sEnforcerCombatAttackBasic[2].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackBasic[2].velocityAway = 8.0f;
    sEnforcerCombatAttackBasic[2].hitBones[0].bone = 8;
    sEnforcerCombatAttackBasic[2].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackBasic[3].state = xStrHash("SA_L_Walk01");
    sEnforcerCombatAttackBasic[3].attackStart = 0.0f;
    sEnforcerCombatAttackBasic[3].attackEnd = 10.0f;
    sEnforcerCombatAttackBasic[3].attackRadius = 1.2f;
    sEnforcerCombatAttackBasic[3].damage = 20;
    sEnforcerCombatAttackBasic[3].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackBasic[3].velocityAway = 8.0f;
    sEnforcerCombatAttackBasic[3].hitBones[0].bone = 8;
    sEnforcerCombatAttackBasic[3].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackBasic[4].state = xStrHash("SA_L_ShuffleL");
    sEnforcerCombatAttackBasic[4].attackStart = 0.0f;
    sEnforcerCombatAttackBasic[4].attackEnd = 10.0f;
    sEnforcerCombatAttackBasic[4].attackRadius = 1.2f;
    sEnforcerCombatAttackBasic[4].damage = 20;
    sEnforcerCombatAttackBasic[4].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackBasic[4].velocityAway = 8.0f;
    sEnforcerCombatAttackBasic[4].hitBones[0].bone = 8;
    sEnforcerCombatAttackBasic[4].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackBasic[5].state = xStrHash("SA_L_ShuffleR");
    sEnforcerCombatAttackBasic[5].attackStart = 0.0f;
    sEnforcerCombatAttackBasic[5].attackEnd = 10.0f;
    sEnforcerCombatAttackBasic[5].attackRadius = 1.2f;
    sEnforcerCombatAttackBasic[5].damage = 20;
    sEnforcerCombatAttackBasic[5].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackBasic[5].velocityAway = 8.0f;
    sEnforcerCombatAttackBasic[5].hitBones[0].bone = 8;
    sEnforcerCombatAttackBasic[5].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackBasic[6].state = xStrHash("SA_L_ShuffleB");
    sEnforcerCombatAttackBasic[6].attackStart = 1.5f;
    sEnforcerCombatAttackBasic[6].attackEnd = 10.0f;
    sEnforcerCombatAttackBasic[6].attackRadius = 1.2f;
    sEnforcerCombatAttackBasic[6].damage = 20;
    sEnforcerCombatAttackBasic[6].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackBasic[6].velocityAway = 8.0f;
    sEnforcerCombatAttackBasic[6].hitBones[0].bone = 8;
    sEnforcerCombatAttackBasic[6].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackBasic[7].state = xStrHash("SA_L_Taunt1");
    sEnforcerCombatAttackBasic[7].attackStart = 0.0f;
    sEnforcerCombatAttackBasic[7].attackEnd = 10.0f;
    sEnforcerCombatAttackBasic[7].attackRadius = 1.2f;
    sEnforcerCombatAttackBasic[7].damage = 20;
    sEnforcerCombatAttackBasic[7].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackBasic[7].velocityAway = 8.0f;
    sEnforcerCombatAttackBasic[7].hitBones[0].bone = 8;
    sEnforcerCombatAttackBasic[7].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackBasic[8].state = xStrHash("SA_L_Taunt2");
    sEnforcerCombatAttackBasic[8].attackStart = 0.0f;
    sEnforcerCombatAttackBasic[8].attackEnd = 10.0f;
    sEnforcerCombatAttackBasic[8].attackRadius = 1.2f;
    sEnforcerCombatAttackBasic[8].damage = 20;
    sEnforcerCombatAttackBasic[8].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackBasic[8].velocityAway = 8.0f;
    sEnforcerCombatAttackBasic[8].hitBones[0].bone = 8;
    sEnforcerCombatAttackBasic[8].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackBasic[9].state = xStrHash("TH_T_Thaw");
    sEnforcerCombatAttackBasic[9].attackStart = 0.0f;
    sEnforcerCombatAttackBasic[9].attackEnd = 10.0f;
    sEnforcerCombatAttackBasic[9].attackRadius = 1.2f;
    sEnforcerCombatAttackBasic[9].damage = 20;
    sEnforcerCombatAttackBasic[9].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackBasic[9].velocityAway = 8.0f;
    sEnforcerCombatAttackBasic[9].hitBones[0].bone = 8;
    sEnforcerCombatAttackBasic[9].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[0].state = xStrHash("RA_T_AttackSwing");
    sEnforcerCombatAttackElite[0].attackStart = 0.0f;
    sEnforcerCombatAttackElite[0].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[0].attackRadius = 1.5f;
    sEnforcerCombatAttackElite[0].damage = 30;
    sEnforcerCombatAttackElite[0].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[0].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[0].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[0].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[1].state = xStrHash("RA_T_AttackMulti");
    sEnforcerCombatAttackElite[1].attackStart = 0.0f;
    sEnforcerCombatAttackElite[1].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[1].attackRadius = 1.5f;
    sEnforcerCombatAttackElite[1].damage = 25;
    sEnforcerCombatAttackElite[1].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[1].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[1].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[1].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[2].state = xStrHash("NT_S_Notice");
    sEnforcerCombatAttackElite[2].attackStart = 0.0f;
    sEnforcerCombatAttackElite[2].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[2].attackRadius = 1.2f;
    sEnforcerCombatAttackElite[2].damage = 25;
    sEnforcerCombatAttackElite[2].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[2].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[2].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[2].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[3].state = xStrHash("CS_L_Run01");
    sEnforcerCombatAttackElite[3].attackStart = 0.0f;
    sEnforcerCombatAttackElite[3].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[3].attackRadius = 1.2f;
    sEnforcerCombatAttackElite[3].damage = 25;
    sEnforcerCombatAttackElite[3].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[3].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[3].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[3].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[4].state = xStrHash("SA_L_Walk01");
    sEnforcerCombatAttackElite[4].attackStart = 0.0f;
    sEnforcerCombatAttackElite[4].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[4].attackRadius = 1.2f;
    sEnforcerCombatAttackElite[4].damage = 25;
    sEnforcerCombatAttackElite[4].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[4].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[4].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[4].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[5].state = xStrHash("SA_L_ShuffleL");
    sEnforcerCombatAttackElite[5].attackStart = 0.0f;
    sEnforcerCombatAttackElite[5].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[5].attackRadius = 1.2f;
    sEnforcerCombatAttackElite[5].damage = 25;
    sEnforcerCombatAttackElite[5].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[5].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[5].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[5].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[6].state = xStrHash("SA_L_ShuffleR");
    sEnforcerCombatAttackElite[6].attackStart = 0.0f;
    sEnforcerCombatAttackElite[6].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[6].attackRadius = 1.2f;
    sEnforcerCombatAttackElite[6].damage = 25;
    sEnforcerCombatAttackElite[6].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[6].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[6].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[6].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[7].state = xStrHash("SA_L_ShuffleB");
    sEnforcerCombatAttackElite[7].attackStart = 0.0f;
    sEnforcerCombatAttackElite[7].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[7].attackRadius = 1.2f;
    sEnforcerCombatAttackElite[7].damage = 25;
    sEnforcerCombatAttackElite[7].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[7].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[7].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[7].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[8].state = xStrHash("SA_L_Taunt1");
    sEnforcerCombatAttackElite[8].attackStart = 0.0f;
    sEnforcerCombatAttackElite[8].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[8].attackRadius = 1.2f;
    sEnforcerCombatAttackElite[8].damage = 25;
    sEnforcerCombatAttackElite[8].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[8].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[8].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[8].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[9].state = xStrHash("SA_L_Taunt2");
    sEnforcerCombatAttackElite[9].attackStart = 0.0f;
    sEnforcerCombatAttackElite[9].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[9].attackRadius = 1.2f;
    sEnforcerCombatAttackElite[9].damage = 25;
    sEnforcerCombatAttackElite[9].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[9].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[9].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[9].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sEnforcerCombatAttackElite[10].state = xStrHash("TH_T_Thaw");
    sEnforcerCombatAttackElite[10].attackStart = 0.0f;
    sEnforcerCombatAttackElite[10].attackEnd = 10.0f;
    sEnforcerCombatAttackElite[10].attackRadius = 1.2f;
    sEnforcerCombatAttackElite[10].damage = 25;
    sEnforcerCombatAttackElite[10].source = zHS_ENEMY_FLYBACK;
    sEnforcerCombatAttackElite[10].velocityAway = 8.0f;
    sEnforcerCombatAttackElite[10].hitBones[0].bone = 8;
    sEnforcerCombatAttackElite[10].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
}

zNPCCombatInitData* zNPCEnforcer::GetCombatData()
{
    U32 variant = GetVariant();
    if (variant == 0) {
        return &sEnforcerCombatInitDataBasic;
    } else if (variant == 1) {
        return &sEnforcerCombatInitDataElite;
    }
    return &sEnforcerCombatInitDataBasic;
}

void zNPCEnforcer::create_anim_table(xAnimTable* table)
{
    zNPCMelee::create_anim_table(table);
    zNPCEnforcerMeleeAttack::create_anim_table(table);
    zNPCEnforcerFallingSpawn::create_anim_table(table);
}

void zNPCEnforcer::BuildStateMachine()
{
    zNPC_ADD_BEHAVIOR(meleeAttackState, zNPCEnforcerMeleeAttack);
    zNPC_ADD_BEHAVIOR(fallingSpawnState, zNPCEnforcerFallingSpawn);

    zNPCMelee::BuildStateMachine();

    fallingSpawnState->addTest(shuffleAndTauntState, zNPCEnforcer_FallingSpawnToShuffleAndTauntTest,
                               "zNPCEnforcer_FallingSpawnToShuffleAndTauntTest", 0.0f);
}

F32 zNPCEnforcer::GetShuffleAndTauntWaitTime()
{
    return xrand_RandomFloatRange(1.0f, 2.0f);
}

void zNPCEnforcer::InitCombatAttacks()
{
    SetUpCombatAttacks();

    ResetHitReactionTable(NPC_TYPE_ENFORCER, zHR_FlyBack, zHR_Smash);
    ResetHitReactionTable(NPC_TYPE_ENFORCER, zHR_Damage, zHR_Smash);
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_INCREDISLAM_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_INCREDISLAM_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_INCREDISLAM_LEVEL3] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL3] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL1] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL3] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_LEDGE_UP] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_NUKE_MRI] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_NUKE_FRO] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Normal][zHS_THROW] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_LEDGE_UP] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL1] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL2] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL3] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_NUKE_MRI] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_NUKE_FRO] = zHR_Smash;
    hitReactionTable[NPC_TYPE_ENFORCER][zHRS_Frozen][zHS_THROW] = zHR_Smash;
}

bool zNPCEnforcer::SetupFallingSpawn(S32 surface, xBase* from, xBase* to, U32 to_event, const F32* to_param,
                                     xBase* to_param_widget, U32 to_param_widget_id)
{
    if (!inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id)) {
        return true;
    }

    activate();
    xEntShow(this);
    fallingSpawnState->SetSpawnSurface(surface);
    manager.setBehavior(fallingSpawnState);
    ForceAnimSystemUpdate();
    return true;
}

bool zNPCEnforcer::systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                               U32 to_param_widget_id)
{
    switch (to_event) {
    case eEventNPCEnterFallingNoFX:
        return SetupFallingSpawn(0, from, to, to_event, to_param, to_param_widget, to_param_widget_id);
    case eEventNPCEnterFallingDirtSpawn:
        return SetupFallingSpawn(2, from, to, to_event, to_param, to_param_widget, to_param_widget_id);
    case eEventNPCEnterFallingIceSpawn:
        return SetupFallingSpawn(1, from, to, to_event, to_param, to_param_widget, to_param_widget_id);
    }
    return zNPCMelee::systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
}

void zNPCEnforcer::SetVariantFlags()
{
    U32 variant = GetVariant();
    canBlock = canDodge = canJump = false;
}

static const U32 sEnforcerSparkBones[NUM_MELEE_SPARK_BONES] = { 3, 4, 5, 6, 9, 2, 10, 3, 4, 5, 6 };

const U32* zNPCEnforcer::SparksGetBones()
{
    return sEnforcerSparkBones;
}

void zNPCEnforcer::BehaviorUpdate(F32 dt)
{
    zNPCMelee::BehaviorUpdate(dt);
    if (GetVariant() == 0) {
        zNPCSpinBoneUpdate(&spinBone, this, dt);
    }
}

void zNPCEnforcer::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    zNPCSpinBoneBeforeAnimMatrices(&spinBone, 8, quat, &xVec3::m_UnitAxisY);
    zNPCCommon::before_anim_matrices(play, quat, tran, boneCount);
}

U32 zNPCEnforcer::GetNPCIceType()
{
    return 2;
}

static bool sAtTimeInAnim(F32 t, F32 time, F32 dt)
{
    return time <= t && time + dt >= t;
}

static void sEmitBladeMovementSparks(zNPCCommon* npc, F32 dt)
{
    xMat4x3 mat;
    xMat4x3Mul(&mat, (xMat4x3*)&npc->model->Mat[9], (xMat4x3*)npc->model->Mat);

    xVec3 dir;
    dir.Add(*xEntGetUpDirection(npc), *xEntGetFacingDirection(npc));
    dir.normalize();

    zSparkEmitter::EmitSparks(sNPCEnforcerBladeSparks, mat.pos, dir, dt, -1, -1, ISND_INVALID_SND_GROUP_HANDLE);
    npc->StartRumble(ezNPCRT_Tiny, &mat.pos);
}

void zNPCEnforcer::NPCFXUpdate(F32 dt)
{
    zNPCCommon::NPCFXUpdate(dt);

    if (manager.getCurrentBehavior()->inAnimState(xStrHash("CS_L_Run01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_ShuffleB"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_ShuffleL"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_ShuffleR"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_Walk01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("RA_T_AttackCharge"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("BU_L_Wait01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("BU_T_Alert01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("NT_S_Notice"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("RA_T_AttackOver"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_Taunt1"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_Taunt2"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("NU_L_Nuke"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("TH_T_Thaw"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("TD_T_Hit01_F"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("TD_T_Hit01_B"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("TD_T_Hit01_R"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("TD_T_Hit01_L"), 0.0f, NULL)) {
        zFX::zNPCDrillMovementDust::emit(*xEntGetPos(this), *xEntGetUpDirection(this), dirtEmitRemaining, g_O3,
                                         globals.update_dt, &sNPCEnforcerMovementDirtConfig, -1);
        zFX::zNPCDrillMovementDust::EmitDebris(this, lastDebrisPos, frame->mat.pos, debrisEmitRemaining, false);
    }

    if (GetVariant() == 0) {
        xVec3 start = get_bone_world_position_offset(10, exhaustStart);
        xVec3 dir = get_bone_world_position_offset(10, exhaustEnd);
        dir.Sub(start);
        sNPCEnforcerExhaustConfig.start_velocity.x = dir.x;
        sNPCEnforcerExhaustConfig.start_velocity.y = 2.0f + dir.y;
        sNPCEnforcerExhaustConfig.start_velocity.z = dir.z;
        zFX::light_dust::emit_line(lastExhaustPos, start, *xEntGetUpDirection(this), exhaustEmitRemaining, g_O3, dt,
                                   &sNPCEnforcerExhaustConfig);
        lastExhaustPos = start;

        if (manager.getCurrentBehavior()->inAnimState(xStrHash("BU_L_Wait01"), 0.0f, NULL) &&
            model->Anim->Single->Time > 0.25f && model->Anim->Single->Time < 0.95f) {
            xMat4x3 mat;
            xMat4x3Mul(&mat, (xMat4x3*)&model->Mat[9], (xMat4x3*)model->Mat);
            if (idleSparkState == -1) {
                lastIdleSparkPos = mat.pos;
                idleSparkState = 0;
            }
            while (idleSparkEmitRemaining > 0.03333f) {
                zSparkEmitter::EmitSparksLine(sNPCEnforcerBladeSparks, lastIdleSparkPos, mat.pos,
                                              *xEntGetUpDirection(this), idleSparkEmitRemaining,
                                              idleSparkEmitRemaining - 0.03333f, -1, -1, ISND_INVALID_SND_GROUP_HANDLE);
                idleSparkEmitRemaining -= 0.03333f;
            }
            lastIdleSparkPos = mat.pos;
            idleSparkEmitRemaining += dt;
            if (idleSparkState == 0) {
                idleSparkState = 1;
                StartRumble(ezNPCRT_Small, &mat.pos);
            }
        } else if (idleSparkEmitRemaining) {
            idleSparkEmitRemaining = 0.0f;
            idleSparkState = -1;
        }

        if (manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_ShuffleB"), 0.0f, NULL)) {
            if (sAtTimeInAnim(0.25f, model->Anim->Single->Time, dt * model->Anim->Single->CurrentSpeed) ||
                sAtTimeInAnim(0.7f, model->Anim->Single->Time, dt * model->Anim->Single->CurrentSpeed)) {
                sEmitBladeMovementSparks(this, dt);
                EmitScarDecal(8);
            }
        }

        if (manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_ShuffleL"), 0.0f, NULL)) {
            if (sAtTimeInAnim(0.2f, model->Anim->Single->Time, dt * model->Anim->Single->CurrentSpeed) ||
                sAtTimeInAnim(0.75f, model->Anim->Single->Time, dt * model->Anim->Single->CurrentSpeed)) {
                sEmitBladeMovementSparks(this, dt);
                EmitScarDecal(8);
            }
        }

        if (manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_ShuffleR"), 0.0f, NULL)) {
            if (sAtTimeInAnim(0.2f, model->Anim->Single->Time, dt * model->Anim->Single->CurrentSpeed) ||
                sAtTimeInAnim(0.75f, model->Anim->Single->Time, dt * model->Anim->Single->CurrentSpeed)) {
                sEmitBladeMovementSparks(this, dt);
                EmitScarDecal(8);
            }
        }

        if (manager.getCurrentBehavior()->inAnimState(xStrHash("CS_L_Run01"), 0.0f, NULL)) {
            if (sAtTimeInAnim(0.25f, model->Anim->Single->Time, dt * model->Anim->Single->CurrentSpeed) ||
                sAtTimeInAnim(0.7f, model->Anim->Single->Time, dt * model->Anim->Single->CurrentSpeed)) {
                sEmitBladeMovementSparks(this, dt);
                EmitScarDecal(8);
            }
        }
    }

    if (GetVariant() == 1) {
        xVec3 start = get_bone_world_position_offset(10, exhaustStart);
        xVec3 dir = get_bone_world_position_offset(10, exhaustEnd);
        dir.Sub(start);
        sNPCEnforcerExhaustConfig.start_velocity.x = dir.x;
        sNPCEnforcerExhaustConfig.start_velocity.y = 2.0f + dir.y;
        sNPCEnforcerExhaustConfig.start_velocity.z = dir.z;
        zFX::light_dust::emit_line(lastExhaustPos, start, *xEntGetUpDirection(this), exhaustEmitRemaining, g_O3, dt,
                                   &sNPCEnforcerExhaustConfig);
        lastExhaustPos = start;

        xVec3 eliteStart = get_bone_world_position_offset(9, eliteExhaustStart);
        xVec3 eliteDir = get_bone_world_position_offset(9, eliteExhaustEnd);
        eliteDir.Sub(eliteStart);
        sNPCEnforcerExhaustConfig.start_velocity.x = eliteDir.x;
        sNPCEnforcerExhaustConfig.start_velocity.y = 2.0f + eliteDir.y;
        sNPCEnforcerExhaustConfig.start_velocity.z = eliteDir.z;
        zFX::light_dust::emit_line(lastEliteExhaustPos, eliteStart, *xEntGetUpDirection(this),
                                   eliteExhaustEmitRemaining, g_O3, dt, &sNPCEnforcerExhaustConfig);
        lastEliteExhaustPos = eliteStart;
    }

    lastDebrisPos = frame->mat.pos;
}

void zNPCEnforcer::GetNukeBoneOffset(xVec3* offset)
{
    if (manager.getCurrentBehavior() == carryState) {
        nukeBoneHeight -= 1.0f / 3.0f;
        if (nukeBoneHeight < 2.0f) {
            nukeBoneHeight = 2.0f;
        }
    } else {
        nukeBoneHeight += 1.0f / 3.0f;
        if (nukeBoneHeight > 5.8f) {
            nukeBoneHeight = 5.8f;
        }
    }
    offset->assign(0.0f, nukeBoneHeight, 0.0f);
}

void zNPCEnforcer::UpdateBlurs(F32 dt)
{
    zNPCBlurFXUpdate(this, gEnforcerBladeBlurDriver, dt);
}

U32 zNPCEnforcer::GetInterestingIdleAnimID(U32 index)
{
    switch (index) {
    case 0:
        return xStrHash("BU_T_Alert01");
    case 1:
        if (GetVariant() == 0) {
            return xStrHash("SA_L_Taunt1");
        }
        if (GetVariant() == 1) {
            return xStrHash("RA_T_AttackMulti");
        }
        break;
    }
    return 0;
}

U32 zNPCEnforcer::GetInterestingMovementAnimID(U32 index)
{
    switch (index) {
    case 0:
        return xStrHash("SA_L_Walk01");
    case 1:
        return xStrHash("SA_L_Walk01");
    }
    return 0;
}

F32 zNPCEnforcer::GetInterestingIdleAnimTime(U32 index)
{
    switch (index) {
    case 0:
        return 5.0f;
    case 1:
        return 0.0f;
    }
    return 0.0f;
}

void zNPCEnforcer::InterestingIdleFX(U32 index)
{
    switch (index) {
    case 0:
        return;
    case 1:
        return;
    }
}

void zNPCEnforcer::EmitScarDecal(U32 bone)
{
    if (scarDecalContext.texture) {
        xMat4x3 mat;
        xMat4x3Mul(&mat, (xMat4x3*)&model->Mat[bone + 1], (xMat4x3*)model->Mat);
        mat.up = frame->mat.at;
        mat.right = frame->mat.right;
        mat.at.assign(0.0f, -1.0f, 0.0f);
        xDecal::emit(scarDecalContext, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    }
}

xSndGroupHandle zNPCEnforcer::GetOneLinerSoundHandle(ezNPCOneLinerType type)
{
    if (GetVariant() == 0) {
        U32 sounds[ezOLT_Total] = {
            HASH_EN_OneLiner_Noticing, HASH_EN_OneLiner_Attacking, HASH_EN_OneLiner_Retreating,
            HASH_EN_OneLiner_TakingDamage, HASH_EN_OneLiner_PickedUp, HASH_EN_OneLiner_Frozen,
            HASH_EN_OneLiner_Defeated, HASH_EN_OneLiner_Blocking, 0
        };
        if (sounds[type]) {
            return xSndMgrGetSoundGroup(sounds[type]);
        }
    } else {
        U32 sounds[ezOLT_Total] = {
            HASH_ENE_OneLiner_Noticing, HASH_ENE_OneLiner_Attacking, HASH_ENE_OneLiner_Retreating,
            HASH_ENE_OneLiner_TakingDamage, HASH_ENE_OneLiner_PickedUp, HASH_ENE_OneLiner_Frozen,
            HASH_ENE_OneLiner_Defeated, HASH_ENE_OneLiner_Blocking, 0
        };
        if (sounds[type]) {
            return xSndMgrGetSoundGroup(sounds[type]);
        }
    }
    return ISND_INVALID_SND_GROUP_HANDLE;
}

void zNPCEnforcer::cinfxSmokeUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
    }
}

void zNPCEnforcer::cinfxSmokeAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32, U32, U32&)
{
    static F32 cinfxEmitRemaining = 0.0f;

    const xMat4x3* bone_mat = (const xMat4x3*)&animMat[fxrec->index.idx_bone + 1];
    const xMat4x3* root_mat = (const xMat4x3*)animMat;

    xMat4x3 mat;
    if (fxrec->index.idx_bone == 0) {
        mat = *root_mat;
    } else {
        xMat4x3Mul(&mat, bone_mat, root_mat);
    }

    xVec3 pos;
    xMat4x3ToWorld(&pos, &mat, &fxrec->basic.pos_A[0]);
    xVec3 dir;
    xMat4x3ToWorld(&dir, &mat, &fxrec->basic.pos_A[1]);
    dir.Sub(pos);

    sNPCEnforcerExhaustConfig.start_velocity.x = dir.x;
    sNPCEnforcerExhaustConfig.start_velocity.y = 2.0f + dir.y;
    sNPCEnforcerExhaustConfig.start_velocity.z = dir.z;
    zFX::light_dust::emit(pos, root_mat->up, cinfxEmitRemaining, g_O3, 1.0f / 30.0f, &sNPCEnforcerExhaustConfig);
}

void zNPCEnforcer::cinfxSmokeRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCEnforcer::cinfxSmokeAddTweaks(const char*, NCINEntry*)
{
}

static bool cinfxDrillTrailFirstUpdate = true;

void zNPCEnforcer::cinfxDrillTrailUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        cinfxDrillTrailFirstUpdate = true;
    }
}

void zNPCEnforcer::cinfxDrillTrailAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32, U32,
                                          U32&)
{
    static F32 cinfxDirtEmitRemaining = 0.0f;
    static F32 cinfxDebrisEmitRemaining = 0.0f;
    static xVec3 cinfxDebrisLastPos;

    const xMat4x3* bone_mat = (const xMat4x3*)&animMat[fxrec->index.idx_bone + 1];
    const xMat4x3* root_mat = (const xMat4x3*)animMat;

    xMat4x3 mat;
    if (fxrec->index.idx_bone == 0) {
        mat = *root_mat;
    } else {
        xMat4x3Mul(&mat, bone_mat, root_mat);
    }

    xVec3 pos;
    xMat4x3ToWorld(&pos, &mat, &fxrec->basic.pos_A[0]);

    if (cinfxDrillTrailFirstUpdate) {
        cinfxDebrisLastPos = pos;
        cinfxDrillTrailFirstUpdate = false;
    }

    zFX::zNPCDrillMovementDust::emit(pos, root_mat->up, cinfxDirtEmitRemaining, g_O3, 1.0f / 30.0f,
                                     &sNPCEnforcerMovementDirtConfig, -1);
    zFX::zNPCDrillMovementDust::EmitDebris(bone_mat->at, bone_mat->right, bone_mat->up, cinfxDebrisLastPos, pos,
                                           cinfxDebrisEmitRemaining, 0, false);
    cinfxDebrisLastPos = pos;
}

void zNPCEnforcer::cinfxDrillTrailRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCEnforcer::GetStunIconBoneOffset(xVec3* offset)
{
    if (GetVariant() == 0) {
        offset->assign(0.0f, 5.8f, 0.0f);
    } else {
        offset->assign(0.0f, 4.3f, 0.0f);
    }
}

} // namespace zNPC
