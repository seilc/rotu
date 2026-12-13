#include "xCommon.h"
#include "zNPCRobotTank.h"

#include "xAnim.h"
#include "xDecal.h"
#include "xHierarchyBound.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xMovePoint.h"
#include "xRand.h"
#include "xstransvc.h"
#include "zAnimCustom.h"
#include "zBomb.h"
#include "zCineFXShared.h"
#include "zEnt.h"
#include "zEnv.h"
#include "zEvent.h"
#include "zFXBossBrain.h"
#include "zFXFreezeNPC.h"
#include "zFXShockwave.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zNPCAssetRobotTank.h"
#include "zNPCCombat.h"
#include "zNPCCommonBehavior.h"
#include "zNPCMelee.h"
#include "zNPCProjectileMetalSheet.h"
#include "zParticleCustom.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zUICustomGenericHUD.h"

// GUESSED NAMES
#define MAX_TANK_ATTACK_PATTERNS 10
#define MAX_TANK_PATTERN_ACTIONS 10
#define MAX_TANK_COMBAT_ATTACKS 4

static RpAtomic* sCrystalModel;
static zFXBossBrain* sFXBossBrain;

static F32 FREEZING_MUL_R = 0.05f;
static F32 FREEZING_MUL_G = 0.2f;
static F32 FREEZING_MUL_B = 0.9f;

namespace {

const xVec3 DOME_OFFSET = { -0.7f, 0.4f, 1.2f };

} // namespace

namespace zNPC {

static S32 sTankAttackPatterns[MAX_TANK_ATTACK_PATTERNS][MAX_TANK_PATTERN_ACTIONS] = {
    { 0, 0, 2, 0, 0, 3, -1, -1, -1, -1 },
    { 1, 1, 2, 0, 3, -1, -1, -1, -1, -1 },
    { 1, 1, 2, 0, 2, 1, 1, 0, 3, -1 },
    { 2, 3, 2, 1, 1, 1, -1, -1, -1, -1 },
    { 0, 0, 0, 2, 1, 3, -1, -1, -1, -1 },
    { 3, 1, 1, 1, 1, 2, 1, -1, -1, -1 },
    { 0, 0, 1, 1, 3, -1, -1, -1, -1, -1 },
    { 2, 1, 1, 1, 1, 2, -1, -1, -1, -1 },
    { 0, 1, 1, 0, 0, 1, 3, -1, -1, -1 },
    { 0, 0, 0, 0, 1, 1, 1, 1, 3, -1 },
};

static S32 sIcicleBones[] = { 4, 5, 6, 7, 8, 9, 17, 18, 19, 20, 21 };

static U32 sFrostModelIds[MAX_TANK_FROSTS] = {
    xStrHash("fx_tank_frost_armL_1"), xStrHash("fx_tank_frost_armR_1"), xStrHash("fx_tank_frost_belt"),
    xStrHash("fx_tank_frost_chest"),  xStrHash("fx_tank_frost_head"),   xStrHash("fx_tank_frost_low"),
    xStrHash("fx_tank_frost_mid_R"),  xStrHash("fx_tank_frost_pelvis"), xStrHash("fx_tank_frost_armL_2"),
    xStrHash("fx_tank_frost_armR_2"), xStrHash("fx_tank_frost_mid_L"),  xStrHash("fx_tank_frost_hammer"),
};

static RpAtomic* sFrostModel[MAX_TANK_FROSTS] = { NULL };
static S32 sFrostBones[MAX_TANK_FROSTS] = { 6, 18, 3, 10, 22, 3, 10, 2, 7, 19, 10, 21 };

static U32 sRegDamageModelIDs[MAX_TANK_DAMAGE_MODELS] = { xStrHash("tank_belt"), xStrHash("tank_chest") };
static U32 sEliteDamageModelIDs[2 * MAX_TANK_DAMAGE_MODELS] = {
    xStrHash("crustodian_belt"),
    xStrHash("crustodian_chest"),
    xStrHash("crustodian_heart"),
    xStrHash("boss_crustodian_damage_bottom"),
    xStrHash("boss_crustodian_damage_top"),
};
static S32 sDamageModelBones[MAX_TANK_DAMAGE_MODELS] = { 3, 10, 16 };

static xHierarchyBoundInitData sNPCRobotTankCharacterBounds[] = {
    { 10, 2.5f, zHT_FRONT },
    { 16, 1.75f, zHT_CRITICAL },
    { 4, 0.5f, zHT_FRONT },
    { 5, 0.5f, zHT_LEFT },
    { 6, 0.5f, zHT_LEFT },
    { 7, 0.5f, zHT_LEFT },
    { 8, 0.5f, zHT_LEFT },
    { 9, 0.5f, zHT_LEFT },
    { 17, 0.8f, zHT_RIGHT },
    { 18, 0.8f, zHT_RIGHT },
    { 19, 0.8f, zHT_RIGHT },
    { 20, 0.8f, zHT_RIGHT },
    { 27, 1.0f, zHT_FRONT },
    { 31, 1.0f, zHT_FRONT },
    { 23, 1.0f, zHT_FRONT },
    { -2, 0.0f, 0 },
};

static zCombatAttack sRobotTankCombatAttack[MAX_TANK_COMBAT_ATTACKS];
static zCombatAttack sRobotTankEliteCombatAttack[MAX_TANK_COMBAT_ATTACKS];

static zNPCCombatInitData sRobotTankCombatInitData = {
    sNPCRobotTankCharacterBounds, 4.0f, sRobotTankCombatAttack, MAX_TANK_COMBAT_ATTACKS
};
static zNPCCombatInitData sRobotTankEliteCombatInitData = {
    sNPCRobotTankCharacterBounds, 4.0f, sRobotTankEliteCombatAttack, MAX_TANK_COMBAT_ATTACKS
};

static S32 constantSparkBones[MAX_TANK_SPARKS] = { 5, 17, 24, 27, 32 };

zFXShockwaveConfig hammerShockwave;
static bool cinfxShockWaveEmitted;

xDecal::emit_context zNPCRobotTank::slamDecal;
xResponseCurve zNPCRobotTank::slamDecalResponseCurve;

S32 zNPCTankAttackPattern::GetCurrentAction()
{
    return sTankAttackPatterns[pattern][action];
}

void zNPCTankAttackPattern::UpdateCurrentAction()
{
    action++;
    if (action >= MAX_TANK_PATTERN_ACTIONS || sTankAttackPatterns[pattern][action] == ezTankAction_None) {
        ResetAction();
    }
}

void zNPCTankAttackPattern::SetPattern(S32 inPattern)
{
    if (inPattern >= 0 && inPattern < MAX_TANK_ATTACK_PATTERNS) {
        pattern = inPattern;
    }
    ResetAction();
}

void zTankBodyIcicle::Init(xEnt* inOwner)
{
    sCrystalModel = (RpAtomic*)xSTFindAsset(HASH_fx_tank_ice_clump);
    owner = inOwner;
    lastIcicle = -1;
    growth = 0.0f;
}

void zTankBodyIcicle::Grow(F32 dt)
{
    if (lastIcicle < MAX_TANK_ICICLES - 1) {
        growth += 3.0f * dt;
        S32 count = growth;
        growth -= count;
        while (count != 0) {
            xModelInstance* model = xModelInstanceAlloc(sCrystalModel, NULL, 0);
            if (model) {
                lastIcicle++;
                icicles[lastIcicle].model = model;
                icicles[lastIcicle].model->modelID = HASH_fx_tank_ice_clump;
                icicles[lastIcicle].bone = sIcicleBones[xrand_RandomRange(0, ARRAY_LENGTH(sIcicleBones) - 1)];
                icicles[lastIcicle].maxScale = xrand_RandomFloatRange(0.5f, 0.8f);
                icicles[lastIcicle].scale = 0.0f;
                icicles[lastIcicle].alpha = 0.0f;
                icicles[lastIcicle].fadeInTime = 0.75f;
                icicles[lastIcicle].model->Alpha = 0.0f;
                icicles[lastIcicle].rotation = xrand_RandomFloatRange(-M_PI, M_PI);
            }
            count--;
        }
    }

    F32 scaleRate = 0.6666667f * dt;
    TankIcicle* icicle;
    for (S32 i = 0; i <= lastIcicle; i++) {
        icicle = &icicles[i];
        if (icicle->scale < icicle->maxScale) {
            icicle->scale = MIN(icicle->maxScale, icicle->scale + scaleRate);
        }
        xModelSetScale(icicle->model, icicle->scale);
        if (icicle->alpha < 1.0f) {
            icicle->alpha += dt * (1.0f / icicle->fadeInTime);
        }
        if (icicle->alpha > 1.0f) {
            icicle->alpha = 1.0f;
        }
        icicle->model->Alpha = icicle->alpha;
    }
}

void zTankBodyIcicle::Render()
{
    for (S32 i = 0; i <= lastIcicle; i++) {
        xMat4x3* mat = xModelGetFrame(icicles[i].model);
        xModelGetBoneMat(*mat, *owner->model, icicles[i].bone + 1);
        xMat3x3 rot;
        xMat3x3RotZ(&rot, icicles[i].rotation);
        xMat3x3Mul(mat, mat, &rot);
        xModelBucket_Add(icicles[i].model, false);
    }
}

void zTankBodyIcicle::Shatter()
{
    for (S32 i = 0; i <= lastIcicle; i++) {
        xModelInstanceFree(icicles[i].model, true);
    }
    lastIcicle = -1;
    growth = 0.0f;
}

void zTankBodyFrost::Init(xEnt* inOwner)
{
    for (S32 i = 0; i < MAX_TANK_FROSTS; i++) {
        sFrostModel[i] = (RpAtomic*)xSTFindAsset(sFrostModelIds[i]);
        frosts[i].bone = sFrostBones[i];
        frosts[i].alpha = 0.0f;
        frosts[i].fadeInTime = xrand_RandomFloatRange(0.7f, 1.2f);
    }
    owner = inOwner;
    numFrosts = 0;
    nextFrostTimer = xrand_RandomFloatRange(0.3f, 0.7f);
}

void zTankBodyFrost::Grow(F32 dt)
{
    nextFrostTimer -= dt;
    for (S32 i = 0; i < numFrosts; i++) {
        TankFrost& frost = frosts[i];
        frost.alpha += dt * (1.0f / frost.fadeInTime);
        if (frost.alpha > 1.0f) {
            frost.alpha = 1.0f;
        }
        frost.model->Alpha = frost.alpha;
    }

    // BUG: resets the timer before testing it
    nextFrostTimer = 0.0f;
    if (nextFrostTimer <= 0.0f) {
        S32 index = numFrosts;
        if (index < MAX_TANK_FROSTS) {
            xModelInstance* model = xModelInstanceAlloc(sFrostModel[index], NULL, 0);
            if (model) {
                frosts[index].model = model;
                // BUG: the ice clump's ID, not sFrostModelIds[index]
                frosts[index].model->modelID = HASH_fx_tank_ice_clump;
                frosts[index].alpha = 0.0f;
                frosts[index].model->Alpha = frosts[index].alpha;
                frosts[index].bone = sFrostBones[index];
                TankFrost temp = frosts[numFrosts];
                frosts[numFrosts] = frosts[index];
                frosts[index] = temp;
                nextFrostTimer = xrand_RandomFloatRange(0.3f, 0.7f);
                numFrosts++;
            }
        }
    }
}

void zTankBodyFrost::Render()
{
    for (S32 i = 0; i < numFrosts; i++) {
        xModelGetBoneMat(*xModelGetFrame(frosts[i].model), *owner->model, frosts[i].bone + 1);
        xModelBucket_Add(frosts[i].model, false);
    }
}

void zTankBodyFrost::Shatter()
{
    for (S32 i = 0; i < numFrosts; i++) {
        if (frosts[i].model) {
            xModelInstanceFree(frosts[i].model, true);
        }
    }
    numFrosts = 0;
    nextFrostTimer = 0.0f;
}

void zNPCRobotTankChooseDamageAnim(xAnimPlay*, xAnimState* state, void* object)
{
    zCombatDamageInfo* info = ((zNPCCommon*)object)->GetCurrentCombatInfo();
    if (state->MultiFile) {
        xAnimFile* file = NULL;
        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if ((state->MultiFile->Files[i].ID & 0xFF00) == zHitTargetCCs[info->target]) {
                file = state->MultiFile->Files[i].File;
            }
        }
        if (file == NULL) {
            state->Data = state->MultiFile->Files[0].File;
        } else {
            state->Data = file;
        }
    }
}

