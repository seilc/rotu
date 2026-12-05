#include "xCommon.h"
#include "zNPCBomber.h"

#include "xGlobals.h"
#include "xHierarchyBound.h"
#include "xLight.h"
#include "xMath.h"
#include "xModel.h"
#include "xRand.h"
#include "xScrPulseGlare.h"
#include "xstransvc.h"
#include "xString.h"
#include "zCineFXShared.h"
#include "zForceFieldEffect.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zHitParameters.h"
#include "zMeshPosition.h"
#include "zNPCBlurFX.h"
#include "zNPCCombat.h"
#include "zNPCDrillMovementDust.h"
#include "zNPCFireball.h"
#include "zNPCLevelSpecific.h"
#include "zNPCMgr.h"
#include "zNPCNavigation.h"
#include "zPlayer.h"
#include "zTurretSmoke.h"

#define NUM_LASER_OFFSETS 4

namespace {

struct BomberParams
{
    xVec3 laserOffsets[NUM_LASER_OFFSETS];
    xVec3 lightTagOffset;
    F32 chaseStartDelay;
    F32 lightBlinkTime;
    F32 runawayMinDist;
    F32 runawayMaxDist;
    F32 runawayMinAngle;
    F32 runawayMaxAngle;
    F32 attackPauseTime;
    F32 laserFireInterval;
    F32 glareSize;
    F32 glareLifetime;
    U32 glareTextureID;
    RwRaster* glareRaster;

    void SetupAssets()
    {
        if (!glareRaster) {
            RwTexture* texture = (RwTexture*)xSTFindAsset(glareTextureID, NULL);
            if (texture) {
                glareRaster = texture->raster;
            } else {
                glareRaster = NULL;
            }
        }
    }

    void ClearAssets()
    {
        glareRaster = NULL;
    }
};

BomberParams bomberParams[] = {
    {
        { { 0.86f, 0.67f, 0.0f }, { 0.8f, 1.37f, 0.0f }, { 0.7f, 2.22f, 0.0f }, { 0.58f, 2.7f, 0.0f } },
        { 0.0f, 2.548f, 0.44f },
        4.0f,
        0.5f,
        3.0f,
        5.0f,
        DEG2RAD(30.0f),
        DEG2RAD(45.0f),
        1.5f,
        0.02f,
        0.3f,
        0.05f,
        HASH_fx_excav_muzzle,
        NULL,
    },
    {
        { { 0.86f, 0.67f, 0.0f }, { 0.8f, 1.37f, 0.0f }, { 0.7f, 2.22f, 0.0f }, { 0.58f, 2.7f, 0.0f } },
        { 0.0f, 2.548f, 0.44f },
        4.0f,
        0.5f,
        6.0f,
        8.0f,
        DEG2RAD(15.0f),
        DEG2RAD(30.0f),
        0.0f,
        0.02f,
        0.3f,
        0.05f,
        HASH_fx_excav_muzzle,
        NULL,
    },
};

const xVec3 SMOKE_DIR = { 0.0f, 1.0f, 0.0f };
const xVec3 SMOKE_BONE_OFFSET = { 0.0f, 0.5f, 0.0f };
const xFColor LIGHT_COLOR = { 1.0f, 0.0f, 0.0f, 1.0f };

xHierarchyBoundInitData sNPCBomberCharacterBounds[] = {
    { 3, 1.5f, zHT_FRONT },
    { -2, 0.0f, 0 },
};

xHierarchyBoundInitData sNPCBomberEliteCharacterBounds[] = {
    { 3, 2.0f, zHT_FRONT },
    { -2, 0.0f, 0 },
};

zNPCCombatInitData bomberCombatInitData = { sNPCBomberCharacterBounds, 1.3f, NULL, 0 };
zNPCCombatInitData bomberEliteCombatInitData = { sNPCBomberEliteCharacterBounds, 1.3f, NULL, 0 };

bool WhenDone(xEnt*, behavior* current, behavior*)
{
    return current->hasAnimEnded(NULL);
}

} // namespace

namespace zNPC {

class zNPCBomberRunAway : public zNPCMeleeRunaway
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual void SetAsCurrent();
    virtual void SetAsNotCurrent();

    xVec3 GetSmokePos();
    void NewMoveToPoint(bool init);

    bool negateAngle;
    xVec3 moveToPoint;
    U32 smokeHandle;
};

class zNPCBomberChase : public zNPCMeleeChase
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void reset();
    virtual void exitBehavior();
    virtual void SetAsNotCurrent();
    virtual bool TimeExpired();
    virtual void EndUpdate(F32 dt);

    F32 chaseTimer;
    F32 lightTimer;
    xLight* light;
    xModelTag lightTag;
};

class zNPCBomberMeleeAttack : public zNPCMeleeMeleeAttack
{
public:
    static void create_anim_table(xAnimTable* table);

    static U32 anIsTimerUp(xAnimTransition* tran, xAnimSingle* anim, void* data)
    {
        zNPCCommon* npc = (zNPCCommon*)data;
        if (npc->get_current_behavior() == NULL) {
            return 0;
        }
        return ((zNPCBomberMeleeAttack*)npc->get_current_behavior())->IsTimerUp(tran, anim);
    }

    virtual const char* getName() { return "zNPCBomberMeleeAttack"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);

    U32 IsTimerUp(xAnimTransition*, xAnimSingle*);

    F32 pauseTimer;
    F32 angle;
    S32 decalEmitted;
    xDecal::emit_context decalContext;
    xResponseCurve decalResponseCurve;
    F32 clodsEmitRemaining;
};

class zNPCBomberDeath : public zNPCMeleeDeath
{
public:
    virtual void updateBehavior(F32 dt);
};

static zFX::zNPCDrillMovementDust::config sNPCExcavatorMovementDirtConfig;
static zFX::zNPCDrillMovementDust::config sNPCBomberAttackBeginClodsConfig;

static bool zNPCBomber_RunawayToRunawayWaitTest(xEnt* owner, behavior* current, behavior* next)
{
    if (((zNPCBomber*)owner)->RunawayTimerExpired()) {
        return true;
    }
    return zNPCMelee_RunawayToRunawayWaitTest(owner, current, next);
}

