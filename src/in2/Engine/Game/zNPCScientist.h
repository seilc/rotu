#ifndef ZNPCSCIENTIST_H
#define ZNPCSCIENTIST_H

#include "zNPCBehavior.h"
#include "zNPCCommon.h"
#include "zNPCTypes.h"

namespace zNPC {

class zNPCScientistIdle : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCScientistIdle"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);

    void SetRandomTimer();

private:
    F32 timer; // GUESSED NAME
};

class zNPCScientistInvestigate : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCScientistInvestigate"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);

    void SetObject(xBase* inObject);
    void SetRandomTimer();

private:
    // GUESSED NAMES
    F32 timer;
    xBase* object;
};

class zNPCScientistScared : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCScientistScared"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
};

class zNPCScientistPoint : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCScientistPoint"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);

    void SetObject(xBase* inObject);

private:
    xBase* object; // GUESSED NAME
};

class zNPCScientistComputer : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCScientistComputer"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);

    void SetObject(xBase* inObject);
    void PickComputerAnimation();

private:
    // GUESSED NAMES
    xBase* object;
    F32 timer;
};

class zNPCScientistCheer : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCScientistCheer"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
};

class zNPCScientistDeath : public npc_death
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCScientistDeath"; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool damage(zCombatDamageInfo&) { return true; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);

private:
    S32 explosionType; // GUESSED NAME
};

class zNPCScientist : public zNPCCommon
{
public:
    zNPCScientist();

    static void create_anim_table(xAnimTable* table);
    static void InitCombatAttacks();

    virtual const char* get_type_name() const { return "human|zNPCScientist"; }

    class inst_type : public zNPC::zNPCInstance
    {
    public:
        inst_type(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
            : zNPCInstance(model_asset, type, npc_asset, npc_asset_size)
        {
        }

        virtual void create_data(void* mem)
        {
            npc_data = new (mem) zNPCScientist;
            npc_data->init(this);
            npc_data->reset();
        }
    };

    virtual S32 GetNPCType() { return eNPCType_Scientist; }
    virtual U32 GetShadowBoneIndex() { return 3; }
    virtual bool CanHelperAITarget() { return false; }
    virtual bool CanBeTargeted() { return false; }
    virtual F32 GetMeshCircleRadius() { return 0.7f; }
    virtual void init(zNPCInstance* init_inst);
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    virtual zNPCCombatInitData* GetCombatData();
    virtual void SetVariantFlags();
    virtual void BuildStateMachine();
    virtual void SetDefaultAndEventStates();
    virtual void update_npc(F32 dt);
    virtual void SetCombat();

private:
    // GUESSED NAMES
    zNPCScientistIdle* idleState;
    zNPCScientistInvestigate* investigateState;
    zNPCScientistScared* scaredState;
    zNPCScientistPoint* pointState;
    zNPCScientistComputer* computerState;
    zNPCScientistDeath* deathState;
    zNPCScientistCheer* cheerState;
};

}

#endif