bool zNPCRobotTankMeleeAttackToCombatIdleTest(xEnt*, behavior* current, behavior*)
{
    if (current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

void zNPCRobotTankMeleeAttack::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "RA_T_Slam", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "RA_T_Spin", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCRobotTankMeleeAttack::setup()
{
}

void zNPCRobotTankMeleeAttack::enterBehavior(const zNPCCommonBehavior*)
{
    target = FindClosestPlayer(owner, NULL);
    if (isSpinAttack) {
        setAnimState(xStrHash("RA_T_Spin"), 0.3f, NULL);
        spinning = TRUE;
    } else {
        setAnimState(xStrHash("RA_T_Slam"), 0.3f, NULL);
        spinning = FALSE;
    }
    slamHit = false;
}

void zNPCRobotTankMeleeAttack::updateBehavior(F32 dt)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;

    if (target && tank->ShouldTurnToFace()) {
        turn_to_face_pos(xEntGetPos(target), dt, tank->GetTurnSpeed());
    }

    if (!spinning && !slamHit && owner->model->Anim->Single->Time >= 0.92f) {
        xMat4x3 hammerMat;
        xMat4x3Copy(&hammerMat, &((xMat4x3*)owner->model->Mat)[22]);
        xMat4x3Mul(&hammerMat, &hammerMat, (xMat4x3*)owner->model->Mat);
        xMat3x3SMul(&hammerMat, &owner->frame->mat, 7.1f);

        hammerMat.pos.y = owner->frame->mat.pos.y;

        xVec3 toHammer = hammerMat.pos;
        xVec3 tankPos = *xEntGetPos(tank);
        toHammer.Sub(tankPos);
        toHammer.normalize();
        hammerMat.pos = tankPos;
        hammerMat.pos.AddScale(toHammer, 5.5f);

        xMat4x3 groundMat;
        xMat4x3Mul(&groundMat, &((xMat4x3*)owner->model->Mat)[22], (xMat4x3*)owner->model->Mat);
        groundMat.up = owner->frame->mat.at;
        groundMat.right = owner->frame->mat.right;
        groundMat.at.assign(0.0f, -1.0f, 0.0f);
        zNPCRobotTank::EmitSlamFX(hammerMat, groundMat);

        if (tank->IsBoss()) {
            sphere_damage(owner, hammerMat.pos, 7.1f, 40, 25.0f, 10.0f, zHS_ENEMY_FLYBACK, zHT_GENERAL);
        } else {
            sphere_damage(owner, hammerMat.pos, 7.1f, 32, 25.0f, 10.0f, zHS_ENEMY_FLYBACK, zHT_GENERAL);
        }

        slamHit = true;
        owner->StartRumble(ezNPCRT_Large, &hammerMat.pos);
    }
}

void zNPCRobotTankMeleeAttack::exitBehavior()
{
    if (!isSpinAttack) {
        ((zNPCRobotTank*)owner)->attackPattern.UpdateCurrentAction();
    }
}

bool zNPCRobotTankTauntToCombatIdleTest(xEnt* owner, behavior* current, behavior*)
{
    return ((zNPCRobotTankTaunt*)current)->TransitionToCombatIdle() || CheckForPlayerInRange2(owner, xsqr(6.0f));
}

bool zNPCRobotTankTaunt::TransitionToCombatIdle()
{
    return tauntTimer <= 0.0f;
}

void zNPCRobotTankTaunt::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "SA_L_Taunt1", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCRobotTankTaunt::enterBehavior(const zNPCCommonBehavior*)
{
    tauntTimer = 2.0f;
    UpdateTarget();
    setAnimState(xStrHash("SA_L_Taunt1"), 0.3f, NULL);
}

void zNPCRobotTankTaunt::UpdateTarget()
{
    target = FindClosestPlayer(owner, NULL);
    targetTimer = 0.0f;
}

void zNPCRobotTankTaunt::updateBehavior(F32 dt)
{
    tauntTimer -= dt;
    targetTimer += dt;
    if (targetTimer >= 3.0f || (target && ((zPlayer*)target)->Get_defeated())) {
        UpdateTarget();
    }

    if (target) {
        zNPCRobotTank* tank = (zNPCRobotTank*)owner;
        if (tank->ShouldTurnToFace()) {
            turn_to_face_pos(xEntGetPos(target), dt, tank->GetTurnSpeed());
        }
    }
}

void zNPCRobotTankTaunt::exitBehavior()
{
    ((zNPCRobotTank*)owner)->attackPattern.UpdateCurrentAction();
}

bool zNPCRobotTankLongTauntToCombatIdleTest(xEnt* owner, behavior* current, behavior*)
{
    return ((zNPCRobotTankLongTaunt*)current)->TransitionToCombatIdle() || CheckForPlayerInRange2(owner, xsqr(6.0f));
}

bool zNPCRobotTankLongTaunt::TransitionToCombatIdle()
{
    return tauntTimer <= 0.0f;
}

void zNPCRobotTankLongTaunt::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "SA_L_Taunt2", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCRobotTankLongTaunt::enterBehavior(const zNPCCommonBehavior*)
{
    tauntTimer = 4.0f;
    UpdateTarget();
    setAnimState(xStrHash("SA_L_Taunt2"), 0.3f, NULL);
}

void zNPCRobotTankLongTaunt::UpdateTarget()
{
    target = FindClosestPlayer(owner, NULL);
    targetTimer = 0.0f;
}

void zNPCRobotTankLongTaunt::updateBehavior(F32 dt)
{
    tauntTimer -= dt;
    targetTimer += dt;
    if (targetTimer >= 3.0f || (target && ((zPlayer*)target)->Get_defeated())) {
        UpdateTarget();
    }

    if (target) {
        zNPCRobotTank* tank = (zNPCRobotTank*)owner;
        if (tank->ShouldTurnToFace()) {
            turn_to_face_pos(xEntGetPos(target), dt, tank->GetTurnSpeed());
        }
    }
}

void zNPCRobotTankLongTaunt::exitBehavior()
{
    ((zNPCRobotTank*)owner)->attackPattern.UpdateCurrentAction();
}

bool zNPCRobotTankThrowAttackToCombatIdleTest(xEnt*, behavior* current, behavior*)
{
    if (current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

void zNPCRobotTankThrowAttack::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "TA_T_Throw01", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCRobotTankThrowAttack::enterBehavior(const zNPCCommonBehavior*)
{
    target = FindClosestPlayer(owner, NULL);
    setAnimState(xStrHash("TA_T_Throw01"), 0.3f, NULL);
    numSheets = 1;
    for (S32 i = 0; i < numSheets; i++) {
        MetalSheetConfig config;
        config.owner = owner;
        config.attachBone = 9;
        xMat4x3Copy(&config.startMat, &((xMat4x3*)owner->model->Mat)[config.attachBone]);
        xMat4x3Mul(&config.startMat, &config.startMat, (xMat4x3*)owner->model->Mat);
        sheets[i] = zNPCProjectileMetalSheet::GetSystem()->CreateProjectile(&config);
        if (sheets[i] == NULL) {
            numSheets = i;
            break;
        }
    }
}

void zNPCRobotTankThrowAttack::exitBehavior()
{
    while (numSheets > 0) {
        sheets[numSheets - 1]->Destroy();
        numSheets--;
    }
    ((zNPCRobotTank*)owner)->attackPattern.UpdateCurrentAction();
}

void zNPCRobotTankThrowAttack::updateBehavior(F32 dt)
{
    owner->model->Anim->Single->CurrentSpeed = 1.0f;
    owner->model->Anim->Single->State->Speed = 1.0f;

    xMat4x3 handMat;
    xMat4x3Copy(&handMat, &((xMat4x3*)owner->model->Mat)[9]);
    xMat4x3Mul(&handMat, &handMat, (xMat4x3*)owner->model->Mat);

    if (target) {
        zNPCRobotTank* tank = (zNPCRobotTank*)owner;
        if (tank->ShouldTurnToFace()) {
            turn_to_face_pos(xEntGetPos(target), dt, tank->GetTurnSpeed());
        }

        if (numSheets > 0 && owner->model->Anim->Single->Time >= 2.05f) {
            xVec3 dir, targetPos;
            xVec3Copy(&targetPos, &target->frame->mat.pos);
            targetPos.y += 0.5f;
            dir.Sub(targetPos, handMat.pos);
            dir.NormalizeSafe();
            sheets[numSheets - 1]->FlyAway(dir);
            numSheets--;
        }
    }
}

bool zNPCRobotTankIdleToNoticeTest(xEnt* owner, behavior*, behavior*)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    if (!tank->CanDetect()) {
        return false;
    }
    return CheckForPlayerInRange2(owner, xsqr(tank->GetDetectionRadius())) != NULL;
}

void zNPCRobotTankIdle::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "BU_L_Wait01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCRobotTankIdle::setup()
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    F32 radius;
    tank->GetParameter("Detection Radius", &radius, 30.0f);
    tank->SetDetectionRadius(radius);
}

void zNPCRobotTankIdle::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState("BU_L_Wait01", 0.0f, NULL)) {
        setAnimState("BU_L_Wait01", 0.3f, NULL);
    }
}