void zNPCBomberRunAway::setup()
{
    zNPCMove::setup();
    ((zNPCBomber*)owner)->SetRunawayTimer(0.0f);
}

xVec3 zNPCBomberRunAway::GetSmokePos()
{
    return owner->get_bone_world_position_offset(6, SMOKE_BONE_OFFSET);
}

void zNPCBomberRunAway::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "AW_L_Away01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCBomberRunAway::enterBehavior(const zNPCCommonBehavior* prev_behavior)
{
    static U32 ANIMATION_ID = xStrHash("AW_L_Away01");

    if (!inAnimState(ANIMATION_ID, 0.0f, NULL)) {
        setAnimState(ANIMATION_ID, 0.3f, NULL);
    }

    NewMoveToPoint(true);
    runTimer = xrand_RandomFloatRange(4.0f, 6.0f);
    if (prev_behavior->behaviorFlags & zBEHAVIORFLAG_Attack) {
        ((zNPCBomber*)owner)->SetRunawayTimer(runTimer);
    }
    SetAsCurrent();
    owner->navigation_behavior->reset_stuck();
}

void zNPCBomberRunAway::SetAsCurrent()
{
    zTurretSmokeSystem smoke(GetSmokePos(), SMOKE_DIR);
    smokeHandle = zTurretSmokeSystem::Add(smoke);
}

void zNPCBomberRunAway::SetAsNotCurrent()
{
    zTurretSmokeSystem* smoke = zTurretSmokeSystem::Get(smokeHandle);
    if (smoke) {
        smoke->Stop();
    }
}

void zNPCBomberRunAway::NewMoveToPoint(bool init)
{
    owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);

    xVec3 away, target;
    xVec3* targetPos = owner->perception.GetPriorityTargetPos();
    if (targetPos) {
        target = *targetPos;
    } else {
        xVec3 frozonePos = *xEntGetPos(CURPLAYERS.GetFrozone());
        xVec3 mriPos = *xEntGetPos(CURPLAYERS.GetMrI());
        target.Average(frozonePos, mriPos);
    }

    away.Sub(owner->frame->mat.pos, target);
    if (away.length2() > 0.0f) {
        away.normalize();
    } else {
        away.assign(1.0f, 0.0f, 0.0f);
    }

    xVec3 side;
    side.cross(away, xVec3::m_UnitAxisY);

    zMeshPosition meshPos(owner->navigation_behavior->GetMeshPosition());
    BomberParams* params = &bomberParams[owner->GetVariant()];

    if (init) {
        negateAngle = xrand_RandomChoice(2) != 0;
    } else {
        negateAngle = !negateAngle;
    }

    for (S32 i = 0; i < 10; i++) {
        F32 angle = xrand_RandomFloatRange(params->runawayMinAngle, params->runawayMaxAngle);
        if (negateAngle) {
            angle = -angle;
        }
        moveDir = away;
        moveDir.AddScale(side, itan(angle));
        moveDir.normalize();
        moveToPoint.AddScale(owner->frame->mat.pos, moveDir,
                             xrand_RandomFloatRange(params->runawayMinDist, params->runawayMaxDist));
        if (meshPos.QuickCanMoveToPoint(moveToPoint)) {
            return;
        }
    }

    if (!owner->navigation_behavior->PickRandomPos(owner->frame->mat.pos, params->runawayMinDist,
                                                    params->runawayMaxDist, moveToPoint)) {
        moveToPoint.AddScale(owner->frame->mat.pos, away, params->runawayMinDist);
    }
}

void zNPCBomberRunAway::updateBehavior(F32 dt)
{
    move_to(moveToPoint, dt, false, true, true, xsqr(0.4f));
    if (have_arrived()) {
        NewMoveToPoint(false);
    }

    zTurretSmokeSystem* smoke = zTurretSmokeSystem::Get(smokeHandle);
    if (smoke) {
        smoke->ResetOrientation(GetSmokePos(), SMOKE_DIR);
    }
}

void zNPCBomberRunAway::exitBehavior()
{
    zNPCMeleeRunaway::exitBehavior();
    SetAsNotCurrent();
}

static bool zNPCBomber_ChaseToMeleeAttackTest(xEnt* owner, behavior* current, behavior* next)
{
    if (((zNPCBomberChase*)current)->TimeExpired()) {
        return true;
    }
    if (current->inAnimState(xStrHash("CS_L_Run01"), 0.0f, NULL)) {
        return zNPCMelee_ChaseToMeleeAttackTest(owner, current, next);
    }
    return false;
}

void zNPCBomberChase::setup()
{
    zNPCMeleeChase::setup();
    xModelTagSetup(&lightTag, owner->model, &bomberParams[owner->GetVariant()].lightTagOffset);
    light = NULL;
}

