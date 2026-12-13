#ifndef ZNPCENFORCER_H
#define ZNPCENFORCER_H

#include "zNPCBlurFX.h"
#include "zNPCMelee.h"

#include <rwcore.h>

struct zCutsceneMgr;
struct NCINEntry;
struct RpAtomic;

namespace zNPC {

class zNPCEnforcerMeleeAttack : public zNPCMeleeMeleeAttack
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);

    // GUESSED NAMES
    F32 sparkEmitRemaining;
    F32 plumeEmitRemaining;
    xVec3 lastSparkPos;
};

class zNPCEnforcerFallingSpawn : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    void SetSpawnSurface(S32 surface) { spawnSurface = surface; }

    virtual const char* getName() { return "zNPCEnforcerFallingSpawn"; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool DamageTransitionAllowable() { return false; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void updateBehavior(F32 dt);

    // GUESSED NAMES
    F32 dirtEmitRemaining;
    F32 rocksEmitRemaining;
    F32 dustRingEmitRemaining;
    S32 spawnSurface;
};

class zNPCEnforcer : public zNPCMelee
{
public:
    zNPCEnforcer();

    static void InitCombatAttacks();

    static void create_anim_table(xAnimTable* table);

    static void cinfxSmokeUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxSmokeAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxSmokeRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxSmokeAddTweaks(const char*, NCINEntry*);
    static void cinfxDrillTrailUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxDrillTrailAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxDrillTrailRender(const zCutsceneMgr*, NCINEntry*);

    virtual S32 GetNPCType() { return eNPCType_Enforcer; }
    virtual const char* get_type_name() const { return "human|zNPCEnforcer"; }

    class inst_type : public zNPC::zNPCInstance
    {
    public:
        inst_type(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
            : zNPCInstance(model_asset, type, npc_asset, npc_asset_size)
        {
        }

        virtual void create_data(void* mem)
        {
            npc_data = new (mem) zNPCEnforcer;
            npc_data->init(this);
            npc_data->reset();
        }
    };

    virtual U32 GetShadowBoneIndex() { return 2; }
    virtual bool destroy_throwable(zThrowableSize) { return true; }
    virtual F32 GetScreenBlockTolerance() { return 0.6f; }
    virtual S32 GetNukeBoneIndex() { return 2; }
    virtual F32 GetMeshCircleRadius() { return 1.0f; }
    virtual void init(zNPCInstance* init_inst);
    virtual void reset();
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                             U32 to_param_widget_id);
    virtual void GetNukeBoneOffset(xVec3* offset);
    virtual void GetStunIconBoneOffset(xVec3* offset);
    virtual void UpdateBlurs(F32 dt);
    virtual xSndGroupHandle GetOneLinerSoundHandle(ezNPCOneLinerType type);
    virtual U32 GetInterestingIdleAnimID(U32 index);
    virtual U32 GetInterestingMovementAnimID(U32 index);
    virtual F32 GetInterestingIdleAnimTime(U32 index);
    virtual U32 GetNPCIceType();
    virtual void InterestingIdleFX(U32 index);
    virtual F32 GetShuffleAndTauntWaitTime();
    virtual zNPCCombatInitData* GetCombatData();
    virtual void SetVariantFlags();
    virtual void BehaviorUpdate(F32 dt);
    virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    virtual void BuildStateMachine();
    virtual void NPCFXUpdate(F32 dt);
    virtual const U32* SparksGetBones();

    zNPCBlurInstance* AddDrillBitBlur();
    bool SetupFallingSpawn(S32 surface, xBase* from, xBase* to, U32 to_event, const F32* to_param,
                           xBase* to_param_widget, U32 to_param_widget_id);
    void EmitScarDecal(U32 bone);

    // GUESSED NAMES
    zNPCEnforcerFallingSpawn* fallingSpawnState;
    F32 nukeBoneHeight;
    zSpinBone spinBone;
    bool bladeRumbleDone;
    F32 idleSparkEmitRemaining;
    S32 idleSparkState;
    xVec3 lastIdleSparkPos;
    F32 dirtEmitRemaining;
    F32 exhaustEmitRemaining;
    F32 eliteExhaustEmitRemaining;
    xVec3 lastDebrisPos;
    F32 debrisEmitRemaining;
    xVec3 eliteExhaustStart;
    xVec3 eliteExhaustEnd;
    xVec3 lastEliteExhaustPos;
    xVec3 exhaustStart;
    xVec3 exhaustEnd;
    xVec3 lastExhaustPos;
    xDecal::emit_context scarDecalContext;
    xResponseCurve scarDecalResponseCurve;
};

} // namespace zNPC

#endif