bool zNPCRobotTankNoticeToCombatIdleTest(xEnt*, behavior* current, behavior*)
{
    if (current->inAnimState("NT_S_Notice", 0.0f, NULL) && current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

void zNPCRobotTankNotice::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "NT_S_Notice", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCRobotTankNotice::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState("NT_S_Notice", 0.0f, NULL)) {
        setAnimState("NT_S_Notice", 0.3f, NULL);
    }
}

bool zNPCRobotTankCombatIdleToPreDeathTest(xEnt* owner, behavior*, behavior*)
{
    return ((zNPCCommon*)owner)->get_combat()->currentHitPoints <= 0;
}

bool zNPCRobotTankCombatIdleToMoveToTest(xEnt* owner, behavior*, behavior*)
{
    return ((zNPCRobotTank*)owner)->IsInTransit();
}

bool zNPCRobotTankCombatIdleToProneTest(xEnt* owner, behavior*, behavior*)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    F32 maxHitPoints = tank->get_combat()->maximumHitPoints;
    return tank->GetAccumulatedStandingDamage() / maxHitPoints >= 0.2f;
}

bool zNPCRobotTankCombatIdleToMeleeAttackTest(xEnt* owner, behavior*, behavior* next)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    if (!tank->CanAttack()) {
        return false;
    }

    F32 dist2;
    if (FindClosestPlayer(owner, &dist2) && dist2 <= xsqr(6.0f)) {
        ((zNPCRobotTankMeleeAttack*)next)->SetIsSpinAttack(true);
        return true;
    }

    if (tank->attackPattern.GetCurrentAction() == ezTankAction_Melee) {
        ((zNPCRobotTankMeleeAttack*)next)->SetIsSpinAttack(false);
        return true;
    }

    return false;
}

bool zNPCRobotTankCombatIdleToThrowAttackTest(xEnt* owner, behavior*, behavior*)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    if (!tank->CanAttack()) {
        return false;
    }
    if (tank->attackPattern.GetCurrentAction() == ezTankAction_Throw) {
        return true;
    }
    return false;
}

bool zNPCRobotTankCombatIdleToTauntTest(xEnt* owner, behavior*, behavior*)
{
    if (((zNPCRobotTank*)owner)->attackPattern.GetCurrentAction() == ezTankAction_Taunt) {
        return true;
    }
    return false;
}

bool zNPCRobotTankCombatIdleToLongTauntTest(xEnt* owner, behavior*, behavior*)
{
    if (((zNPCRobotTank*)owner)->attackPattern.GetCurrentAction() == ezTankAction_LongTaunt) {
        return true;
    }
    return false;
}

void zNPCRobotTankCombatIdle::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "BU_T_Alert01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCRobotTankCombatIdle::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState("BU_T_Alert01", 0.0f, NULL)) {
        setAnimState("BU_T_Alert01", 0.3f, NULL);
    }
    UpdateTarget();
}

void zNPCRobotTankCombatIdle::UpdateTarget()
{
    target = FindClosestPlayer(owner, NULL);
    targetTimer = 0.0f;
    idleTimer = 0.0f;
}

void zNPCRobotTankCombatIdle::updateBehavior(F32 dt)
{
    targetTimer += dt;
    idleTimer += dt;
    if (targetTimer >= 3.0f || (target && ((zPlayer*)target)->Get_defeated())) {
        UpdateTarget();
    }

    if (target) {
        zNPCRobotTank* tank = (zNPCRobotTank*)owner;
        if (tank->ShouldTurnToFace()) {
            turn_to_face_pos(xEntGetPos(target), dt, tank->GetTurnSpeed());
        }
    }
}

bool zNPCRobotTankMoveToToCombatIdleTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCRobotTankMoveTo*)current)->HaveArrived();
}

void zNPCRobotTankMoveTo::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "SA_L_Walk01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SA_L_ShuffleL", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SA_L_ShuffleR", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SA_L_ShuffleB", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCRobotTankMoveTo::setup()
{
    move::setup();
}

void zNPCRobotTankMoveTo::enterBehavior(const zNPCCommonBehavior*)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    xVec3Copy(&dest, tank->GetMoveToDest());
    xVec3 toDest;
    toDest.Sub(dest, tank->frame->mat.pos);
    moveType = tank->moveType;

    switch (moveType) {
    case 0:
        setAnimState("SA_L_Walk01", 0.3f, NULL);
        break;
    case 1:
        setAnimState("SA_L_ShuffleB", 0.3f, NULL);
        break;
    case 2:
        setAnimState("SA_L_ShuffleL", 0.3f, NULL);
        break;
    case 3:
        setAnimState("SA_L_ShuffleR", 0.3f, NULL);
        break;
    default:
        setAnimState("SA_L_Walk01", 0.3f, NULL);
        break;
    }

    arrived = false;
}

void zNPCRobotTankMoveTo::updateBehavior(F32 dt)
{
    xVec3 toDest;
    toDest.Sub(dest, owner->frame->mat.pos);
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    if (toDest.length2() <= xsqr(0.4f)) {
        arrived = true;
        tank->InTransitOff();
        zEntEvent(tank, tank->moveToSender, eEventArrive);
    }

    if (!arrived) {
        xVec3 facing;
        switch (moveType) {
        case 0:
            xVec3Copy(&facing, &owner->frame->mat.at);
            break;
        case 1:
            xVec3Copy(&facing, &owner->frame->mat.at);
            facing.Negate();
            break;
        case 2:
            xVec3Copy(&facing, &owner->frame->mat.right);
            break;
        case 3:
            xVec3Copy(&facing, &owner->frame->mat.right);
            facing.Negate();
            break;
        }
        apply_angle_diff(get_angle_difference(&facing, &toDest), dt, ((zNPCRobotTank*)owner)->GetTurnSpeed());
    }
}

bool zNPCRobotTankMoveTo::CanBeFrozen()
{
    return !((zNPCRobotTank*)owner)->IsBoss();
}

bool zNPCRobotTankFrozenToCombatIdleTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCRobotTankFrozen*)current)->FreezeDone();
}

void zNPCRobotTankFrozen::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "FR_T_Begin01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "FR_T_Cycle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "TH_T_Thaw", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewTransition(table, "FR_T_Begin01", "FR_T_Cycle01", NULL, anSetStateFrozen, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
}

void zNPCRobotTankFrozen::setup()
{
    thawTime = owner->GetThawTime();
    thawShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash("ice_thaw_tank"));
}

F32 zNPCRobotTankFrozen::GetAIHelperHintSafeDistance()
{
    if (state == 1) {
        return 0.0f;
    }
    return 7.0f;
}

bool zNPCRobotTankFrozen::DamageTransitionAllowable()
{
    if (state == 1 && !forceThaw) {
        return true;
    }
    return false;
}

void zNPCRobotTankFrozen::enterBehavior(const zNPCCommonBehavior* prev_behavior)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    tank->ResetAccumulatedStandingDamage();
    if (tank->IsProne()) {
        setAnimState("FR_T_Cycle01", 0.3f, NULL);
        state = 1;
        tank->SetReturnToThis(this);
        timer = 0.0f;
        forceThaw = false;
    } else if (prev_behavior != owner->manager.getFrozenDamageBehavior() ||
               (prev_behavior == owner->manager.getFrozenDamageBehavior() && !tank->IsFrozen())) {
        setAnimState("FR_T_Begin01", 0.3f, NULL);
        state = 0;
        tank->SetReturnToThis(this);
        timer = 0.0f;
        forceThaw = false;
    } else {
        state = 1;
        setAnimState("FR_T_Cycle01", 0.3f, NULL);
        tank->SetReturnToThis(this);
        if (!forceThaw) {
            timer += tank->frozenDamageTime;
        }
    }

    owner->shakeModelDisp.assign(0.0f);
    shakeDir = 1.0f;
    tank->frozenDamageTime = 0.0f;
}

void zNPCRobotTankFrozen::updateBehavior(F32 dt)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    timer += dt;

    switch (state) {
    case 0:
        if (timer >= 1.0f) {
            zFXFreezeNPC::Thaw(owner, 1);
        } else {
            zFXFreezeNPC::Freeze(owner, 1.0f, 1);
        }
        if (timer >= 2.0f) {
            state = 1;
            timer = 0.0f;
        }
        break;
    case 1:
        if (timer >= thawTime) {
            state = 2;
            setAnimState("TH_T_Thaw", 0.3f, NULL);
            tank->thawing = true;
            owner->StartRumble(ezNPCRT_Small, &owner->frame->mat.pos);
            tank->ShatterBodyIce();
        } else {
            if (thawTime - timer <= 2.5f && thawShrapnel) {
                thawShrapnel->initCB(thawShrapnel, owner->model, NULL, NULL, NULL);
            }
            if (thawTime - timer <= 3.0f) {
                forceThaw = true;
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
            timer = 0.0f;
            forceThaw = false;
            tank->SetReturnToThis(NULL);
        }
        break;
    case 3:
        break;
    }
}

void zNPCRobotTankFrozen::exitBehavior()
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    tank->attackPattern.ResetAction();
    if (state == 3) {
        tank->shakeModelDisp.assign(0.0f);
    }
}

void zNPCRobotTankFrozen::ForceThaw()
{
    if (state == 1 && thawTime - timer > 3.0f) {
        timer = thawTime - 3.0f;
        forceThaw = true;
    }
}

U32 zNPCRobotTankFrozen::SetStateFrozen(xAnimTransition*, xAnimSingle*)
{
    state = 1;
    owner->StartRumble(ezNPCRT_Large, &owner->frame->mat.pos);
    timer = 0.0f;
    return 0;
}

bool zNPCRobotTankFrozen::FrozenTimeUp()
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    return (state == 1 && thawTime - timer - tank->frozenDamageTime <= 3.0f) || forceThaw;
}

bool zNPCRobotTankDamageToPreDeathTest(xEnt* owner, behavior* current, behavior*)
{
    zNPCCommon* npc = (zNPCCommon*)owner;
    return ((zNPCRobotTankDamage*)current)->DamageDone() && npc->get_combat()->currentHitPoints <= 0;
}

bool zNPCRobotTankDamageToCombatIdleTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCRobotTankDamage*)current)->ToCombatIdle();
}

bool zNPCRobotTankDamageToFrozenTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCRobotTankDamage*)current)->ToFrozen();
}

bool zNPCRobotTankDamageToProneTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCRobotTankDamage*)current)->ToProne();
}

void zNPCRobotTankDamage::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "TD_T_Hit01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zNPCRobotTankChooseDamageAnim);
    xAnimTableNewState(table, "PD_T_Hit01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, zNPCRobotTankChooseDamageAnim);
}