void zNPCBomberChase::create_anim_table(xAnimTable* table)
{
    zNPCMeleeChase::create_anim_table(table);
    xAnimTableNewState(table, "CS_L_Idle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "CS_T_Start01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewTransition(table, "CS_T_Start01", "CS_L_Run01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f, NULL);
}

void zNPCBomberChase::enterBehavior(const zNPCCommonBehavior*)
{
    anim = xStrHash("CS_L_Idle01");
    owner->navigation_behavior->reset_stuck();

    if (!light) {
        light = xLightCreateTemp(true);
    }
    if (light) {
        xLightOn(light, true, 0.0f);
        xLightSetColor(light, LIGHT_COLOR, 0.0f);
        xLightSetRadius(light, 6.0f);
        lightTimer = bomberParams[owner->GetVariant()].lightBlinkTime;
        xLightSetLightCardScale(light, 0.3f);
    }

    chaseTimer = 0.0f;
    animPending = TRUE;
}

void zNPCBomberChase::EndUpdate(F32 dt)
{
    if (!light) {
        light = xLightCreateTemp(true);
        if (light) {
            xLightOn(light, true, 0.0f);
            xLightSetColor(light, LIGHT_COLOR, 0.0f);
            xLightSetRadius(light, 6.0f);
            lightTimer = bomberParams[owner->GetVariant()].lightBlinkTime;
            xLightSetLightCardScale(light, 0.3f);
        }
    }

    if (chaseTimer >= bomberParams[owner->GetVariant()].chaseStartDelay &&
        inAnimState(xStrHash("CS_L_Idle01"), 0.0f, NULL)) {
        setAnimState(xStrHash("CS_T_Start01"), 0.3f, NULL);
        owner->SetRandomAnimSpeed(0.8f, 1.2f);
        owner->StartRumbleWithTime(xEntGetPos(owner), 2.0f);
    }

    if (light) {
        lightTimer -= dt;
        if (lightTimer <= 0.0f) {
            xLightToggle(light, 0.0f);
            lightTimer += bomberParams[owner->GetVariant()].lightBlinkTime;
        }
        if (light->flags & f_XLIGHT_ON) {
            xVec3 pos;
            xModelTagEval(owner->model, &lightTag, &pos);
            xLightSetPos(light, pos);
        }
    }

    chaseTimer += dt;
}

bool zNPCBomberChase::TimeExpired()
{
    return chaseTimer > 10.0f;
}

void zNPCBomberChase::reset()
{
    SetAsNotCurrent();
}

void zNPCBomberChase::exitBehavior()
{
    zNPCMeleeChase::exitBehavior();
    SetAsNotCurrent();
}

void zNPCBomberChase::SetAsNotCurrent()
{
    if (light) {
        xLightDestroyTemp(light);
        light = NULL;
    }
}

void zNPCBomberMeleeAttack::setup()
{
    zNPCMelee* npc = (zNPCMelee*)owner;

    F32 dist;
    owner->GetParameter("MeleeAttackDistance", &dist, 3.0f);
    npc->attackDistance2 = xsqr(dist);

    static const xDecal::curve_node decalCurve[] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f } },
        { 0.04f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
        { 2.0f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
        { 2.88f, { 1.0f, 1.0f, 1.0f, 0.27f, 1.0f, 1.0f } },
        { 3.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f, 0.7f } }
    };

    memset(&decalContext, 0, sizeof(decalContext));
    decalResponseCurve.reset(sizeof(xDecal::animix) / sizeof(F32), decalCurve, ARRAY_LENGTH(decalCurve));

    decalContext.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
    decalContext.blend_mode = xDecal::BLEND_MODE_AVERAGE;
    decalContext.uv[0].assign(0.0f, 0.0f);
    decalContext.uv[1].assign(1.0f, 1.0f);
    if (zNPCLevelSpecificIsIceLevel()) {
        decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_crater_decal_icy"), NULL);
    }
    if (zNPCLevelSpecificIsMetalLevel()) {
        decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_crater_decal_metal"), NULL);
    }
    if (zNPCLevelSpecificIsDirtLevel()) {
        decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_crater_decal"), NULL);
    }
    decalContext.curve = &decalResponseCurve;
    decalContext.life = 5.0f;
    decalContext.max_dist = 3.0f;
    decalContext.size.assign(1.0f, 1.0f);

    sNPCBomberAttackBeginClodsConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCBomberAttackBeginClodsConfig.emit_rate = 40.0f;
    sNPCBomberAttackBeginClodsConfig.fade_start = 0.0f;
    sNPCBomberAttackBeginClodsConfig.glow = 1.0f;
    sNPCBomberAttackBeginClodsConfig.max_life = 0.8f;
    sNPCBomberAttackBeginClodsConfig.min_life = 0.8f;
    sNPCBomberAttackBeginClodsConfig.max_size = 0.3f;
    sNPCBomberAttackBeginClodsConfig.min_size = 0.2f;
    sNPCBomberAttackBeginClodsConfig.size_delta = 0.0f;
    sNPCBomberAttackBeginClodsConfig.slow = 0.0f;
    sNPCBomberAttackBeginClodsConfig.velocity_min = 4.0f;
    sNPCBomberAttackBeginClodsConfig.velocity_max = 5.0f;
    sNPCBomberAttackBeginClodsConfig.gravity = 15.0f;
    sNPCBomberAttackBeginClodsConfig.start_velocity.assign(0.0f, 4.0f, 0.0f);
    sNPCBomberAttackBeginClodsConfig.velocity_dir_scale.assign(1.0f, 0.3f, 1.0f);

    clodsEmitRemaining = 0.0f;
}

void zNPCBomberMeleeAttack::enterBehavior(const zNPCCommonBehavior*)
{
    pauseTimer = bomberParams[owner->GetVariant()].attackPauseTime;
    angle = 2.0f * PI * xrand_RandomFloat();
    setAnimState("BA_T_BeginAttack01", 0.0f, NULL);
    owner->SetRandomAnimSpeed(0.8f, 0.81f);
    decalEmitted = FALSE;
}

U32 zNPCBomberMeleeAttack::IsTimerUp(xAnimTransition*, xAnimSingle*)
{
    return pauseTimer <= 0.0f;
}

