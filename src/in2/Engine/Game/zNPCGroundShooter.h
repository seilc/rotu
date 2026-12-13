#ifndef ZNPCGROUNDSHOOTER_H
#define ZNPCGROUNDSHOOTER_H

#include "zNPCMelee.h"

#include <rwcore.h>

struct zCutsceneMgr;
struct NCINEntry;
struct RpAtomic;

namespace zNPC {

class zNPCGroundShooterShoot : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCGroundShooterShoot"; }
    virtual bool DodgeTransitionAllowable() { return canDodge && zNPCMove::DodgeTransitionAllowable(); }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void setup();
    virtual void updateBehavior(F32 dt);

    void SetFiringPattern(U16 pattern) { firingPattern = pattern; }
    void FiringPatternSingleShotUpdate(F32 dt);
    void FiringPatternRapidShotUpdate(F32 dt);
    void FiringPatternHorizontalSweepUpdate(F32 dt);
    void FiringPatternVerticalSweepUpdate(F32 dt);
    void FireProjectile();
    void Aim(F32 dt);
    bool TestAim(F32 dt);
    void FiringPatternPrepare(F32 dt);
    U32 SetActionAim();
    U32 SetActionExitWait();
    U32 KeepShooting();
    U32 ShotsRemaining();
    U32 ResetCoolDown();

    // GUESSED NAMES
    S32 action;
    F32 actionTime;
    F32 aimTime;
    U16 currentPattern;
    U16 firingPattern;
    S32 shotsRemaining;
    F32 fireTimer;
    F32 turnAngle;
    F32 sweepStep;
    F32 sweepAngle;
    xMat4x3 aimMat;
    bool returnToCover : 1;
    bool canDodge : 1;
};

class zNPCGroundShooterCover : public zNPCMeleeCover
{
public:
    virtual const char* getName() { return "zNPCGroundShooterCover"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();

    bool ShootFromCover() { return atCover && shootTimer <= 0.0f; }

    // GUESSED NAMES
    bool leaveCover;
    F32 shootTimer;
};

class zNPCGroundShooterMeleeAttack : public zNPCMeleeMeleeAttack
{
public:
    virtual const char* getName() { return "zNPCGroundShooterMeleeAttack"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
};

class zNPCGroundShooter : public zNPCMelee
{
public:
    zNPCGroundShooter();

    static void InitCombatAttacks();

    static void cinfxUpdateUT15(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxAnimateUT15(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxRenderUT15(const zCutsceneMgr*, NCINEntry*);

    static void create_anim_table(xAnimTable* table);

    virtual const char* get_type_name() const { return "human|zNPCGroundShooter"; }

    class inst_type : public zNPC::zNPCInstance
    {
    public:
        inst_type(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
            : zNPCInstance(model_asset, type, npc_asset, npc_asset_size)
        {
        }

        virtual void create_data(void* mem)
        {
            npc_data = new (mem) zNPCGroundShooter;
            npc_data->init(this);
            npc_data->reset();
        }
    };

    virtual S32 GetNPCType() { return eNPCType_Shooter; }
    virtual U32 GetShadowBoneIndex() { return 4; }
    virtual S32 GetNukeBoneIndex() { return 3; }
    virtual S32 GetShieldGeneratorBoneIndex() { return 5; }
    virtual void GetShieldGeneratorBoneOffset(xVec3* offset) { offset->assign(0.273f, 0.699f, 0.449f); }
    virtual F32 GetShieldGeneratorBoneRotation() { return DEG2RAD(30.0f); }
    virtual void GetNukeBoneOffset(xVec3* offset) { offset->assign(0.0f, 2.7f, 0.0f); }
    virtual void GetStunIconBoneOffset(xVec3* offset) { offset->assign(0.0f, 2.5f, 0.0f); }
    virtual void NPCFXUpdate(F32 dt) { zNPCCommon::NPCFXUpdate(dt); }
    virtual F32 GetMeshCircleRadius() { return 1.2f; }
    virtual void init(zNPCInstance* init_inst);
    virtual zNPCCombatInitData* GetCombatData();
    virtual const U32* SparksGetBones();
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                             U32 to_param_widget_id);
    virtual void BuildStateMachine();
    virtual void SetDefaultAndEventStates();
    virtual U32 GetVariant();
    virtual void SetVariantFlags();
    virtual void update_npc(F32 dt);
    virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    virtual F32 GetShieldMidHeight();
    virtual F32 GetShieldScale();
    virtual void GetShieldOffset(xVec3& offset);
    virtual xSndGroupHandle GetOneLinerSoundHandle(ezNPCOneLinerType type);

    void ResetShootTimer();
    S32 ShootTimerExpired() { return shootTimer <= 0.0f; }
    void UpdateShootTimer(F32 dt) { shootTimer -= dt; }
    void SetBlendToVerticalNormal(U32 blend) { blendToVerticalNormal = blend; }
    F32 GetTurnSpeed() { return turnSpeed; }
    void SetVerticalAimAngle(F32 angle) { verticalAimAngle = angle; }
    F32 GetVerticalAimAngle() { return verticalAimAngle; }
    xVec3* GetRotationAxis() { return &rotationAxis; }

    // GUESSED NAMES
    F32 turnSpeed;
    zNPCGroundShooterShoot* shootState;
    F32 verticalAimAngle;
    xVec3 rotationAxis;
    U32 blendToVerticalNormal;
    F32 shootTimer;
};

} // namespace zNPC

#endif