void zNPCRobotTankDamage::enterBehavior(const zNPCCommonBehavior*)
{
    switch (damageType) {
    case 0:
        setAnimState(xStrHash("TD_T_Hit01"), 0.3f, NULL);
        break;
    case 1:
    case 2:
        setAnimState(xStrHash("PD_T_Hit01"), 0.3f, NULL);
        break;
    }
}

void zNPCRobotTankDamage::updateBehavior(F32 dt)
{
    ((zNPCRobotTank*)owner)->frozenDamageTime += dt;
}

void zNPCRobotTankDamage::ModifyDamage(zCombatDamageInfo& damageInfo)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    zCombat* combat = tank->get_combat();

    if (damageInfo.source == zHS_THROW) {
        damageInfo.target = zHT_CRITICAL;
    }

    switch (damageType) {
    case 1:
        switch (damageInfo.source) {
        case zHS_NUKE_MRI:
        case zHS_NUKE_FRO:
            if (tank->IgnoringNuke()) {
                damageInfo.damage = 0;
            } else if (!tank->IsBoss()) {
                damageInfo.damage = combat->currentHitPoints;
            }
            break;
        case zHS_THROW:
            damageInfo.damage = 2.0f * damageInfo.damage;
            break;
        case zHS_PROJECTILE:
            break;
        }
        break;
    case 2:
        switch (damageInfo.source) {
        case zHS_NUKE_MRI:
        case zHS_NUKE_FRO:
            if (tank->IgnoringNuke()) {
                damageInfo.damage = 0;
            } else if (!tank->IsBoss()) {
                damageInfo.damage = combat->currentHitPoints;
            }
            break;
        case zHS_THROW:
            damageInfo.damage = 2.0f * damageInfo.damage;
            break;
        case zHS_PROJECTILE:
            break;
        }
        break;
    case 0:
        if (tank->IsInTransit()) {
            if (damageInfo.source != zHS_NUKE_MRI && damageInfo.source != zHS_NUKE_FRO) {
                damageInfo.damage = 0;
            } else if (tank->IgnoringNuke()) {
                damageInfo.damage = 0;
            }
        } else {
            if (tank->IgnoringNuke() && (damageInfo.source == zHS_NUKE_MRI || damageInfo.source == zHS_NUKE_FRO)) {
                damageInfo.damage = 0;
            }
            damageInfo.damage = 0.5f * damageInfo.damage;
            if (damageInfo.source == zHS_THROW) {
                damageInfo.damage = 4.0f * damageInfo.damage;
            }
        }
        break;
    }

    if (damageInfo.target == zHT_CRITICAL) {
        damageInfo.damage = 2.0f * damageInfo.damage;
    }

    if (tank->IsBoss()) {
        S16 hitPoints = combat->currentHitPoints;
        S16 newHitPoints = hitPoints - damageInfo.damage;
        S16 quarter = combat->maximumHitPoints / 4;
        if (hitPoints > quarter * 3 && newHitPoints < quarter * 3) {
            damageInfo.damage = hitPoints - quarter * 3;
        } else if (hitPoints > quarter * 2 && newHitPoints < quarter * 2) {
            damageInfo.damage = hitPoints - quarter * 2;
        } else if (hitPoints > quarter && newHitPoints < quarter) {
            damageInfo.damage = hitPoints - quarter;
        }
    }
}

bool zNPCRobotTankDamage::damage(zCombatDamageInfo& damageInfo)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    if (!tank->canTakeDamage) {
        damageInfo.damage = 0;
        return false;
    }

    bool ignoringNuke = tank->IgnoringNuke();
    if (tank->IsFrozen()) {
        damageType = 1;
    } else if (tank->IsProne()) {
        damageType = 2;
    } else {
        damageType = 0;
        if (!ignoringNuke && (damageInfo.source == zHS_NUKE_MRI || damageInfo.source == zHS_NUKE_FRO)) {
            tank->AddToAccumulatedStandingDamage(1000000000);
        }
    }

    ModifyDamage(damageInfo);

    if (damageInfo.damage > 0) {
        tank->EmitHitSpark(damageInfo.hitLocation);
    }

    if (!ignoringNuke && (damageInfo.source == zHS_NUKE_MRI || damageInfo.source == zHS_NUKE_FRO)) {
        tank->ResetIgnoreNukeTimer();
        tank->LaunchNukeHitShrapnel();
    }

    if (damageType == 0) {
        tank->AddToAccumulatedStandingDamage(damageInfo.damage);
    }

    if (damageType == 1 && tank->get_combat()->currentHitPoints - damageInfo.damage <= 0) {
        zFXFreezeNPC::Thaw(owner, 1);
    }

    if (damageType == 0) {
        if (damageInfo.source == zHS_NUKE_MRI || damageInfo.source == zHS_NUKE_FRO) {
            if (ignoringNuke) {
                return false;
            }
        } else {
            if (damageInfo.source == zHS_THROW) {
                return true;
            }
            return false;
        }
    } else if (ignoringNuke && (damageInfo.source == zHS_NUKE_MRI || damageInfo.source == zHS_NUKE_FRO)) {
        return false;
    }
    return true;
}

bool zNPCRobotTankDamage::DamageTransitionAllowable()
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    if (tank->IsFrozen()) {
        return !tank->FrozenTimeUp();
    }
    if (tank->IsProne()) {
        if (tank->model->Anim->Single->Time <= 0.3f) {
            return false;
        }
        return !tank->ProneTimeUp();
    }
    return true;
}

bool zNPCRobotTankProneToCombatIdleTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCRobotTankProne*)current)->ProneDone();
}

void zNPCRobotTankProne::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "PO_T_Begin01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "PO_T_Prone01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "PO_T_Recover01", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewTransition(table, "PO_T_Begin01", "PO_T_Prone01", NULL, anProneAnimChange, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
}

void zNPCRobotTankProne::enterBehavior(const zNPCCommonBehavior* prev_behavior)
{
    proneTime = 15.0f;
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    tank->ResetAccumulatedStandingDamage();
    if (prev_behavior != owner->manager.getFrozenDamageBehavior()) {
        setAnimState(xStrHash("PO_T_Begin01"), 0.3f, NULL);
        timer = 0.0f;
        tank->SetReturnToThis(this);
        recovering = false;
        forceRecover = false;
    } else {
        setAnimState(xStrHash("PO_T_Prone01"), 0.3f, NULL);
        timer += tank->frozenDamageTime;
    }
    tank->frozenDamageTime = 0.0f;
}

void zNPCRobotTankProne::updateBehavior(F32 dt)
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    if (inAnimState(xStrHash("PO_T_Prone01"), 0.0f, NULL)) {
        timer += dt;
    }
    if (timer >= proneTime && !recovering) {
        setAnimState(xStrHash("PO_T_Recover01"), 0.3f, NULL);
        recovering = true;
    }
    if (recovering && hasAnimEnded(NULL)) {
        tank->SetReturnToThis(NULL);
    }
}

void zNPCRobotTankProne::exitBehavior()
{
    ((zNPCRobotTank*)owner)->attackPattern.ResetAction();
}

void zNPCRobotTankProne::ForceRecover()
{
    timer = proneTime;
    forceRecover = true;
}

bool zNPCRobotTankProne::DamageTransitionAllowable()
{
    return inAnimState(xStrHash("PO_T_Prone01"), 0.0f, NULL);
}

U32 zNPCRobotTankProne::ProneAnimChange(xAnimTransition*, xAnimSingle*)
{
    owner->StartRumble(ezNPCRT_Large, &owner->frame->mat.pos);
    return 0;
}

bool zNPCRobotTankProne::ProneTimeUp()
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    return (!recovering && proneTime - timer - tank->frozenDamageTime <= 0.0f) || forceRecover;
}

bool zNPCRobotTankPreDeathToDeathTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCRobotTankPreDeath*)current)->PreDeathDone();
}

void zNPCRobotTankPreDeath::setup()
{
    deathShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash("tank_death_shrapnel"));
    thawShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash("ice_thaw_tank"));
}

void zNPCRobotTankPreDeath::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState(xStrHash("PO_T_Prone01"), 0.0f, NULL) && !inAnimState(xStrHash("FR_T_Cycle01"), 0.0f, NULL)) {
        setAnimState(xStrHash("PO_T_Prone01"), 0.3f, NULL);
    }

    xVec3 velocity = { 0.0f, 0.0f, 0.0f };
    if (deathShrapnel) {
        deathShrapnel->initCB(deathShrapnel, owner->model, NULL, &velocity, NULL);
    }
    timer = 0.25f;
}

void zNPCRobotTankPreDeath::updateBehavior(F32 dt)
{
    timer -= dt;
}

void zNPCRobotTankPreDeath::exitBehavior()
{
    zNPCRobotTank* tank = (zNPCRobotTank*)owner;
    if (tank->IsFrozen()) {
        tank->ShatterBodyIce();
        if (thawShrapnel) {
            xVec3 velocity = { 0.0f, 0.0f, 0.0f };
            thawShrapnel->initCB(thawShrapnel, owner->model, NULL, &velocity, NULL);
        }
    }
    if (sFXBossBrain) {
        sFXBossBrain->Off();
        sFXBossBrain = NULL;
    }
}

zNPCRobotTank::zNPCRobotTank()
{
    idleState = NULL;
    deathState = NULL;
    noticeState = NULL;
    combatIdleState = NULL;
    meleeAttackState = NULL;
    throwAttackState = NULL;
    tauntState = NULL;
    // BUG: longTauntState is never set to NULL
    moveToState = NULL;
    frozenState = NULL;
    damageState = NULL;
    proneState = NULL;
    preDeathState = NULL;
}