void zNPCBomberMeleeAttack::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "BA_T_BeginAttack01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "BA_L_AttackPause01", AnimState_EndLoop, 2, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "BA_T_Shoot01", AnimState_EndTransition, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "BA_S_ShootDone01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewTransition(table, "BA_T_BeginAttack01", "BA_T_Shoot01", anIsTimerUp, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.0f, NULL);
    xAnimTableNewTransition(table, "BA_T_BeginAttack01", "BA_L_AttackPause01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f, NULL);
    xAnimTableNewTransition(table, "BA_L_AttackPause01", "BA_T_Shoot01", anIsTimerUp, NULL, 0, 0, 0.0f, 0.0f, 2, 0, 0.0f, NULL);
    xAnimTableNewTransition(table, "BA_T_Shoot01", "BA_S_ShootDone01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f, NULL);
}

void zNPCBomberMeleeAttack::updateBehavior(F32 dt)
{
    if (inAnimState(xStrHash("BA_T_BeginAttack01"), 0.0f, NULL) || inAnimState(xStrHash("BA_S_ShootDone01"), 0.0f, NULL)) {
        zFX::zNPCDrillMovementDust::emit(*xEntGetPos(owner), *xEntGetUpDirection(owner), clodsEmitRemaining, g_O3, dt,
                                         &sNPCBomberAttackBeginClodsConfig, 1);
    }

    // BUG: no state BA_T_AttackPause01, the table has BA_L_
    if (decalContext.texture && !decalEmitted &&
        (inAnimState(xStrHash("BA_T_Shoot01"), 0.0f, NULL) || inAnimState(xStrHash("BA_T_AttackPause01"), 0.0f, NULL))) {
        xMat4x3 mat;
        xVec3Copy(&mat.pos, &owner->frame->mat.pos);
        mat.pos.AddScale(owner->frame->mat.up, 0.5f * decalContext.max_dist);
        mat.up = owner->frame->mat.at;
        mat.right = owner->frame->mat.right;
        mat.at.assign(0.0f, -1.0f, 0.0f);
        xDecal::emit(decalContext, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
        decalEmitted = TRUE;
    }

    if (xEntGetAnimFlags(owner) & 0x2) {
        pauseTimer -= dt;
    } else if (xEntGetAnimFlags(owner) & 0x1) {
        pauseTimer -= dt;
        while (pauseTimer <= 0.0f) {
            U32 variant = owner->GetVariant();
            BomberParams* params = &bomberParams[variant];
            xVec3* offset = &params->laserOffsets[xrand_RandomChoice(NUM_LASER_OFFSETS)];
            xVec3 pos = owner->frame->mat.pos;
            angle += DEG2RAD(190.0f);
            pos.x += offset->x * icos(angle) * (xfeq0(owner->model->Scale.x) ? 1.0f : owner->model->Scale.x);
            pos.y += offset->y * (xfeq0(owner->model->Scale.y) ? 1.0f : owner->model->Scale.y);
            pos.z += offset->x * isin(angle) * (xfeq0(owner->model->Scale.z) ? 1.0f : owner->model->Scale.z);

            xVec3 dir = { 0.0f, 0.0f, 0.0f };
            dir.x = icos(offset->z) * icos(angle);
            dir.y = isin(offset->z);
            dir.z = icos(offset->z) * isin(angle);
            zNPCFireballLaunch(owner, pos, dir, variant != 0);

            pauseTimer += params->laserFireInterval;

            S32 glare = xScrFX_PulseGlaresAdd(params->glareRaster);
            if (glare != -1) {
                xScrFX_PulseGlaresUpdateSize(glare, params->glareSize);
                xScrFX_PulseGlaresSetFlag(glare, 0x2, false);
                xScrFX_PulseGlaresSetFlag(glare, 0x4, false);
                xScrFX_PulseGlaresSetFlag(glare, 0x20, true);
                xScrFX_PulseGlaresSetFlag(glare, 0x80, true);
                xScrFX_PulseGlaresSetLifetime(glare, params->glareLifetime);
                xScrFX_PulseGlaresUpdatePos(glare, &pos);
            }
        }
    }
}

void zNPCBomberDeath::updateBehavior(F32 dt)
{
    if (!respawnCounter || respawnCounter->count <= 0) {
        if (((zNPCBomber*)owner)->GetShieldEffect()) {
            ((zNPCBomber*)owner)->GetShieldEffect()->FreeForceField();
            ((zNPCBomber*)owner)->SetShieldEffect(NULL);
        }
    }
    zNPCMeleeDeath::updateBehavior(dt);
}

bool AlwaysTrue(xEnt*, behavior*, behavior*)
{
    return true;
}

zNPCBomber::zNPCBomber()
{
}

void zNPCBomber::init(zNPCInstance* init_inst)
{
    zNPCMelee::init(init_inst);
    blurInstance = zNPCBlurFXAddInstance(0, xStrHash("fx_excav_mvmt.dff"), 9, 0.0f, -0.2f, 0.0f);
    shieldEffect = NULL;
    dirtEmitRemaining = 0.0f;

    sNPCExcavatorMovementDirtConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCExcavatorMovementDirtConfig.emit_rate = 50.0f;
    sNPCExcavatorMovementDirtConfig.fade_start = 0.4f;
    sNPCExcavatorMovementDirtConfig.glow = 0.5f;
    sNPCExcavatorMovementDirtConfig.max_life = 0.4f;
    sNPCExcavatorMovementDirtConfig.min_life = 0.4f;
    sNPCExcavatorMovementDirtConfig.max_size = 1.0f;
    sNPCExcavatorMovementDirtConfig.min_size = 0.5f;
    sNPCExcavatorMovementDirtConfig.size_delta = 5.5f;
    sNPCExcavatorMovementDirtConfig.slow = 20.0f;
    sNPCExcavatorMovementDirtConfig.velocity_min = 2.0f;
    sNPCExcavatorMovementDirtConfig.velocity_max = 3.0f;
    sNPCExcavatorMovementDirtConfig.gravity = 15.0f;
    sNPCExcavatorMovementDirtConfig.start_velocity.assign(0.0f, 1.0f, 0.0f);

    lastDebrisPos = frame->mat.pos;
    debrisEmitRemaining = 0.0f;
}

void zNPCBomber::UpdateBlurs(F32 dt)
{
    zNPCBlurFXUpdate(this, gBomberDrillBitBlurDriver, dt);
}

void zNPCBomber::reset()
{
    zNPCMelee::reset();
    if (shieldEffect) {
        shieldEffect->FreeForceField();
        shieldEffect = NULL;
    }
    lastDebrisPos = frame->mat.pos;
    debrisEmitRemaining = 0.0f;
}

void zNPCBomber::deactivate()
{
    zNPCCommon::deactivate();
    if (shieldEffect) {
        shieldEffect->FreeForceField();
        shieldEffect = NULL;
    }
}

zNPCCombatInitData* zNPCBomber::GetCombatData()
{
    if (GetVariant() == 0) {
        return &bomberCombatInitData;
    }
    return &bomberEliteCombatInitData;
}

void zNPCBomber::create_anim_table(xAnimTable* table)
{
    zNPCMeleeIdle::create_anim_table(table);
    zNPCMeleeCombatIdle::create_anim_table(table);
    zNPCBomberChase::create_anim_table(table);
    zNPCBomberMeleeAttack::create_anim_table(table);
    zNPCMeleeProjectile::create_anim_table(table);
    zNPCMeleeFrozen::create_anim_table(table);
    zNPCMeleeThaw::create_anim_table(table);
    zNPCMeleeCarry::create_anim_table(table);
    zNPCMeleeFrozenCarry::create_anim_table(table);
    zNPCMeleeFrozenProjectile::create_anim_table(table);
    zNPCMeleeEscapeNoEnterVolume::create_anim_table(table);
    zNPCMeleeWaitNoEnterVolume::create_anim_table(table);
    zNPCMeleeDamageStanding::create_anim_table(table);
    zNPCMeleeNotice::create_anim_table(table);
    zNPCMeleeJumpBase::create_anim_table(table);
    zNPCMeleeJumpTransient::create_anim_table(table);
    zNPCMeleeDefaultJumpSpawn::create_anim_table(table);
    zNPCBomberRunAway::create_anim_table(table);
    zNPCMeleeShield::create_anim_table(table);
    xAnimTableNewState(table, "SA_L_Taunt1", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "SA_L_Taunt2", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    zNPCCommon::create_anim_table(table);
}

void zNPCBomber::StaticSceneSetup()
{
    for (S32 i = 0; i < ARRAY_LENGTH(bomberParams); i++) {
        bomberParams[i].SetupAssets();
    }
}

void zNPCBomber::SceneExit()
{
    for (S32 i = 0; i < ARRAY_LENGTH(bomberParams); i++) {
        bomberParams[i].ClearAssets();
    }
}

F32 zNPCBomber::GetAIHelperHintSafeDistance()
{
    behavior* current = manager.getCurrentBehavior();
    if (current == meleeAttackState || current == chaseState) {
        return 15.0f;
    }
    return 0.0f;
}

void zNPCBomber::BuildStateMachine()
{
    zNPC_ADD_BEHAVIOR(deathState, zNPCBomberDeath);
    zNPC_ADD_BEHAVIOR(idleState, zNPCMeleeIdle);
    zNPC_ADD_BEHAVIOR(combatIdleState, zNPCMeleeCombatIdle);
    zNPC_ADD_BEHAVIOR(meleeAttackState, zNPCBomberMeleeAttack);
    zNPC_ADD_BEHAVIOR(chaseState, zNPCBomberChase);
    zNPC_ADD_BEHAVIOR(projectileState, zNPCMeleeProjectile);
    zNPC_ADD_BEHAVIOR(frozenState, zNPCMeleeFrozen);
    zNPC_ADD_BEHAVIOR(thawState, zNPCMeleeThaw);
    zNPC_ADD_BEHAVIOR(carryState, zNPCMeleeCarry);
    zNPC_ADD_BEHAVIOR(frozenCarryState, zNPCMeleeFrozenCarry);
    zNPC_ADD_BEHAVIOR(frozenProjectileState, zNPCMeleeFrozenProjectile);
    zNPC_ADD_BEHAVIOR(escapeNoEnterVolumeState, zNPCMeleeEscapeNoEnterVolume);
    zNPC_ADD_BEHAVIOR(waitNoEnterVolumeState, zNPCMeleeWaitNoEnterVolume);
    zNPC_ADD_BEHAVIOR(damageStandingState, zNPCMeleeDamageStanding);
    zNPC_ADD_BEHAVIOR(noticeState, zNPCMeleeNotice);
    zNPC_ADD_BEHAVIOR(defaultJumpSpawnState, zNPCMeleeDefaultJumpSpawn);
    zNPC_ADD_BEHAVIOR(chooseAttackState, zNPCMeleeChooseAttack);
    zNPC_ADD_BEHAVIOR(runawayState, zNPCBomberRunAway);
    zNPC_ADD_BEHAVIOR(shieldState, zNPCMeleeShield);
    zNPC_ADD_BEHAVIOR(jumpTransientState, zNPCMeleeJumpTransient);
    zNPCCommon::BuildStateMachine();
    idleState->addTest(noticeState, zNPCMeleeIdleToNoticeTest, "zNPCMeleeIdleToNoticeTest", 0.0f);
    noticeState->addTest(chooseAttackState, zNPCMeleeNoticeToChooseAttackTest, "zNPCMeleeNoticeToChooseAttackTest", 0.0f);
    combatIdleState->addTest(chooseAttackState, zNPCMelee_CombatIdleToChooseAttackTest, "zNPCMelee_CombatIdleToChooseAttackTest", 0.0f);
    chooseAttackState->setFlags(zBEHAVIORFLAG_Attack);
    chooseAttackState->addTest(combatIdleState, zNPCMelee_NoTargetTest, "zNPCMelee_NoTargetTest", 0.0f);
    chooseAttackState->addTest(chaseState, AlwaysTrue, "AlwaysTrue", 0.0f);
    escapeNoEnterVolumeState->addTest(chooseAttackState, zNPCMelee_EscapeNoEnterVolumeToChooseAttackTest, "zNPCMelee_EscapeNoEnterVolumeToChooseAttackTest", 0.0f);
    waitNoEnterVolumeState->addTest(chooseAttackState, zNPCMeleeWaitNoEnterVolumeToChooseAttackTest, "zNPCMeleeWaitNoEnterVolumeToChooseAttackTest", 0.0f);
    chaseState->setFlags(zBEHAVIORFLAG_Attack);
    chaseState->addTest(combatIdleState, zNPCMelee_NoTargetTest, "zNPCMelee_NoTargetTest", 0.0f);
    chaseState->addTest(meleeAttackState, zNPCBomber_ChaseToMeleeAttackTest, "zNPCBomber_ChaseToMeleeAttackTest", 0.0f);
    meleeAttackState->setFlags(zBEHAVIORFLAG_Attack);
    meleeAttackState->addTest(runawayState, WhenDone, "WhenDone", 0.0f);
    projectileState->addTest(chooseAttackState, zNPCMelee_ProjectileToCombatIdleTest, "zNPCMelee_ProjectileToCombatIdleTest", 0.0f);
    frozenState->addTest(thawState, zNPCMelee_FrozenToThawTest, "zNPCMelee_FrozenToThawTest", 0.0f);
    thawState->addTest(chooseAttackState, zNPCMelee_ThawToChooseAttackTest, "zNPCMelee_ThawToChooseAttackTest", 0.0f);
    defaultJumpSpawnState->addTest(chooseAttackState, zNPCMeleeExitDefaultJumpSpawnTest, "zNPCMeleeExitDefaultJumpSpawnTest", 0.0f);
    damageStandingState->addTest(runawayState, zNPCMeleeDamageStandingExitTest, "zNPCMeleeDamageStandingExitTest", 0.0f);
    runawayState->addTest(chooseAttackState, zNPCBomber_RunawayToRunawayWaitTest, "zNPCBomber_RunawayToRunawayWaitTest", 0.0f);
    shieldState->addTest(chooseAttackState, zNPCMeleeShieldToChooseAttackTest, "zNPCMeleeShieldToChooseAttackTest", 0.0f);
}

void zNPCBomber::SetVariantFlags()
{
    U32 variant = GetVariant();
    if (variant == 0) {
        canBlock = false;
        canDodge = false;
        canJump = false;
    } else if (variant == 1) {
        canBlock = false;
        canDodge = false;
        canJump = false;
    }
}

void zNPCBomber::InitCombatAttacks()
{
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_NUKE_MRI] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_NUKE_FRO] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_NUKE_MRI] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_NUKE_FRO] = zHR_FlyUp;

    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL1] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL2] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL3] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_INCREDISLAM_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_INCREDISLAM_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_INCREDISLAM_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL1] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL3] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_LEDGE_UP] = zHR_Damage;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL1] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_NUKE_MRI] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_NUKE_FRO] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Normal][zHS_THROW] = zHR_Damage;

    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_LEDGE_UP] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL1] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL2] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL3] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_NUKE_MRI] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_NUKE_FRO] = zHR_Smash;
    hitReactionTable[NPC_TYPE_BOMBER][zHRS_Frozen][zHS_THROW] = zHR_Smash;
}

