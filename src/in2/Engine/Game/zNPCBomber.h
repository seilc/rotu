#ifndef ZNPCBOMBER_H
#define ZNPCBOMBER_H

#include "zNPCMelee.h"

#include <rwcore.h>

struct zCutsceneMgr;
struct NCINEntry;
struct RpAtomic;
struct xEnt;
class behavior;
class zForceFieldEffect;

namespace zNPC {

class zNPCBomber : public zNPCMelee
{
public:
    zNPCBomber();

    static void InitCombatAttacks();
    static void StaticSceneSetup();
    static void SceneExit();
    static void create_anim_table(xAnimTable* table);

    static void cinfxDrillTrailUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxDrillTrailAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxDrillTrailRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxDrillTrailAddTweaks(const char*, NCINEntry*);
    static void cinfxShieldUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxShieldAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxShieldRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxShieldAddTweaks(const char*, NCINEntry*);
    static void cinfxLaserBlastsUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxLaserBlastsAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxLaserBlastsRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxLaserBlastsAddTweaks(const char*, NCINEntry*);
    static void cinfxSmokeUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxSmokeAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxSmokeRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxSmokeAddTweaks(const char*, NCINEntry*);
    static void cinfxLightUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxLightAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxLightRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxLightAddTweaks(const char*, NCINEntry*);
    static void cinfxDrillClodsUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxDrillClodsAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxDrillClodsRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxDrillClodsAddTweaks(const char*, NCINEntry*);
    static void cinfxCraterDecalUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxCraterDecalAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxCraterDecalRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxCraterDecalAddTweaks(const char*, NCINEntry*);

    bool RunawayTimerExpired() { return runawayTimer <= 0.0f; }
    void SetRunawayTimer(F32 time) { runawayTimer = time; }
    virtual S32 GetNPCType() { return eNPCType_Bomber; }
    void DecrementRunawayTimer(F32 dt) { runawayTimer -= dt; }
    virtual F32 GetShieldScale() { return 1.2f; }
    virtual F32 GetShieldMidHeight() { return 1.0f; }
    virtual void GetShieldOffset(xVec3& offset) { offset.assign(0.0f, 1.5f, 0.0f); }
    virtual const char* get_type_name() const { return "human|zNPCBomber"; }

    class inst_type : public zNPC::zNPCInstance
    {
    public:
        inst_type(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
            : zNPCInstance(model_asset, type, npc_asset, npc_asset_size)
        {
        }

        virtual void create_data(void* mem)
        {
            npc_data = new (mem) zNPCBomber;
            npc_data->init(this);
            npc_data->reset();
        }
    };

    virtual bool destroy_throwable(zThrowableSize) { return true; }
    virtual U32 GetShadowBoneIndex() { return 4; }
    virtual S32 GetNukeBoneIndex() { return 7; }
    virtual void GetNukeBoneOffset(xVec3* offset) { offset->assign(0.0f, 1.8f, 0.0f); }
    virtual void GetStunIconNukeBoneOffset(xVec3* offset) { offset->assign(0.0f, 1.8f, 0.0f); }
    virtual zForceFieldEffect* GetShieldEffect() { return shieldEffect; }
    virtual void SetShieldEffect(zForceFieldEffect* effect) { shieldEffect = effect; }
    virtual F32 GetMeshCircleRadius() { return 1.0f; }

    virtual void init(zNPCInstance* init_inst);
    virtual void timestep(xScene* xscn, F32 dt);
    virtual void deactivate();
    virtual void reset();
    virtual void render_npc();
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                             U32 to_param_widget_id);
    virtual F32 GetAIHelperHintSafeDistance();
    virtual bool CanHelperAITarget();
    virtual F32 GetFreezeTime();
    virtual void UpdateBlurs(F32 dt);
    virtual zNPCCombatInitData* GetCombatData();
    virtual void SetVariantFlags();
    virtual void BuildStateMachine();
    virtual void NPCFXUpdate(F32 dt);
    virtual void damage(const zCombatDamageInfo& damageInfo);
    virtual bool Freeze(F32 intensity);
    virtual const U32* SparksGetBones();

    bool ShouldBeInvincible();

    // GUESSED NAMES
    zForceFieldEffect* shieldEffect;
    F32 runawayTimer;
    F32 dirtEmitRemaining;
    xVec3 lastDebrisPos;
    F32 debrisEmitRemaining;
};

bool AlwaysTrue(xEnt*, behavior*, behavior*);

} // namespace zNPC

#endif