void zNPCRobotTank::init(zNPCInstance* init_inst)
{
    zNPCCommon::init(init_inst);
    manager.createTransientStack(4);
    BuildStateMachine();
    SetDefaultAndEventStates();
    SetCombat();
    SetVariantFlags();

    turnSpeed = 4.1887903f;
    steamEmitted = 0.0f;

    hammerShockwave.maxTime = 0.4f;
    hammerShockwave.maxScale.assign(18.0f, 25.0f, 18.0f);
    hammerShockwave.modelFile = xModelFindAtomic(HASH_fx_tank_shock);
    hammerShockwave.surface = (xSurface*)xSTFindAsset(xStrHash("TEMP_SHOCKWAVE_SURF"));

    static const xDecal::curve_node slamDecalCurve[4] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f } },
        { 0.03f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
    };

    memset(&slamDecal, 0, sizeof(slamDecal));
    slamDecalResponseCurve.reset(6, slamDecalCurve, ARRAY_LENGTH(slamDecalCurve));

    slamDecal.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
    slamDecal.blend_mode = xDecal::BLEND_MODE_AVERAGE;
    slamDecal.uv[0].assign(0.0f, 0.0f);
    slamDecal.uv[1].assign(1.0f, 1.0f);
    slamDecal.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_tank_slam"));
    slamDecal.curve = &slamDecalResponseCurve;
    slamDecal.life = 5.0f;
    slamDecal.max_dist = 5.0f;
    slamDecal.size.assign(3.0f, 3.0f);

    if (IsBoss()) {
        damageStateShrapnel[0] = (zShrapnelAsset*)xSTFindAsset(xStrHash("tank_damage_state_zero_shrapnel"));
    } else {
        damageStateShrapnel[0] = NULL;
    }
    damageStateShrapnel[1] = (zShrapnelAsset*)xSTFindAsset(xStrHash("tank_damage_state_one_shrapnel"));
    damageStateShrapnel[2] = (zShrapnelAsset*)xSTFindAsset(xStrHash("tank_damage_state_two_shrapnel"));
    nukeHitShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash("tank_nuke_hit_shrapnel"));

    bodyIcicles.Init(this);
    bodyFrost.Init(this);

    iceShatterShrapnel = (zShrapnelAsset*)xSTFindAsset(HASH_ice_shatter_tank_body);

    zNPCAsset* asset = inst->get_npc_asset();

    xLightKit* lightKit = NULL;

    zEnv* zen = globals.sceneCur->zen;
    xEnvAsset* easset = zen->easset;

    if (easset->objectLightKit) {
        lightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
    }

    if (!lightKit && easset->bspLightKit) {
        lightKit = (xLightKit*)xSTFindAsset(easset->bspLightKit);
    }

    if (asset->lightKitID) {
        lightKit = (xLightKit*)xSTFindAsset(asset->lightKitID);
    }

    if (IsBoss()) {
        for (S32 i = 0; i < MAX_TANK_DAMAGE_MODELS; i++) {
            damageModels[0][i] = xModelInstanceAlloc((RpAtomic*)xSTFindAsset(sEliteDamageModelIDs[i]), NULL, 0);
            damageModels[0][i]->modelID = sEliteDamageModelIDs[i];
            xModelSetLightKit(damageModels[0][i], lightKit, 0.0f);

            if (i < 2) {
                damageModels[1][i] = xModelInstanceAlloc((RpAtomic*)xSTFindAsset(sEliteDamageModelIDs[i + MAX_TANK_DAMAGE_MODELS]), NULL, 0);
                damageModels[1][i]->modelID = sEliteDamageModelIDs[i + MAX_TANK_DAMAGE_MODELS];
                xModelSetLightKit(damageModels[1][i], lightKit, 0.0f);
            }

            damageModelBones[i] = sDamageModelBones[i];
        }

        RpAtomic* headAtomic = (RpAtomic*)xSTFindAsset(HASH_boss_crust_head);
        RpAtomic* domeAtomic = (RpAtomic*)xSTFindAsset(HASH_boss_crust_dome);

        headModel = xModelInstanceAlloc(headAtomic, NULL, 0);
        headModel->modelID = HASH_boss_crust_head;
        xModelSetLightKit(headModel, lightKit, 0.0f);

        domeModel = xModelInstanceAlloc(domeAtomic, NULL, 0);
        domeModel->modelID = HASH_boss_crust_dome;
        xModelSetLightKit(domeModel, lightKit, 0.0f);

        if (IsBoss()) {
            sFXBossBrain = (zFXBossBrain*)zSceneFindObject(HASH_BOSS_BRAIN_EFFECT);
        }
    } else {
        for (S32 i = 0; i < 2; i++) {
            damageModels[0][i] = xModelInstanceAlloc((RpAtomic*)xSTFindAsset(sRegDamageModelIDs[i]), NULL, 0);
            damageModels[0][i]->modelID = sRegDamageModelIDs[i];
            xModelSetLightKit(damageModels[0][i], lightKit, 0.0f);
            damageModelBones[i] = sDamageModelBones[i];
        }

        domeModel = NULL;
        headModel = NULL;
    }
}

void zNPCRobotTank::reset()
{
    zNPCCommon::reset();
    ResetAccumulatedStandingDamage();
    damageLevel = 0;
    returnToThis = NULL;
    inTransit = false;
    ignoreNukeTimer = 0.0f;
    smokeEmitted = 0.0f;
    steamEmitted = 0.0f;
    canTakeDamage = true;
    moveToSender = NULL;
    attackPattern.SetPattern(((zNPCAssetRobotTank*)get_instance()->get_npc_asset())->attackPattern);
    thawDelay = 0.0f;
    thawing = false;
    frozenDamageTime = 0.0f;

    for (S32 i = 0; i < MAX_TANK_SPARKS; i++) {
        sparks[i].time = 0.0f;
    }

    hitSparkTime = 0.0f;

    for (S32 i = 0; i < MAX_TANK_BURST_SPARKS; i++) {
        burstSparkTimers[i] = 0.0f;
    }

    zFXFreezeNPC::Release(this, 1);
    bodyIcicles.Shatter();
    bodyFrost.Shatter();

    if (sFXBossBrain && IsBoss()) {
        sFXBossBrain->AttachTo(this, 23);
        sFXBossBrain->On();
    }
}

void zNPCRobotTank::SetCombat()
{
    zNPCCombatInitData* combatData = GetCombatData();
    if (combatData) {
        S32 hitPoints = GetMaxHitPoints();
        F32 scale = 1.0f;
        GetParameter("Scale", &scale, 1.0f);
        char prefix[128] = "";
        zNPCCombatSetCombat(this, id, prefix, combatData, asset->modelInfoID, hitPoints, scale);
    }
}

static void SetUpCombatAttacks()
{
    sRobotTankCombatAttack[0].state = xStrHash("RA_T_Spin");
    sRobotTankCombatAttack[0].attackStart = 0.0f;
    sRobotTankCombatAttack[0].attackEnd = 10.0f;
    sRobotTankCombatAttack[0].attackRadius = 2.0f;
    sRobotTankCombatAttack[0].damage = 24;
    sRobotTankCombatAttack[0].source = zHS_ENEMY_FLYBACK;
    sRobotTankCombatAttack[0].velocityAway = 25.0f;
    sRobotTankCombatAttack[0].velocityUp = 10.0f;
    sRobotTankCombatAttack[0].hitBones[0].bone = 6;
    sRobotTankCombatAttack[0].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[0].hitBones[1].bone = 7;
    sRobotTankCombatAttack[0].hitBones[1].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[0].hitBones[2].bone = 8;
    sRobotTankCombatAttack[0].hitBones[2].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[0].hitBones[3].bone = 9;
    sRobotTankCombatAttack[0].hitBones[3].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sRobotTankCombatAttack[1].state = xStrHash("TH_T_Thaw");
    sRobotTankCombatAttack[1].attackStart = 0.0f;
    sRobotTankCombatAttack[1].attackEnd = 10.0f;
    sRobotTankCombatAttack[1].attackRadius = 2.0f;
    sRobotTankCombatAttack[1].damage = 24;
    sRobotTankCombatAttack[1].source = zHS_ENEMY_FLYBACK;
    sRobotTankCombatAttack[1].velocityAway = 25.0f;
    sRobotTankCombatAttack[1].velocityUp = 10.0f;
    sRobotTankCombatAttack[1].hitBones[0].bone = 6;
    sRobotTankCombatAttack[1].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[1].hitBones[1].bone = 7;
    sRobotTankCombatAttack[1].hitBones[1].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[1].hitBones[2].bone = 8;
    sRobotTankCombatAttack[1].hitBones[2].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[1].hitBones[3].bone = 9;
    sRobotTankCombatAttack[1].hitBones[3].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sRobotTankCombatAttack[2].state = xStrHash("TA_T_Throw01");
    sRobotTankCombatAttack[2].attackStart = 0.0f;
    sRobotTankCombatAttack[2].attackEnd = 10.0f;
    sRobotTankCombatAttack[2].attackRadius = 2.0f;
    sRobotTankCombatAttack[2].damage = 24;
    sRobotTankCombatAttack[2].source = zHS_ENEMY_FLYBACK;
    sRobotTankCombatAttack[2].velocityAway = 25.0f;
    sRobotTankCombatAttack[2].velocityUp = 10.0f;
    sRobotTankCombatAttack[2].hitBones[0].bone = 6;
    sRobotTankCombatAttack[2].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[2].hitBones[1].bone = 7;
    sRobotTankCombatAttack[2].hitBones[1].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[2].hitBones[2].bone = 8;
    sRobotTankCombatAttack[2].hitBones[2].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[2].hitBones[3].bone = 9;
    sRobotTankCombatAttack[2].hitBones[3].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sRobotTankCombatAttack[3].state = xStrHash("PO_T_Recover01");
    sRobotTankCombatAttack[3].attackStart = 0.0f;
    sRobotTankCombatAttack[3].attackEnd = 10.0f;
    sRobotTankCombatAttack[3].attackRadius = 2.0f;
    sRobotTankCombatAttack[3].damage = 24;
    sRobotTankCombatAttack[3].source = zHS_ENEMY_FLYBACK;
    sRobotTankCombatAttack[3].velocityAway = 25.0f;
    sRobotTankCombatAttack[3].velocityUp = 10.0f;
    sRobotTankCombatAttack[3].hitBones[0].bone = 6;
    sRobotTankCombatAttack[3].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[3].hitBones[1].bone = 7;
    sRobotTankCombatAttack[3].hitBones[1].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[3].hitBones[2].bone = 8;
    sRobotTankCombatAttack[3].hitBones[2].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankCombatAttack[3].hitBones[3].bone = 9;
    sRobotTankCombatAttack[3].hitBones[3].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sRobotTankEliteCombatAttack[0].state = xStrHash("RA_T_Spin");
    sRobotTankEliteCombatAttack[0].attackStart = 0.0f;
    sRobotTankEliteCombatAttack[0].attackEnd = 10.0f;
    sRobotTankEliteCombatAttack[0].attackRadius = 2.0f;
    sRobotTankEliteCombatAttack[0].damage = 30;
    sRobotTankEliteCombatAttack[0].source = zHS_ENEMY_FLYBACK;
    sRobotTankEliteCombatAttack[0].velocityAway = 25.0f;
    sRobotTankEliteCombatAttack[0].velocityUp = 10.0f;
    sRobotTankEliteCombatAttack[0].hitBones[0].bone = 6;
    sRobotTankEliteCombatAttack[0].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[0].hitBones[1].bone = 7;
    sRobotTankEliteCombatAttack[0].hitBones[1].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[0].hitBones[2].bone = 8;
    sRobotTankEliteCombatAttack[0].hitBones[2].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[0].hitBones[3].bone = 9;
    sRobotTankEliteCombatAttack[0].hitBones[3].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sRobotTankEliteCombatAttack[1].state = xStrHash("TH_T_Thaw");
    sRobotTankEliteCombatAttack[1].attackStart = 0.0f;
    sRobotTankEliteCombatAttack[1].attackEnd = 10.0f;
    sRobotTankEliteCombatAttack[1].attackRadius = 2.0f;
    sRobotTankEliteCombatAttack[1].damage = 30;
    sRobotTankEliteCombatAttack[1].source = zHS_ENEMY_FLYBACK;
    sRobotTankEliteCombatAttack[1].velocityAway = 25.0f;
    sRobotTankEliteCombatAttack[1].velocityUp = 10.0f;
    sRobotTankEliteCombatAttack[1].hitBones[0].bone = 6;
    sRobotTankEliteCombatAttack[1].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[1].hitBones[1].bone = 7;
    sRobotTankEliteCombatAttack[1].hitBones[1].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[1].hitBones[2].bone = 8;
    sRobotTankEliteCombatAttack[1].hitBones[2].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[1].hitBones[3].bone = 9;
    sRobotTankEliteCombatAttack[1].hitBones[3].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sRobotTankEliteCombatAttack[2].state = xStrHash("TA_T_Throw01");
    sRobotTankEliteCombatAttack[2].attackStart = 0.0f;
    sRobotTankEliteCombatAttack[2].attackEnd = 10.0f;
    sRobotTankEliteCombatAttack[2].attackRadius = 2.0f;
    sRobotTankEliteCombatAttack[2].damage = 30;
    sRobotTankEliteCombatAttack[2].source = zHS_ENEMY_FLYBACK;
    sRobotTankEliteCombatAttack[2].velocityAway = 25.0f;
    sRobotTankEliteCombatAttack[2].velocityUp = 10.0f;
    sRobotTankEliteCombatAttack[2].hitBones[0].bone = 6;
    sRobotTankEliteCombatAttack[2].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[2].hitBones[1].bone = 7;
    sRobotTankEliteCombatAttack[2].hitBones[1].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[2].hitBones[2].bone = 8;
    sRobotTankEliteCombatAttack[2].hitBones[2].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[2].hitBones[3].bone = 9;
    sRobotTankEliteCombatAttack[2].hitBones[3].boneOffset.assign(0.0f, 0.0f, 0.0f);

    sRobotTankEliteCombatAttack[3].state = xStrHash("PO_T_Recover01");
    sRobotTankEliteCombatAttack[3].attackStart = 0.0f;
    sRobotTankEliteCombatAttack[3].attackEnd = 10.0f;
    sRobotTankEliteCombatAttack[3].attackRadius = 2.0f;
    sRobotTankEliteCombatAttack[3].damage = 30;
    sRobotTankEliteCombatAttack[3].source = zHS_ENEMY_FLYBACK;
    sRobotTankEliteCombatAttack[3].velocityAway = 25.0f;
    sRobotTankEliteCombatAttack[3].velocityUp = 10.0f;
    sRobotTankEliteCombatAttack[3].hitBones[0].bone = 6;
    sRobotTankEliteCombatAttack[3].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[3].hitBones[1].bone = 7;
    sRobotTankEliteCombatAttack[3].hitBones[1].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[3].hitBones[2].bone = 8;
    sRobotTankEliteCombatAttack[3].hitBones[2].boneOffset.assign(0.0f, 0.0f, 0.0f);
    sRobotTankEliteCombatAttack[3].hitBones[3].bone = 9;
    sRobotTankEliteCombatAttack[3].hitBones[3].boneOffset.assign(0.0f, 0.0f, 0.0f);
}