bool zNPCBomber::ShouldBeInvincible()
{
    return (manager.getCurrentBehavior() == chaseState &&
            (manager.getCurrentBehavior()->inAnimState(xStrHash("CS_L_Run01"), 0.0f, NULL) ||
             manager.getCurrentBehavior()->inAnimState(xStrHash("CS_T_Start01"), 0.0f, NULL))) ||
           (manager.getCurrentBehavior() == meleeAttackState &&
            (manager.getCurrentBehavior()->inAnimState(xStrHash("BA_T_BeginAttack01"), 0.0f, NULL) ||
             manager.getCurrentBehavior()->inAnimState(xStrHash("BA_L_AttackPause01"), 0.0f, NULL)));
}

bool zNPCBomber::systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                             U32 to_param_widget_id)
{
    return zNPCMelee::systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
}

void zNPCBomber::damage(const zCombatDamageInfo& damageInfo)
{
    if (!ShouldBeInvincible()) {
        zNPCCommon::damage(damageInfo);
    }
}

bool zNPCBomber::Freeze(F32 intensity)
{
    if (ShouldBeInvincible()) {
        if (manager.getCurrentBehavior() != meleeAttackState) {
            manager.setBehavior(meleeAttackState);
        }
        return false;
    }
    return zNPCCommon::Freeze(intensity);
}

