#ifndef ZPLAYERACTION_H
#define ZPLAYERACTION_H

#include "zEnt.h"

class zPlayerActionManager;
struct zCommonPlayer;
struct SphereCollisionResults;

class zPlayerAction
{
    friend class zPlayerActionManager;

protected:
    zPlayerActionManager* manager;
    zCommonPlayer* player;

public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
    {
        AddTransitionsFrom(table, fromStates, 1000, 0.15f, 0, 0);
    }

    virtual void AddTransitionsFrom(xAnimTable*, const char*, U16, F32, U32, U32) {}
    virtual U32 GetID() = 0;
    virtual void AddStates(xAnimTable*) {}
    virtual void AddInternalTransitions(xAnimTable*) {}
    virtual void AddActionTransitions(xAnimTable*) {}
    virtual void Reset() {}
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void BeginUpdate(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    virtual void Setup() {}
    virtual void Begin() {}
    virtual void End() {}
    virtual void Timestep(F32) {}
    virtual void PostControlUpdate(F32) {}

    static void AddActionTransition(xAnimTable* table, const char* source, const char* dest, xAnimTransitionCallback condition, U16 priority, F32 blend, U32 flags, U32 userFlags);
    xAnimState* NewState(xAnimTable* table, const char* name, U32 flags, U32 userFlags, F32 speed = 1.0f, F32* boneBlend = NULL, F32* timeSnap = NULL, F32 fadeRecip = 0.0f, U16* fadeOffset = NULL, xAnimBeforeEnterCallback beforeEnter = NULL, xAnimStateCallback stateCallback = NULL, xAnimBeforeAnimMatricesCallback beforeAnimMatrices = NULL);
    void NewStateMany(xAnimTable* table, const char* name, S32 howMany, U32 flags, U32 userFlags, F32 speed, F32* boneBlend, F32* timeSnap, F32 fadeRecip, U16* fadeOffset, xAnimBeforeEnterCallback beforeEnter, xAnimStateCallback stateCallback = NULL, xAnimBeforeAnimMatricesCallback beforeAnimMatrices = NULL);
    static U32 ActionChange(xAnimTransition* tran, xAnimSingle*, void*);
};

// GUESSED NAME
#define PLAYER_ACTION_CHECK(cls, name)                                                            \
    U32 name(xAnimTransition*, xAnimSingle*);                                                     \
    static U32 an##name(xAnimTransition* tran, xAnimSingle* anim, void*)                          \
    {                                                                                             \
        return ((cls*)anim->State->CallbackData)->name(tran, anim);                               \
    }

// GUESSED NAME
#define PLAYER_ACTION_DEST_CHECK(cls, name)                                                       \
    U32 name(xAnimTransition*, xAnimSingle*);                                                     \
    static U32 an##name(xAnimTransition* tran, xAnimSingle* anim, void*)                          \
    {                                                                                             \
        return ((cls*)tran->Dest->CallbackData)->name(tran, anim);                                \
    }

// GUESSED NAME
#define PLAYER_ACTION_STATE_CHECK(cls, name)                                                      \
    U32 name(xAnimTransition*, xAnimSingle*);                                                     \
    static U32 an##name(xAnimTransition* tran, xAnimSingle* anim, void*)                          \
    {                                                                                             \
        return ((cls*)anim->State->CallbackData)->name(tran, anim);                               \
    }

// GUESSED NAME
#define PLAYER_ACTION_BEFORE(cls, name)                                                           \
    void name(xAnimPlay*, xAnimState*);                                                           \
    static void an##name(xAnimPlay* play, xAnimState* state, void*)                               \
    {                                                                                             \
        ((cls*)state->CallbackData)->name(play, state);                                           \
    }

// GUESSED NAME
#define PLAYER_ACTION_PUNCH_INTERRUPT_CHECK(cls, name)                                            \
    static U32 anPunchInterrupt##name(xAnimTransition* tran, xAnimSingle* anim, void*)            \
    {                                                                                             \
        return ((zPlayerPunch*)anim->State->CallbackData)->PunchInterruptCheck(tran, anim) &&     \
               ((cls*)tran->Dest->CallbackData)->name(tran, anim);                                \
    }

class zPlayerActionManager
{
public:
    zPlayerActionManager() : actionList(NULL)
    {
    }

    void SetCurrentAction(zPlayerAction* newCurrentAction);
    U32 GetCurrentActionID() const;
    void Init(U32 actionCount);
    void Add(zCommonPlayer* player, zPlayerAction* action);
    void Setup();
    void Reset();
    void BeginUpdate(F32 dt);
    void Update(F32 dt);
    void EndUpdate(F32 dt);
    void Move(xScene* s, F32 dt, xEntFrame* frame);
    void PostControlUpdate(F32 dt);
    bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    void AddStates(xAnimTable* table);
    void AddTransitions(xAnimTable* table);
    void AddStandardTransitionsTo(U32 actionID, xAnimTable* table, const char* fromStates);
    void AddTransitionsTo(U32 actionID, xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    zPlayerAction* GetAction(U32 actionID);
    zPlayerAction* GetAction(U32 actionID) const;

protected:
    zPlayerAction** actionList;
    zPlayerAction* currentAction;
    U32 listSize;
};

#endif
