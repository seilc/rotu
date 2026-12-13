#ifndef ZNPCRAT_H
#define ZNPCRAT_H

#include "zNPCCommon.h"
#include "zNPCMove.h"
#include "zNPCTypes.h"

class zNPCRatIdle : public zNPCCommonBehavior
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRatIdle"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }

    bool WaitTimeIsUp() { return waitTime <= 0.0f; }

private:
    // GUESSED NAMES
    F32 waitTime;
    F32 animTime;
};

class zNPCRatRun : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRatRun"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }

    bool HaveArrived() const { return arrived; }
    void PickDest();

private:
    // GUESSED NAMES
    xVec3 targetPos;
    F32 timeElapsed;
    bool arrived;
};

class zNPCRat : public zNPC::zNPCCommon
{
public:
    zNPCRat();

    static void create_anim_table(xAnimTable* table);

    virtual const char* get_type_name() const { return "zNPCRat"; }

    class inst_type : public zNPC::zNPCInstance
    {
    public:
        inst_type(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
            : zNPCInstance(model_asset, type, npc_asset, npc_asset_size)
        {
        }

        virtual void create_data(void* mem)
        {
            npc_data = new (mem) zNPCRat;
            npc_data->init(this);
            npc_data->reset();
        }
    };

    virtual S32 GetNPCType() { return eNPCType_Rat; }
    virtual bool CanBeTargeted() { return false; }
    virtual F32 GetMeshCircleRadius() { return 0.1f; }
    virtual bool FunkyCheatEffective() { return true; }
    virtual F32 GetFunkyCheatScale() { return 4.0f; }
    virtual void init(zNPC::zNPCInstance* init_inst);
    virtual void BuildStateMachine();
    virtual void SetDefaultAndEventStates();
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);

private:
    // GUESSED NAMES
    zNPCRatIdle* idleState;
    zNPCRatRun* moveState;
};

#endif