zNPCCombatInitData* zNPCRobotTank::GetCombatData()
{
    return IsBoss() ? &sRobotTankEliteCombatInitData : &sRobotTankCombatInitData;
}

void zNPCRobotTank::create_anim_table(xAnimTable* table)
{
    zNPCRobotTankIdle::create_anim_table(table);
    zNPCRobotTankNotice::create_anim_table(table);
    zNPCRobotTankCombatIdle::create_anim_table(table);
    zNPCRobotTankMeleeAttack::create_anim_table(table);
    zNPCRobotTankThrowAttack::create_anim_table(table);
    zNPCRobotTankTaunt::create_anim_table(table);
    zNPCRobotTankLongTaunt::create_anim_table(table);
    zNPCRobotTankMoveTo::create_anim_table(table);
    zNPCRobotTankFrozen::create_anim_table(table);
    zNPCRobotTankDamage::create_anim_table(table);
    zNPCRobotTankProne::create_anim_table(table);
    zNPCCommon::create_anim_table(table);
}

void zNPCRobotTank::InitCombatAttacks()
{
    SetUpCombatAttacks();
    ResetHitReactionTable(NPC_TYPE_ROBOTTANK, zHR_Damage, zHR_Damage);

    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_ICE_GLIDE_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_ICE_GLIDE_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_ICE_GLIDE_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_INCREDISLAM_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_INCREDISLAM_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_INCREDISLAM_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_LEDGE_UP] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_DODGE_ROLL_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_DODGE_ROLL_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_DODGE_ROLL_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_NUKE_MRI] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_NUKE_FRO] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Normal][zHS_THROW] = zHR_Damage;

    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_INCREDISLAM_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_INCREDISLAM_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_INCREDISLAM_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_LEDGE_UP] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_NUKE_MRI] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_NUKE_FRO] = zHR_Damage;
    hitReactionTable[NPC_TYPE_ROBOTTANK][zHRS_Frozen][zHS_THROW] = zHR_Damage;
}

bool zNPCRobotTank::systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    switch (to_event) {
    case eEventNPCMoveTo:
    case eEventNPCMoveToReset:
        xVec3Copy(&moveToDest, ((xMovePoint*)to_param_widget)->pos);
        moveToSender = to_param_widget;
        moveType = to_param[0];
        if (IsFrozen()) {
            frozenState->ForceThaw();
        }
        if (IsProne()) {
            proneState->ForceRecover();
        }
        InTransitOn();
        return true;

    case eEventNPCHalfHealth:
        ChangeDamageState(2);
        StartRumble(ezNPCRT_Tiny, &frame->mat.pos);
        return true;

    case eEventNPCQuarterHealth:
        ChangeDamageState(3);
        StartRumble(ezNPCRT_Small, &frame->mat.pos);
        return true;

    case eEventNPCThreeQuarterHealth:
        if (IsBoss()) {
            StartRumble(ezNPCRT_Tiny, &frame->mat.pos);
        }
        ChangeDamageState(1);
        return true;

    case eEventPlayerHit:
        if (zCombatGetActiveDamageInfo()) {
            return true;
        }
        return true;

    case eEventNPCPlayAnim:
        zAnimCustomPlay(to_param_widget_id, model, 0, false, 0.0f, 0.0f, 1.0f);
        return true;

    case eEventNPCEnterIdleSpawn:
        inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
        activate();
        manager.setBehavior(idleState);
        ExitingSpawnState();
        return true;

    case eEventNPCEnterCustomAnimSpawn:
    {
        inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
        activate();
        xEntShow(this);
        perception.ForceCompleteUpdate();
        perception.UpdateBasics(1.0f / 30.0f);
        perception.UpdateComplete(1.0f / 30.0f, false);
        manager.setBehavior(combatIdleState);

        zTransientNodeData transientData;
        transientData.contextDataPtr[0] = to_param_widget;
        transientData.contextDataS32[0] = 1;
        manager.PushTransient(playCustomTransient, &transientData);
        ExitingSpawnState();
        return true;
    }

    case eEventNPCEnterRunningSpawn:
        inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
        activate();
        xEntShow(this);
        perception.ForceCompleteUpdate();
        perception.UpdateBasics(1.0f / 30.0f);
        perception.UpdateComplete(1.0f / 30.0f, false);
        manager.setBehavior(combatIdleState);
        ExitingSpawnState();
        return true;

    case eEventNPCAttackPlayer:
        perception.ResetWidgetTarget();
        manager.setBehavior(combatIdleState);
        return true;

    case eEventNPCAttackWidget:
        return true;

    case eEventNPCAttackWidgetForever:
        return true;

    case eEventNPCCeaseToExist:
        manager.setBehavior(manager.getDeathBehavior());
        return true;

    case eEventNPCGotoIdle:
        manager.setBehavior(idleState);
        return true;

    case eEventNPCGotoCombatIdle:
        manager.setBehavior(combatIdleState);
        return true;

    case eEventNPCIsStuck:
        return true;

    case eEventNPCDeathDamage:
        manager.setBehavior(preDeathState);
        return true;

    case eEventNPCTankSetAttackPattern:
        attackPattern.SetPattern(to_param[0]);
        break;

    case eEventNPCRetreatToCover:
        break;
    }

    return zNPCCommon::systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
}