F32 zNPCBomber::GetFreezeTime()
{
    if (manager.getCurrentBehavior() == runawayState) {
        return zNPCFreezeTimeTable[GetNPCType()][GetVariant()];
    }
    return 0.0f;
}

void zNPCBomber::timestep(xScene* xscn, F32 dt)
{
    zNPCCommon::timestep(xscn, dt);
    DecrementRunawayTimer(dt);
    if (manager.getCurrentBehavior() == chaseState) {
        ((zNPCBomberChase*)chaseState)->EndUpdate(dt);
    }
}

void zNPCBomber::NPCFXUpdate(F32 dt)
{
    zNPCCommon::NPCFXUpdate(dt);

    if (ShouldBeInvincible()) {
        if (!shieldEffect) {
            xVec3 offset;
            GetShieldOffset(offset);
            shieldEffect = zForceFieldEffect::GetForceField(GetShieldMidHeight(), GetShieldScale(), offset, true);
            xFColor color = { 1.0f, 0.2f, 0.2f, 1.0f };
            if (shieldEffect) {
                shieldEffect->SetShieldColor(color);
            }
        }
        xMat4x3 mat = frame->mat;
        if (shieldEffect) {
            shieldEffect->Move(mat);
        }
        if (shieldEffect) {
            shieldEffect->Update(dt);
        }
    } else if (shieldEffect) {
        shieldEffect->FreeForceField();
        shieldEffect = NULL;
    }

    if (manager.getCurrentBehavior()->inAnimState(xStrHash("CS_L_Run01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("CS_T_Start01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("CS_L_Idle01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_ShuffleB"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_ShuffleL"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_ShuffleR"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_Walk01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("BU_L_Wait01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("BU_T_Alert01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("NT_S_Notice"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_Taunt1"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("SA_L_Taunt2"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("NU_L_Nuke"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("TH_T_Thaw"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("AW_L_Away01"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("TD_T_Hit01_F"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("TD_T_Hit01_B"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("TD_T_Hit01_R"), 0.0f, NULL) ||
        manager.getCurrentBehavior()->inAnimState(xStrHash("TD_T_Hit01_L"), 0.0f, NULL)) {
        zFX::zNPCDrillMovementDust::emit(*xEntGetPos(this), *xEntGetUpDirection(this), dirtEmitRemaining, g_O3,
                                         globals.update_dt, &sNPCExcavatorMovementDirtConfig, -1);
        zFX::zNPCDrillMovementDust::EmitDebris(this, lastDebrisPos, frame->mat.pos, debrisEmitRemaining, false);
    }

    lastDebrisPos = frame->mat.pos;
}

void zNPCBomber::render_npc()
{
    zNPCCommon::render_npc();
}

static const U32 sBomberSparkBones[NUM_MELEE_SPARK_BONES] = { 3, 4, 4, 5, 6, 7, 8, 3, 4, 4, 5 };

const U32* zNPCBomber::SparksGetBones()
{
    return sBomberSparkBones;
}

bool zNPCBomber::CanHelperAITarget()
{
    if (zNPCCommon::CanHelperAITarget()) {
        return manager.getCurrentBehavior() != meleeAttackState;
    }
    return false;
}

static bool cinfxDrillTrailFirstUpdate = true;

void zNPCBomber::cinfxDrillTrailUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        cinfxDrillTrailFirstUpdate = true;
    }
}

void zNPCBomber::cinfxDrillTrailAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32, U32, U32&)
{
    static F32 cinfxDirtEmitRemaining = 0.0f;
    static F32 cinfxDebrisEmitRemaining = 0.0f;
    static xVec3 cinfxDebrisLastPos;
    static F32 yVal = 0.0f;

    const xMat4x3* bone_mat = (const xMat4x3*)&animMat[fxrec->index.idx_bone];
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
        yVal = pos.y;
    }
    pos.y = yVal;

    zFX::zNPCDrillMovementDust::emit(pos, root_mat->up, cinfxDirtEmitRemaining, g_O3, 1.0f / 30.0f,
                                     &sNPCExcavatorMovementDirtConfig, -1);
    zFX::zNPCDrillMovementDust::EmitDebris(mat.at, mat.right, mat.up, cinfxDebrisLastPos, pos, cinfxDebrisEmitRemaining, 0,
                                           false);
    cinfxDebrisLastPos = pos;
}

void zNPCBomber::cinfxDrillTrailRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCBomber::cinfxDrillTrailAddTweaks(const char*, NCINEntry*)
{
}

static zForceFieldEffect* sCINFXShield;

void zNPCBomber::cinfxShieldUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        if (sCINFXShield) {
            sCINFXShield->FreeForceField();
            sCINFXShield = NULL;
        }
    }
}

