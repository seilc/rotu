#ifndef ZMRINCREDIBLEPLAYERACTIONS_H
#define ZMRINCREDIBLEPLAYERACTIONS_H

#include "zCommonPlayerActions.h"
#include "zFXScreenCrack.h"
#include "zShrapnelEmitter.h"
#include "zSmashRing.h"
#include "zTransientModel.h"

// GUESSED NAMES
enum ezMrIPlayerActions
{
    ezMrIPlayerActions_Carry = 0x12,
    ezMrIPlayerActions_CarriedHit,
    ezMrIPlayerActions_GrabWhif,
    ezMrIPlayerActions_Lift,
    ezMrIPlayerActions_Slam,
    ezMrIPlayerActions_Count
};

struct zPlayerCarryInfo
{
    xEnt* grabbed;
    U32 grabbedModelID;
    U32 animCode;
    xEnt* throwTarget;
    xVec3 targetVelocity;
    U32 lerpedIn;
    xMat4x3 spin;
    xQuat startQuat;
    xQuat endQuat;
    xVec3 objScale;
    xVec3 physicsTranslation;
    F32 radius;
    const xVec3* currentTarget;
    xVec3 targetLastPosition;
    bool dontTarget;
    bool lobAtMe;
    bool orientToPlayer;
    bool destroyed;
    bool lastStaticCarry; // GUESSED NAME
    bool escaped; // GUESSED NAME
    F32 targetRot;
    F32 startRot;
    U32 grabTarget;
    xVec3 grabOffset;
    F32 grabLerpMin;
    F32 grabLerpMax;
    F32 grabLerpLast;
    U32 grabYclear;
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

    bool Carrying() { return carry.grabbed != NULL; }
    void BreakGrab() { carry.grabbed = NULL; }
    xEnt* GetCarried() { return carry.grabbed; }
    xEnt* GetGrabbed() { return grabFound; }
    F32 GetRadius() { return carry.radius; }
    void AddWhifTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddPunchTransitionsFrom(xAnimTable* table, const char* fromStates);
    bool GrabbedObjectKilled();
    void GetThrowTargets();
    bool ExtraCarrySphere();
    U32 GetAnimCode() { return carry.animCode; }
    void UpdateCarryAnimCode();
    void RemoveCarriedObject();
    void DoDrop();
    void DoThrow();
    void TryGrab();
    void UpdateGrabObject(F32 dt);

    PLAYER_ACTION_BEFORE(zMrIPlayerCarry, GrabCarryBeforeEnter)

    PLAYER_ACTION_DEST_CHECK(zMrIPlayerCarry, GrabCheck)
    PLAYER_ACTION_DEST_CHECK(zMrIPlayerCarry, WhifCheck)

    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, ControlOffCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, JumpCarryCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, AnyMoveCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, AnyStopCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, GrabThrowLight)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, CarriedObjectDestroyed)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, CarriedObjectEscaped)
    PLAYER_ACTION_CHECK(zMrIPlayerCarry, PickedUpCB)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, GrabKillIdleNormalCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, GrabKillIdleEnemyCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, GrabKillWalkNormalCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, GrabKillWalkEnemyCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, GrabKillRunNormalCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerCarry, GrabKillRunEnemyCheck)
    PLAYER_ACTION_CHECK(zMrIPlayerCarry, GrabThrowCB)

    PLAYER_ACTION_PUNCH_INTERRUPT_CHECK(zMrIPlayerCarry, GrabCheck)

protected:
    // GUESSED NAMES
    zPlayerCarryInfo carry;
    xEnt* grabFound;
    xEnt* tossObject;
    bool grabFailed;
    U8 unkF9[0x37];
    F32 grab_emit_remaining;
    F32 grab_dust_time;
    F32 total_grab_dust_time;
    xSndGroupHandle pickupSmall;
    xSndGroupHandle throwSmall;
    xSndGroupHandle pickupMed;
    xSndGroupHandle throwMed;
    xSndGroupHandle pickupLarge;
    xSndGroupHandle throwLarge;
    U8 unk154[0xC];
};

class zMrIPlayerCarriedHit : public zPlayerHit
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezMrIPlayerActions_CarriedHit; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);

    static const char* GetTransitionString() { return "CarriedHit#"; }

    PLAYER_ACTION_BEFORE(zMrIPlayerCarriedHit, GrabCarryBeforeEnter)

    PLAYER_ACTION_DEST_CHECK(zMrIPlayerCarriedHit, CarriedHitAnyCheck)
    PLAYER_ACTION_DEST_CHECK(zMrIPlayerCarriedHit, CarriedHitRunCheck)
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

    void AddPunchTransitionsFrom(xAnimTable* table, const char* fromStates);

    PLAYER_ACTION_DEST_CHECK(zMrIPlayerGrabWhif, StartCheck)

    PLAYER_ACTION_PUNCH_INTERRUPT_CHECK(zMrIPlayerGrabWhif, StartCheck)
};

class zMrIPlayerLift : public zPlayerInteraction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezMrIPlayerActions_Lift; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);

    PLAYER_ACTION_DEST_CHECK(zMrIPlayerLift, LiftGrabCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerLift, LiftTossCheck)
    PLAYER_ACTION_STATE_CHECK(zMrIPlayerLift, LiftDropCheck)
    PLAYER_ACTION_CHECK(zMrIPlayerLift, LiftStruggleCB)
    PLAYER_ACTION_CHECK(zMrIPlayerLift, LiftSuccessCB)
    PLAYER_ACTION_CHECK(zMrIPlayerLift, LiftDoneCB)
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

    static const char* GetTransitionString() { return "AttackSlam*"; }
    void AddAttacks(zCombatAttack* attackStates);

    PLAYER_ACTION_DEST_CHECK(zMrIPlayerSlam, SlamCheck)
    PLAYER_ACTION_CHECK(zMrIPlayerSlam, SlamFallCB)
    PLAYER_ACTION_CHECK(zMrIPlayerSlam, StartSlamEffectCB)

protected:
    // GUESSED NAMES
    U16 hitSource;
    bool streaking;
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

// UNUSED: needed to match (speculative code)
class zMrIPlayerDodge : public zPlayerDodge
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

#define MAX_SCREEN_CRACKS 5 // GUESSED NAME

class zMrIPlayerNuke : public zPlayerNuke
{
public:
    virtual void Reset();
    virtual void Update(F32 dt);
    virtual void Setup();
    virtual void Begin();
    virtual void Timestep(F32 dt);

    void EmitDust(const xVec3& pos, F32 dt);
    void EmitPebbles(const xVec3& pos, F32 dt);
    void DoSlam();
    void GetCrackPos(xVec2& pos);
    void CrackScreen();

protected:
    // GUESSED NAMES
    S32 slamCount;
    S32 crackCount;
    zSmashRingEmitter smashRing;
    zTransientModelEmitter debris;
    zShrapnelEmitterSphere shrapnel;
    zFXScreenCrack cracks[MAX_SCREEN_CRACKS];
    F32 dust_emit_remaining;
    F32 dust_emit_rate;
    F32 pebble_emit_remaining;
    F32 pebble_emit_rate;
};

#endif