void zNPCRobotTank::BuildStateMachine()
{
    zNPC_ADD_BEHAVIOR(deathState, zNPCMeleeDeath);
    zNPC_ADD_BEHAVIOR(idleState, zNPCRobotTankIdle);
    zNPC_ADD_BEHAVIOR(combatIdleState, zNPCRobotTankCombatIdle);
    zNPC_ADD_BEHAVIOR(tauntState, zNPCRobotTankTaunt);
    zNPC_ADD_BEHAVIOR(longTauntState, zNPCRobotTankLongTaunt);
    zNPC_ADD_BEHAVIOR(frozenState, zNPCRobotTankFrozen);
    zNPC_ADD_BEHAVIOR(damageState, zNPCRobotTankDamage);
    zNPC_ADD_BEHAVIOR(noticeState, zNPCRobotTankNotice);
    zNPC_ADD_BEHAVIOR(moveToState, zNPCRobotTankMoveTo);
    zNPC_ADD_BEHAVIOR(meleeAttackState, zNPCRobotTankMeleeAttack);
    zNPC_ADD_BEHAVIOR(throwAttackState, zNPCRobotTankThrowAttack);
    zNPC_ADD_BEHAVIOR(proneState, zNPCRobotTankProne);
    zNPC_ADD_BEHAVIOR(preDeathState, zNPCRobotTankPreDeath);
    zNPCCommon::BuildStateMachine();

    idleState->addTest(noticeState, zNPCRobotTankIdleToNoticeTest, "zNPCRobotTankIdleToNoticeTest", 0.0f);
    noticeState->addTest(combatIdleState, zNPCRobotTankNoticeToCombatIdleTest, "zNPCRobotTankNoticeToCombatIdleTest", 0.0f);
    combatIdleState->addTest(preDeathState, zNPCRobotTankCombatIdleToPreDeathTest, "zNPCRobotTankCombatIdleToPreDeathTest", 0.0f);
    combatIdleState->addTest(proneState, zNPCRobotTankCombatIdleToProneTest, "zNPCRobotTankCombatIdleToProneTest", 0.0f);
    combatIdleState->addTest(moveToState, zNPCRobotTankCombatIdleToMoveToTest, "zNPCRobotTankCombatIdleToMoveToTest", 0.0f);
    combatIdleState->addTest(meleeAttackState, zNPCRobotTankCombatIdleToMeleeAttackTest, "zNPCRobotTankCombatIdleToMeleeAttackTest", 0.0f);
    combatIdleState->addTest(throwAttackState, zNPCRobotTankCombatIdleToThrowAttackTest, "zNPCRobotTankCombatIdleToThrowAttackTest", 0.0f);
    combatIdleState->addTest(tauntState, zNPCRobotTankCombatIdleToTauntTest, "zNPCRobotTankCombatIdleToTauntTest", 0.0f);
    combatIdleState->addTest(longTauntState, zNPCRobotTankCombatIdleToLongTauntTest, "zNPCRobotTankCombatIdleToLongTauntTest", 0.0f);
    meleeAttackState->setFlags(zBEHAVIORFLAG_Attack);
    meleeAttackState->addTest(combatIdleState, zNPCRobotTankMeleeAttackToCombatIdleTest, "zNPCRobotTankMeleeAttackToCombatIdleTest", 0.0f);
    frozenState->addTest(combatIdleState, zNPCRobotTankFrozenToCombatIdleTest, "zNPCRobotTankFrozenToCombatIdleTest", 0.0f);
    tauntState->addTest(combatIdleState, zNPCRobotTankTauntToCombatIdleTest, "zNPCRobotTankTauntToCombatIdleTest", 0.0f);
    longTauntState->addTest(combatIdleState, zNPCRobotTankLongTauntToCombatIdleTest, "zNPCRobotTankLongTauntToCombatIdleTest", 0.0f);
    proneState->addTest(combatIdleState, zNPCRobotTankProneToCombatIdleTest, "zNPCRobotTankProneToCombatIdleTest", 0.0f);
    moveToState->addTest(combatIdleState, zNPCRobotTankMoveToToCombatIdleTest, "zNPCRobotTankMoveToToCombatIdleTest", 0.0f);
    damageState->addTest(preDeathState, zNPCRobotTankDamageToPreDeathTest, "zNPCRobotTankDamageToPreDeathTest", 0.0f);
    damageState->addTest(combatIdleState, zNPCRobotTankDamageToCombatIdleTest, "zNPCRobotTankDamageToCombatIdleTest", 0.0f);
    damageState->addTest(frozenState, zNPCRobotTankDamageToFrozenTest, "zNPCRobotTankDamageToFrozenTest", 0.0f);
    damageState->addTest(proneState, zNPCRobotTankDamageToProneTest, "zNPCRobotTankDamageToProneTest", 0.0f);
    throwAttackState->setFlags(zBEHAVIORFLAG_Attack);
    throwAttackState->addTest(combatIdleState, zNPCRobotTankThrowAttackToCombatIdleTest, "zNPCRobotTankThrowAttackToCombatIdleTest", 0.0f);
    preDeathState->addTest(deathState, zNPCRobotTankPreDeathToDeathTest, "zNPCRobotTankPreDeathToDeathTest", 0.0f);
}

void zNPCRobotTank::update_npc(F32 dt)
{
    if (ignoreNukeTimer >= 0.0f) {
        ignoreNukeTimer -= dt;
    }

    zNPCCommon::update_npc(dt);

    if (IsFrozen()) {
        freezeColorValue = 1.0f;
        freezeValue = 1.0f;
    }

    xMat4x3 reticleMat;
    xMat4x3Copy(&reticleMat, (xMat4x3*)&model->Mat[17]);
    xMat4x3Mul(&reticleMat, &reticleMat, (xMat4x3*)model->Mat);
    xVec3Copy(&reticlePos, &reticleMat.pos);
}

bool zNPCRobotTank::CanBeTargeted()
{
    if (IsBoss() & !CanTakeDamage()) {
        return false;
    }
    return zNPCCommon::CanBeTargeted();
}