void zNPCBomber::cinfxShieldAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32, U32, U32&)
{
    xVec3 offset;
    offset.assign(0.0f, 2.0f, 0.0f);
    if (!sCINFXShield) {
        sCINFXShield = zForceFieldEffect::GetForceField(1.5f, 1.4f, offset, true);
        xFColor color = { 1.0f, 0.2f, 0.2f, 1.0f };
        if (sCINFXShield) {
            sCINFXShield->SetShieldColor(color);
        }
    }

    const xMat4x3* bone_mat = (const xMat4x3*)&animMat[fxrec->index.idx_bone];
    const xMat4x3* root_mat = (const xMat4x3*)animMat;

    xMat4x3 mat;
    if (fxrec->index.idx_bone == 0) {
        mat = *root_mat;
    } else {
        xMat4x3Mul(&mat, bone_mat, root_mat);
    }

    if (sCINFXShield) {
        sCINFXShield->Move(mat);
    }
    if (sCINFXShield) {
        sCINFXShield->Update(1.0f / 30.0f);
    }
}

void zNPCBomber::cinfxShieldRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCBomber::cinfxShieldAddTweaks(const char*, NCINEntry*)
{
}

void zNPCBomber::cinfxLaserBlastsUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
    }
}

void zNPCBomber::cinfxLaserBlastsAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32, U32, U32&)
{
    static F32 cinfxFireTimer = 0.0f;
    static F32 cinfxTheta = 2.0f * PI * xrand_RandomFloat();

    cinfxFireTimer -= 1.0f / 30.0f;
    while (cinfxFireTimer <= 0.0f) {
        xVec3* offset = &bomberParams[0].laserOffsets[xrand_RandomChoice(NUM_LASER_OFFSETS)];

        const xMat4x3* bone_mat = (const xMat4x3*)&animMat[fxrec->index.idx_bone];
        const xMat4x3* root_mat = (const xMat4x3*)animMat;

        xMat4x3 mat;
        if (fxrec->index.idx_bone == 0) {
            mat = *root_mat;
        } else {
            xMat4x3Mul(&mat, bone_mat, root_mat);
        }

        xVec3 bonePos;
        xMat4x3ToWorld(&bonePos, &mat, &fxrec->basic.pos_A[0]);

        xVec3 pos = bonePos;
        cinfxTheta += DEG2RAD(190.0f);
        pos.x += offset->x * icos(cinfxTheta);
        pos.y += offset->y;
        pos.z += offset->x * isin(cinfxTheta);

        xVec3 dir = { 0.0f, 0.0f, 0.0f };
        dir.x = icos(offset->z) * icos(cinfxTheta);
        dir.y = isin(offset->z);
        dir.z = icos(offset->z) * isin(cinfxTheta);
        zNPCFireballLaunch(NULL, pos, dir, false);

        cinfxFireTimer += bomberParams[0].laserFireInterval;

        S32 glare = xScrFX_PulseGlaresAdd(bomberParams[0].glareRaster);
        if (glare != -1) {
            xScrFX_PulseGlaresUpdateSize(glare, bomberParams[0].glareSize);
            xScrFX_PulseGlaresSetFlag(glare, 0x2, false);
            xScrFX_PulseGlaresSetFlag(glare, 0x4, false);
            xScrFX_PulseGlaresSetFlag(glare, 0x20, true);
            xScrFX_PulseGlaresSetFlag(glare, 0x80, true);
            xScrFX_PulseGlaresSetLifetime(glare, bomberParams[0].glareLifetime);
            xScrFX_PulseGlaresUpdatePos(glare, &pos);
        }
    }
}

void zNPCBomber::cinfxLaserBlastsRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCBomber::cinfxLaserBlastsAddTweaks(const char*, NCINEntry*)
{
}

static bool cinfxSmokeFirstUpdate = true;
static U32 cinfxSmokeEmitterID;

void zNPCBomber::cinfxSmokeUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        cinfxSmokeFirstUpdate = true;
        zTurretSmokeSystem* smoke = zTurretSmokeSystem::Get(cinfxSmokeEmitterID);
        if (smoke) {
            smoke->Stop();
        }
    }
}

