#ifndef ZNPCDRILLER_H
#define ZNPCDRILLER_H

#include "zNPCBlurFX.h"
#include "zNPCMelee.h"

#include <rwcore.h>

struct zCutsceneMgr;
struct NCINEntry;
struct RpAtomic;
struct zShrapnelAsset;

namespace zNPC {

class zNPCDrillerDrillUp : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCDrillerDrillUp"; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool CanBeTargeted() { return !owner->get_instance()->InSpawnState(); }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual F32 GetAIHelperHintSafeDistance();
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual bool DamageTransitionAllowable();
    virtual void setup();

    S32 firstUpdate; // GUESSED NAME
};

class zNPCDrillerDrillDown : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCDrillerDrillDown"; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool DamageTransitionAllowable() { return inAnimState(xStrHash("DR_L_DownCycle"), 0.0f, NULL); }
    virtual bool CanBeTargeted() { return inAnimState(xStrHash("DR_L_DownCycle"), 0.0f, NULL); }
    virtual F32 GetAIHelperHintSafeDistance();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void setup();

    F32 drillTime; // GUESSED NAME
};

class zNPCDrillerDrillDownAndWait : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCDrillerDrillDownAndWait"; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool DamageTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
};

class zNPCDrillerTunnel : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCDrillerTunnel"; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool DamageTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();

    // GUESSED NAMES
    xVec3 destination;
    F32 angle;
    F32 distance;
    F32 minTime;
    F32 maxTime;
};

class zNPCDrillerMeleeAttack : public zNPCMeleeMeleeAttack
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCDrillerMeleeAttack"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void updateBehavior(F32 dt);
};

class zNPCDrillerCover : public zNPCMeleeCover
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCDrillerCover"; }
    virtual bool CanBeTargeted() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool DamageTransitionAllowable() { return false; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void updateBehavior(F32 dt);
};

class zNPCDrillerCoverTunnel : public zNPCMeleeCover
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCDrillerCoverTunnel"; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool DamageTransitionAllowable() { return false; }
    virtual bool CanBeTargeted() { return false; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void updateBehavior(F32 dt);

    xVec3 coverPos; // GUESSED NAME
};

class zNPCDriller : public zNPCMelee
{
public:
    zNPCDriller();

    static void InitCombatAttacks();
    static void create_anim_table(xAnimTable* table);

    static void cinfxDrillTunnelUpUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxDrillTunnelUpAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxDrillTunnelUpRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxDrillTunnelUpAddTweaks(const char*, NCINEntry*);
    static void cinfxDrillTunnelDownUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxDrillTunnelDownAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxDrillTunnelDownRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxDrillTunnelDownAddTweaks(const char*, NCINEntry*);
    static void cinfxDrillTunnelPlumeUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxDrillTunnelPlumeAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxDrillTunnelPlumeRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxDrillTunnelPlumeAddTweaks(const char*, NCINEntry*);
    static void cinfxDrillerLandUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxDrillerLandAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxDrillerLandRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxDrillerLandAddTweaks(const char*, NCINEntry*);

    bool CanDrill() { return canDrill; }

    virtual const char* get_type_name() const { return "human|zNPCDriller"; }

    class inst_type : public zNPC::zNPCInstance
    {
    public:
        inst_type(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
            : zNPCInstance(model_asset, type, npc_asset, npc_asset_size)
        {
        }

        virtual void create_data(void* mem)
        {
            npc_data = new (mem) zNPCDriller;
            npc_data->init(this);
            npc_data->reset();
        }
    };

    virtual S32 GetNPCType() { return eNPCType_Driller; }
    virtual U32 GetShadowBoneIndex() { return 6; }
    virtual S32 GetNukeBoneIndex() { return 6; }
    virtual void GetNukeBoneOffset(xVec3* offset) { offset->assign(0.0f, 1.8f, 0.0f); }
    virtual void GetStunIconBoneOffset(xVec3* offset) { offset->assign(0.0f, 1.8f, 0.0f); }
    virtual S32 GetShieldGeneratorBoneIndex() { return 6; }
    virtual void GetShieldGeneratorBoneOffset(xVec3* offset) { offset->assign(0.165f, 0.064f, 0.254f); }
    virtual F32 GetShieldGeneratorBoneRotation() { return DEG2RAD(22.0f); }
    virtual F32 GetMeshCircleRadius() { return 1.0f; }
    virtual F32 GetShieldMidHeight() { return 0.7f; }
    virtual F32 GetShieldScale() { return 1.2f; }
    virtual void GetShieldOffset(xVec3& offset) { offset.assign(0.0f, 1.3f, 0.0f); }
    virtual void init(zNPCInstance* init_inst);
    virtual void BuildStateMachine();
    virtual void SetDefaultAndEventStates();
    virtual void SetVariantFlags();
    virtual bool ShouldDisplayDamageVisual();
    virtual void UpdateBlurs(F32 dt);
    virtual void reset();
    virtual zNPCCombatInitData* GetCombatData();
    virtual void NPCFXUpdate(F32 dt);
    virtual void render_npc();
    virtual const U32* SparksGetBones();
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                             U32 to_param_widget_id);
    virtual bool CanHelperAITarget();
    virtual void render_extra();
    virtual void BehaviorUpdate(F32 dt);
    virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    virtual void ResetDrillDirt(U32 type);
    virtual void EmitDrillFrag(U32 type);
    virtual void EmitDrillDirt(U32 type, F32 dt);
    virtual void EmitTunnelDecal();

    // GUESSED NAMES
    zNPCDrillerDrillUp* drillUpState;
    zNPCDrillerDrillDown* drillDownState;
    zNPCDrillerTunnel* tunnelState;
    zNPCDrillerCoverTunnel* coverTunnelState;
    zNPCDrillerDrillDownAndWait* drillDownAndWaitState;
    zShrapnelAsset* downShrapnel;
    zShrapnelAsset* upShrapnel;
    F32 dirtEmitRemaining;
    F32 fragTimer;
    xVec3 lastPos;
    F32 debrisEmitRemaining;
    bool canDrill;
    zSpinBone bodySpinBone;
    zSpinBone drillSpinBone;
    xDecal::emit_context tunnelDecalContext;
    xResponseCurve tunnelDecalResponseCurve;
};

class zNPCDrillerMgr
{
public:
    void Reset(bool longWait);
    void SceneTimestep(F32 dt);
    bool TimeToDrill();
    void RestartTunnelTimer(bool longWait);

    F32 tunnelTimer; // GUESSED NAME
};

extern zNPCDrillerMgr gzNPCDrillerMgr;

} // namespace zNPC

#endif