bool zNPCRobotTank::Freeze(F32 intensity)
{
    if (!xEntIsEnabled(this)) {
        return false;
    }

    if (!CanTakeDamage()) {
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

void zNPCRobotTank::UpdateFrozen(F32 dt)
{
    if (freezeMultiplier == 0.0f) {
        return;
    }

    behavior* cur = manager.getCurrentBehavior();
    if (cur == manager.getFrozenBehavior() && !thawing) {
        return;
    }

    if (skipThaw || freezeValue == 0.0f) {
        thawDelay = 0.0f;
    } else {
        thawDelay += dt;
    }

    if (thawDelay > 0.5f) {
        thawing = true;
    }

    if (thawing) {
        freezeColorValue -= MAX(5.0f * dt, dt / freezeMultiplier);
        if (freezeColorValue < 0.0f) {
            freezeColorValue = 0.0f;
        }

        freezeValue = freezeColorValue;
        if (freezeValue == 0.0f) {
            thawing = false;
            thawDelay = 0.0f;
            zFXFreezeNPC::Thaw(this, 1);
            ShatterBodyIce();
        }
    }
}

void zNPCRobotTank::SetDefaultAndEventStates()
{
    manager.setDefaultBehavior(idleState);
    manager.setDeathBehavior(deathState);
    manager.setDamageBehavior(damageState);
    manager.setFrozenDamageBehavior(damageState);
    manager.setFrozenBehavior(frozenState, frozenState);
    manager.setRangeAttackBehavior(throwAttackState);
}

ezHitReaction zNPCRobotTank::GetDamageHitReaction(const zCombatDamageInfo& damageInfo, ezHitReactionState inState)
{
    if (get_current_behavior()->DamageTransitionAllowable()) {
        return hitReactionTable[GetNPCType()][inState][damageInfo.source];
    }
    return zHR_None;
}

void zNPCRobotTank::ChangeDamageState(S32 newState)
{
    damageLevel = newState;

    if (newState == 2) {
        xVec3 velocity = { 0.0f, 0.0f, 0.0f };
        if (damageStateShrapnel[1]) {
            damageStateShrapnel[1]->initCB(damageStateShrapnel[1], model, NULL, &velocity, NULL);
        }
        S32 index = xrand_RandomRange(0, MAX_TANK_SPARKS - 1);
        EmitSparks(constantSparkBones[index], true);
    } else if (newState == 3) {
        xVec3 velocity = { 0.0f, 0.0f, 0.0f };
        if (damageStateShrapnel[2]) {
            damageStateShrapnel[2]->initCB(damageStateShrapnel[2], model, NULL, &velocity, NULL);
        }
        S32 index = xrand_RandomRange(0, MAX_TANK_SPARKS - 1);
        EmitSparks(constantSparkBones[index], true);
    } else if (newState == 1) {
        xVec3 velocity = { 0.0f, 0.0f, 0.0f };
        if (damageStateShrapnel[0]) {
            damageStateShrapnel[0]->initCB(damageStateShrapnel[0], model, NULL, &velocity, NULL);
        }
    }
}

void zNPCRobotTank::EmitSlamFX(const xMat4x3& hammerMat, const xMat4x3& groundMat)
{
    zFXShockwaveStart(&hammerShockwave, hammerMat.pos, 1.0f);
    if (slamDecal.texture) {
        xDecal::emit(slamDecal, groundMat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    }
}

void zNPCRobotTank::NPCFXUpdate(F32 dt)
{
    UpdateDamageStateFX(dt);
    UpdateSparks(dt);

    if (freezeValue > 0.0f && !IsFrozen() && !IsProne() && !IsInTransit() && !thawing) {
        if (!zFXFreezeNPC::HasBlockForEnt(this, 1)) {
            zFXFreezeNPC::Freeze(this, 0.0f, 1);
        }
        zFXFreezeNPC::Freeze(this, freezeValue, 1);
    }

    if (freezeValue > 0.0f) {
        zFXFreezeNPC::UpdateAt(this, 1);
    }

    if (freezeValue > 0.0f && !thawing) {
        bodyIcicles.Grow(dt);
        bodyFrost.Grow(dt);
    }

    if (IsBoss()) {
        if (pUICustomGenericHUDManager->get_size_queue()) {
            F32 maxHitPoints = get_combat()->maximumHitPoints;
            pUICustomGenericHUDManager->SetRatio(get_combat()->currentHitPoints / maxHitPoints, 0, false);
        }

        if (!manager.getCurrentBehavior()->CanBeFrozen()) {
            EmitSteam(dt, 25);
        }
    }

    zNPCCommon::NPCFXUpdate(dt);
}

void zNPCRobotTank::NPCFXRender()
{
    bodyIcicles.Render();
    bodyFrost.Render();
    zNPCCommon::NPCFXRender();
}

U32 zNPCRobotTank::GetVariant()
{
    return inst->get_npc_asset()->npcFlags & 0x1;
}

void zNPCRobotTank::LaunchNukeHitShrapnel()
{
    xVec3 velocity = { 0.0f, 0.0f, 0.0f };
    if (nukeHitShrapnel) {
        nukeHitShrapnel->initCB(nukeHitShrapnel, model, NULL, &velocity, NULL);
    }
}

static const S32 burstSparkBones[] = { 3, 4, 6, 7, 10, 11, 12, 13, 14, 15, 16, 18, 19, 20, 21, 22, 26, 28, 29, 30, 31, 33 };

void zNPCRobotTank::UpdateDamageStateFX(F32 dt)
{
    if (damageLevel == 2) {
        EmitSmoke(dt, 13);
        if (burstSparkTimers[0] <= 0.0f) {
            EmitSparks(burstSparkBones[xrand_RandomRange(0, ARRAY_LENGTH(burstSparkBones) - 1)], false);
            burstSparkTimers[0] = xrand_RandomFloatRange(1.0f, 6.0f);
        }
    } else if (damageLevel == 3) {
        EmitSmoke(dt, 13);
        EmitSmoke(dt, 18);
        for (S32 i = 0; i < MAX_TANK_BURST_SPARKS; i++) {
            if (burstSparkTimers[i] <= 0.0f) {
                S32 index = xrand_RandomRange(0, ARRAY_LENGTH(burstSparkBones) - 1);
                EmitSparks(burstSparkBones[index], false);
                burstSparkTimers[i] = xrand_RandomFloatRange(1.0f, 6.0f);
            }
        }
    }
}

void zNPCRobotTank::EmitSmoke(F32 dt, U32 bone)
{
    smokeEmitted += zParticleCustomRequestFireSmoke(25.0f * dt);

    S32 emit = smokeEmitted;
    if (emit > 0) {
        smokeEmitted -= emit;

        xMat4x3 mat;
        xMat4x3Copy(&mat, (xMat4x3*)&model->Mat[bone]);
        xMat4x3Mul(&mat, &mat, (xMat4x3*)model->Mat);

        xVec3* buffer = (xVec3*)xMEMPUSHTEMP(emit * (2 * sizeof(xVec3)));
        xVec3* loc = buffer;
        xVec3* vel = buffer + emit;
        F32 cx = mat.pos.x, cy = mat.pos.y, cz = mat.pos.z;

        F32 vx = xrand_RandomFloatRange(0.0f, 0.1f);
        F32 vy = xrand_RandomFloatRange(2.0f, 3.0f);
        F32 vz = xrand_RandomFloatRange(0.0f, 0.1f);
        for (S32 i = 0; i < emit; i++) {
            loc[i].x = cx;
            loc[i].y = cy;
            loc[i].z = cz;
            vel[i].assign(vx, vy, vz);
        }

        zParticleCustomEmitFireSmoke(loc, vel, emit, 1.0f, 2.0f, 0.5f, 1.5f, dt);
        xMEMPOPTEMP(buffer);
    }
}

void zNPCRobotTank::EmitSparks(U32 bone, bool burst)
{
    S32 sparkType = zExplosion::find_type(HASH_Driller_Sparks);
    S32 sparkType2 = zExplosion::find_type(HASH_Driller_Sparks2);
    S32 type = xrand_RandomChance(0.5f) ? sparkType : sparkType2;

    xMat4x3 mat;
    xModelGetBoneMat(mat, *model, bone);
    xVec3 pos;
    pos = mat.pos;

    S32 index = -1;
    for (S32 i = 2; i < MAX_TANK_SPARKS; i++) {
        if (sparks[i].time == 0.0f) {
            index = i;
            break;
        }
    }

    if (index >= 0) {
        sparks[index].burst = burst;
        if (sparks[index].burst) {
            sparks[index].time = 1.0f;
        } else {
            sparks[index].time = xrand_RandomFloatRange(1.0f, 2.0f);
        }
        sparks[index].bone = bone;
        sparks[index].emitter.start(type, pos);
    }
}

void zNPCRobotTank::EmitHitSpark(const xVec3& pos)
{
    S32 type = zExplosion::find_type(HASH_Driller_Sparks);
    if (hitSparkTime <= 0.0f) {
        hitSparkTime = 0.3f;
        xVec3Copy(&hitSparkPos, &pos);
        hitSparkEmitter.start(type, pos);
    }
}

void zNPCRobotTank::UpdateSparks(F32 dt)
{
    for (S32 i = 0; i < MAX_TANK_SPARKS; i++) {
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
                xVec3 pos;
                pos = mat.pos;
                sparks[i].emitter.update(pos, dt, 1.0f);
            }
        }
    }

    if (hitSparkTime >= 0.0f) {
        hitSparkTime -= dt;
        hitSparkEmitter.update(hitSparkPos, dt, 1.0f);
    }

    for (S32 i = 0; i < MAX_TANK_BURST_SPARKS; i++) {
        burstSparkTimers[i] -= dt;
    }
}

void zNPCRobotTank::render_npc()
{
    manager.preRender();

    F32 alpha = 1.0f;
    xModelInstance* m = model;
    if (std::fabsf(1.0f - prevAlpha) > 0.05f) {
        F32 step = 0.05f;
        alpha = prevAlpha + (1.0f > prevAlpha ? step : -step);
    }
    prevAlpha = alpha;

    for (; m; m = m->Next) {
        m->Flags |= ModelInstance_ExternalColor;
        if (alpha != 1.0f && alpha != 0.0f) {
            m->Pipe.Flags |= ePIPEZBUFFER_ZFIRST;
        } else {
            m->Pipe.Flags &= ~ePIPEZBUFFER_ZFIRST;
        }
        m->Alpha = alpha;
    }

    if (shakeModelDisp.x != 0.0f || shakeModelDisp.y != 0.0f || shakeModelDisp.z != 0.0f) {
        xVec3 worldPos;
        xMat4x3ToWorld(&worldPos, (xMat4x3*)model->Mat, &shakeModelDisp);
        xVec3Copy((xVec3*)&model->Mat->pos, &worldPos);
    }

    xEntRender(this);

    S32 damaged, count;
    if (IsBoss()) {
        count = MAX_TANK_DAMAGE_MODELS;
        switch (damageLevel) {
        case 0:
            damaged = 0;
            break;
        case 1:
            damaged = 1;
            break;
        case 2:
            damaged = 2;
            break;
        case 3:
            damaged = 3;
            count = 2;
            break;
        }
    } else {
        damaged = 0;
        count = 2;
    }

    for (S32 i = 0; i < count; i++) {
        xModelGetBoneMat(*xModelGetFrame(damageModels[i < damaged][i]), *model, damageModelBones[i] + 1);
        xModelRender(damageModels[i < damaged][i]);
    }

    if (IsBoss()) {
        xModelGetBoneMat(*xModelGetFrame(headModel), *model, 23, DOME_OFFSET);
        xModelRender(headModel);
        xModelGetBoneMat(*xModelGetFrame(domeModel), *model, 23, DOME_OFFSET);
        xModelRender(domeModel);
    }

    zCombat* combat = get_combat();
    if (combat) {
        combat->RenderEffectModel(this);
    }

    manager.render();

    NPCFXRender();
}

void RenderModelFreezing(xModelInstance* model, F32, F32, F32, F32 a, RwTexture* texture)
{
    a *= 4.0f;
    RwTexture* oldTexture = model->Data->geometry->matList.materials[0]->texture;
    model->Data->geometry->matList.materials[0]->texture = texture;

    F32 original_r = model->RedMultiplier;
    F32 original_g = model->GreenMultiplier;
    F32 original_b = model->BlueMultiplier;
    if (a > 1.0f) {
        a = 1.0f;
    }
    model->RedMultiplier = a * FREEZING_MUL_R;
    model->GreenMultiplier = a * FREEZING_MUL_G;
    model->BlueMultiplier = a * FREEZING_MUL_B;
    xModelRender(model);

    model->RedMultiplier = original_r;
    model->GreenMultiplier = original_g;
    model->BlueMultiplier = original_b;
    model->Data->geometry->matList.materials[0]->texture = oldTexture;
}

void zNPCRobotTank::render_npc_freezing()
{
    if (freezeColorValue == 0.0f || !whiteTex) {
        return;
    }

    F32 factor = xsqr(freezeColorValue);
    RenderModelFreezing(model, FREEZING_MUL_R, FREEZING_MUL_G, FREEZING_MUL_B, factor, whiteTex);

    S32 count, damaged;
    if (IsBoss()) {
        count = MAX_TANK_DAMAGE_MODELS;
        switch (damageLevel) {
        case 0:
            damaged = 0;
            break;
        case 1:
            damaged = 1;
            break;
        case 2:
            damaged = 2;
            break;
        case 3:
            damaged = 3;
            count = 2;
            break;
        }
    } else {
        damaged = 0;
        count = 2;
    }

    for (S32 i = 0; i < count; i++) {
        xModelGetBoneMat(*xModelGetFrame(damageModels[i < damaged][i]), *model, damageModelBones[i] + 1);
        RenderModelFreezing(damageModels[i < damaged][i], FREEZING_MUL_R, FREEZING_MUL_G, FREEZING_MUL_B, factor, whiteTex);
    }
}

void zNPCRobotTank::EmitSteam(F32 dt, U32 bone)
{
    steamEmitted += zParticleCustomRequestDust(25.0f * dt);

    S32 emit = steamEmitted;
    if (emit > 0) {
        steamEmitted -= emit;

        xMat4x3 mat;
        xMat4x3Copy(&mat, (xMat4x3*)&model->Mat[bone + 1]);
        xMat4x3Mul(&mat, &mat, (xMat4x3*)model->Mat);

        xVec3* buffer = (xVec3*)xMEMPUSHTEMP(emit * (2 * sizeof(xVec3)));
        xVec3* loc = buffer;
        xVec3* vel = buffer + emit;
        F32 cx = mat.pos.x, cy = mat.pos.y, cz = mat.pos.z;

        for (S32 i = 0; i < emit; i++) {
            loc[i].x = cx;
            loc[i].y = cy;
            loc[i].z = cz;
            vel[i].assign(0.0f, -20.0f, 0.0f);
        }

        zParticleCustomEmitDust(loc, vel, emit, 0.5f, 0.5f, 0.5f, 0.5f, 1.5f, 0.0f, dt);
        xMEMPOPTEMP(buffer);
    }
}

void zNPCRobotTank::ShatterBodyIce()
{
    bodyIcicles.Shatter();
    bodyFrost.Shatter();

    xVec3 velocity;
    velocity.assign(0.0f);
    if (iceShatterShrapnel) {
        iceShatterShrapnel->initCB(iceShatterShrapnel, model, NULL, &velocity, NULL);
    }
}

void zNPCRobotTank::damage(const zCombatDamageInfo& damageInfo)
{
    if (!manager.getCurrentBehavior()->DamageTransitionAllowable()) {
        if (valid_damage(damageInfo)) {
            zCombatDamageInfo newInfo = damageInfo;

            AdjustDamage(newInfo);

            damageState->damage(newInfo);
            deliver_damage(newInfo);
            PlayDamageSound();

            if (get_combat()->currentHitPoints <= 0 && manager.getCurrentBehavior() != damageState &&
                manager.getCurrentBehavior() != preDeathState && manager.getCurrentBehavior() != deathState) {
                manager.setBehavior(damageState);
            }
        }
    } else {
        zNPCCommon::damage(damageInfo);
    }
}

void zNPCRobotTank::cinfxTankSlamUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        cinfxShockWaveEmitted = false;
    }
}

void zNPCRobotTank::cinfxTankSlamAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32, U32, U32&)
{
    if (!cinfxShockWaveEmitted) {
        xMat4x3 shockMat;
        xMat4x3Copy(&shockMat, (xMat4x3*)&animMat[fxrec->index.idx_bone + 1]);
        xMat4x3Mul(&shockMat, &shockMat, (xMat4x3*)animMat);
        // BUG: scales the root matrix, not shockMat
        xMat3x3SMul(&shockMat, (xMat3x3*)animMat, 7.1f);
        shockMat.pos.y = animMat->pos.y;

        xMat4x3 decalMat;
        xMat4x3Mul(&decalMat, (xMat4x3*)&animMat[fxrec->index.idx_bone + 1], (xMat4x3*)animMat);
        decalMat.up = *(xVec3*)&animMat->right;
        decalMat.right = *(xVec3*)&animMat->at;
        decalMat.right.negate();
        decalMat.at.assign(0.0f, -1.0f, 0.0f);

        EmitSlamFX(shockMat, decalMat);
        cinfxShockWaveEmitted = true;
    }
}

void zNPCRobotTank::cinfxTankSlamRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCRobotTank::cinfxTankSlamAddTweaks(const char*, NCINEntry*)
{
}

} // namespace zNPC