void zNPCBomber::cinfxSmokeAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix* animMat, U32, U32, U32&)
{
    xMat4x3 mat;
    xMat4x3Mul(&mat, (const xMat4x3*)&animMat[7], (const xMat4x3*)animMat);

    xVec3 pos;
    xMat4x3ToWorld(&pos, &mat, &SMOKE_BONE_OFFSET);

    if (cinfxSmokeFirstUpdate) {
        zTurretSmokeSystem smoke(pos, SMOKE_DIR);
        cinfxSmokeEmitterID = zTurretSmokeSystem::Add(smoke);
        cinfxSmokeFirstUpdate = false;
    }

    zTurretSmokeSystem* smoke = zTurretSmokeSystem::Get(cinfxSmokeEmitterID);
    if (smoke) {
        smoke->ResetOrientation(pos, SMOKE_DIR);
    }
}

void zNPCBomber::cinfxSmokeRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCBomber::cinfxSmokeAddTweaks(const char*, NCINEntry*)
{
}

static xLight* cinfxLight;

void zNPCBomber::cinfxLightUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        if (cinfxLight) {
            xLightDestroyTemp(cinfxLight);
            cinfxLight = NULL;
        }
    }
}

void zNPCBomber::cinfxLightAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic* atomic, RwMatrix* animMat, U32, U32, U32&)
{
    static F32 cinfxLightTimer = 0.0f;
    static xModelTag cinfxTag;

    if (!cinfxLight) {
        cinfxLight = xLightCreateTemp(true);
        if (cinfxLight) {
            xLightOn(cinfxLight, true, 0.0f);
            xLightSetColor(cinfxLight, LIGHT_COLOR, 0.0f);
            xLightSetRadius(cinfxLight, 6.0f);
            cinfxLightTimer = bomberParams[0].lightBlinkTime;
            xLightSetLightCardScale(cinfxLight, 0.3f);
        }
        iModelTagSetup(&cinfxTag, atomic, bomberParams[0].lightTagOffset.x, bomberParams[0].lightTagOffset.y,
                       bomberParams[0].lightTagOffset.z);
    }

    if (cinfxLight) {
        cinfxLightTimer -= 1.0f / 30.0f;
        if (cinfxLightTimer <= 0.0f) {
            xLightToggle(cinfxLight, 0.0f);
            cinfxLightTimer += bomberParams[0].lightBlinkTime;
        }
        if (cinfxLight->flags & f_XLIGHT_ON) {
            xVec3 pos;
            iModelTagEval(atomic, &cinfxTag, animMat, &pos);
            xLightSetPos(cinfxLight, pos);
        }
    }
}

void zNPCBomber::cinfxLightRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCBomber::cinfxLightAddTweaks(const char*, NCINEntry*)
{
}

static bool cinfxDrillClodsFirstUpdate = true;

void zNPCBomber::cinfxDrillClodsUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        cinfxDrillClodsFirstUpdate = true;
    }
}

void zNPCBomber::cinfxDrillClodsAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32, U32, U32&)
{
    static F32 cinfxClodsEmitRemaining = 0.0f;
    static xVec3 bonePos;
    static xMat4x3 attachMat;

    if (cinfxDrillClodsFirstUpdate) {
        cinfxDrillClodsFirstUpdate = false;

        const xMat4x3* bone_mat = (const xMat4x3*)&animMat[fxrec->index.idx_bone];
        const xMat4x3* root_mat = (const xMat4x3*)animMat;

        if (fxrec->index.idx_bone == 0) {
            attachMat = *root_mat;
        } else {
            xMat4x3Mul(&attachMat, bone_mat, root_mat);
        }
        xMat4x3ToWorld(&bonePos, &attachMat, &fxrec->basic.pos_A[0]);
    }

    zFX::zNPCDrillMovementDust::emit(bonePos, attachMat.up, cinfxClodsEmitRemaining, g_O3, 1.0f / 30.0f,
                                     &sNPCBomberAttackBeginClodsConfig, 1);
}

void zNPCBomber::cinfxDrillClodsRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCBomber::cinfxDrillClodsAddTweaks(const char*, NCINEntry*)
{
}

static bool cinfxDecalEmitted;

void zNPCBomber::cinfxCraterDecalUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        cinfxDecalEmitted = false;
    }
}

void zNPCBomber::cinfxCraterDecalAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32, U32, U32&)
{
    if (!cinfxDecalEmitted) {
        cinfxDecalEmitted = true;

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

        static xDecal::emit_context cinfxDrillCrater;
        static xResponseCurve cinfxDrillCraterResponseCurve;
        static const xDecal::curve_node decalCurve[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f } },
            { 0.04f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
            { 0.64f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
            { 0.88f, { 1.0f, 1.0f, 1.0f, 0.27f, 1.0f, 1.0f } },
            { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f, 0.7f } }
        };

        memset(&cinfxDrillCrater, 0, sizeof(cinfxDrillCrater));
        cinfxDrillCraterResponseCurve.reset(sizeof(xDecal::animix) / sizeof(F32), decalCurve, ARRAY_LENGTH(decalCurve));

        cinfxDrillCrater.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
        cinfxDrillCrater.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        cinfxDrillCrater.uv[0].assign(0.0f, 0.0f);
        cinfxDrillCrater.uv[1].assign(1.0f, 1.0f);
        cinfxDrillCrater.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_crater_decal"), NULL);
        cinfxDrillCrater.curve = &cinfxDrillCraterResponseCurve;
        cinfxDrillCrater.life = 5.0f;
        cinfxDrillCrater.max_dist = 3.0f;
        cinfxDrillCrater.size.assign(1.0f, 1.0f);

        if (cinfxDrillCrater.texture) {
            xMat4x3 emitMat;
            xVec3Copy(&emitMat.pos, &pos);
            emitMat.pos.AddScale(root_mat->up, 0.5f * cinfxDrillCrater.max_dist);
            emitMat.up = root_mat->at;
            emitMat.right = root_mat->right;
            emitMat.at.assign(0.0f, -1.0f, 0.0f);
            xDecal::emit(cinfxDrillCrater, emitMat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
        }
    }
}

void zNPCBomber::cinfxCraterDecalRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCBomber::cinfxCraterDecalAddTweaks(const char*, NCINEntry*)
{
}

} // namespace zNPC
