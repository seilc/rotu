#ifndef ZMRINCREDIBLEPLAYERACTIONS_H
#define ZMRINCREDIBLEPLAYERACTIONS_H

#include "zCommonPlayerActions.h"

enum ezMrIPlayerActions
{
    ezMrIPlayerActions_Carry = 0x12,
    ezMrIPlayerActions_CarriedHit,
    ezMrIPlayerActions_GrabWhif,
    ezMrIPlayerActions_Lift,
    ezMrIPlayerActions_Slam,
    ezMrIPlayerActions_Count
};

class zMrIPlayerCarry : public zPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezMrIPlayerActions_Carry; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void Setup();
    virtual void Begin();
    virtual void End();

    bool Carrying() { return grabbed != NULL; }
    void BreakGrab() { grabbed = NULL; }
    xEnt* GetCarried() { return grabbed; }
    F32 GetRadius() { return radius; }
    bool ExtraCarrySphere();
    U32 GetAnimCode() { return animCode; }

protected:
    U8 unkC[0x4];
    xEnt* grabbed;
    U8 unk14[0x4];
    U32 animCode;
    U8 unk1C[0x8C];
    F32 radius;
    U8 unkAC[0xB4];
};

class zMrIPlayerCarriedHit : public zPlayerHit
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezMrIPlayerActions_CarriedHit; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
};

class zMrIPlayerGrabWhif : public zPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezMrIPlayerActions_GrabWhif; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
};

class zMrIPlayerLift : public zPlayerInteraction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezMrIPlayerActions_Lift; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
};

class zMrIPlayerSlam : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezMrIPlayerActions_Slam; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Update(F32 dt);
    virtual void Setup();
    virtual void Begin();
    virtual void End();
    virtual void SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level);

    void AddAttacks(zCombatAttack* attackStates);

protected:
    U8 unkC[0x4];
};

class zMrIPlayerIdle : public zPlayerIdle
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zMrIPlayerSkidStop : public zPlayerSkidStop
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zMrIPlayerWalk : public zPlayerWalk
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zMrIPlayerRun : public zPlayerRun
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zMrIPlayerSlip : public zPlayerSlip
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zMrIPlayerJumpStart : public zPlayerJumpStart
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zMrIPlayerFall : public zPlayerFall
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zMrIPlayerLand : public zPlayerLand
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zMrIPlayerPunch : public zPlayerPunch
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level);

    void AddAttacks(zCombatAttack* attackStates, zCombatAttack::hitCallback hitCB);
};

class zMrIPlayerNuke : public zPlayerNuke
{
public:
    virtual void Reset();
    virtual void Update(F32 dt);
    virtual void Setup();
    virtual void Begin();
    virtual void Timestep(F32 dt);

protected:
    U8 unkC[0x38];
};

#endif
