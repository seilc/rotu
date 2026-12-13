#ifndef ZFROZONEPLAYERACTIONS_H
#define ZFROZONEPLAYERACTIONS_H

#include "zCommonPlayerActions.h"
#include "zFXFrozoneDodge.h"
#include "zShowerSystem.h"

// GUESSED NAMES
enum ezFrozonePlayerActions
{
    ezFrozonePlayerActions_Freeze = 0x12,
    ezFrozonePlayerActions_IceGlide,
    ezFrozonePlayerActions_Bridge,
    ezFrozonePlayerActions_Count
};

class zFrozonePlayerFreeze : public zCommonPlayerAction
{
public:
    // GUESSED NAMES
    enum RotateDir
    {
        ROTATE_LEFT,
        ROTATE_RIGHT,
        ROTATE_NONE
    };

    F32 GetFreezeRayRange() const;
    virtual U32 GetID() { return ezFrozonePlayerActions_Freeze; }
    virtual void Reset();
    virtual void Begin();
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    void AddLandingTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual void AddPunchTransitionsFrom(xAnimTable* table, const char* fromStates);

    PLAYER_ACTION_STATE_CHECK(zFrozonePlayerFreeze, RotateRightCheck)
    PLAYER_ACTION_STATE_CHECK(zFrozonePlayerFreeze, RotateLeftCheck)
    PLAYER_ACTION_STATE_CHECK(zFrozonePlayerFreeze, RotateNoneCheck)
    PLAYER_ACTION_DEST_CHECK(zFrozonePlayerFreeze, StartCheck)
    PLAYER_ACTION_DEST_CHECK(zFrozonePlayerFreeze, RotateLeftStartCheck)
    PLAYER_ACTION_DEST_CHECK(zFrozonePlayerFreeze, RotateRightStartCheck)
    PLAYER_ACTION_DEST_CHECK(zFrozonePlayerFreeze, RotateNoneStartCheck)
    PLAYER_ACTION_DEST_CHECK(zFrozonePlayerFreeze, StartLandCheck)
    PLAYER_ACTION_STATE_CHECK(zFrozonePlayerFreeze, ButtonOffCheck)
    PLAYER_ACTION_CHECK(zFrozonePlayerFreeze, StartFreezeAttackCB)
    PLAYER_ACTION_CHECK(zFrozonePlayerFreeze, StopFreezeAttackCB)

    PLAYER_ACTION_PUNCH_INTERRUPT_CHECK(zFrozonePlayerFreeze, StartCheck)
    PLAYER_ACTION_PUNCH_INTERRUPT_CHECK(zFrozonePlayerFreeze, RotateLeftStartCheck)
    PLAYER_ACTION_PUNCH_INTERRUPT_CHECK(zFrozonePlayerFreeze, RotateRightStartCheck)
    PLAYER_ACTION_PUNCH_INTERRUPT_CHECK(zFrozonePlayerFreeze, RotateNoneStartCheck)

    virtual void EndUpdate(F32 dt);
    void GetFreezeRayOrigin(xVec3& origin);
    void FrozenObjectFountainCollision(const xRay3& ray);
    void FreezeRayCollision(F32 dt);
    F32 GetTurnValue();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Timestep(F32 dt);
    virtual void End();
    virtual void SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level);

    void IceGlided()
    {
        waitForRelease = true;
        buttonReleased = false;
    }

protected:
    // GUESSED NAMES
    bool freezing;
    bool buttonReleased;
    bool stopped;
    bool waitForRelease;
    RotateDir rotateDir;
    zCommonPlayerUpgradeLevel upgradeLevel;
    U32 streamID;
};

class zFrozonePlayerIceGlide : public zPlayerAction
{
public:
    virtual U32 GetID() { return ezFrozonePlayerActions_IceGlide; }
    virtual void Reset();
    virtual void Begin();
    virtual void Timestep(F32 dt);
    virtual void PostControlUpdate(F32 dt);
    virtual void End();
    void ReactToNPCHit(zNPC::zNPCCommon* npc, const zCombatAttack* attack);
    virtual bool CollisionResponse(const xVec3& pos, const SphereCollisionResults& results, xVec3& depen);
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);

    PLAYER_ACTION_DEST_CHECK(zFrozonePlayerIceGlide, StartGlideCheck)
    PLAYER_ACTION_STATE_CHECK(zFrozonePlayerIceGlide, StopGlideCheck)
    PLAYER_ACTION_STATE_CHECK(zFrozonePlayerIceGlide, HitFrozenNPCCheck)
    PLAYER_ACTION_CHECK(zFrozonePlayerIceGlide, HitFrozenNPCDoneCB)
    PLAYER_ACTION_CHECK(zFrozonePlayerIceGlide, CycleStartCB)
    PLAYER_ACTION_CHECK(zFrozonePlayerIceGlide, FallStartCB)

    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    void AddAttacks(zCombatAttack* attackStates);
    bool CloseToGround();
    virtual void Update(F32 dt);
    virtual void SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level);

    void SetNoGlideTrigger(const zEntTrigger* t)
    {
        trigger = t;
    }

    void Stop()
    {
        stop = true;
    }

protected:
    // GUESSED NAMES
    F32 glideTime;
    F32 speed;
    F32 verticalSpeed;
    F32 acceleration;
    F32 distance;
    F32 blendVelocity;
    F32 blend;
    bool buttonReleased;
    bool stop;
    bool glideLocked;
    bool actionButton;
    bool falling;
    bool hitFrozenNPC;
    bool blasted;
    U8 lastHitObjectCount;
    const zEntTrigger* trigger;
};

class zFrozonePlayerIdle : public zPlayerIdle
{
public:
    static void AddTransitionsTo(zPlayerActionManager* manager, xAnimTable* table, const char* state);
    virtual void AddActionTransitions(xAnimTable* table);
};

class zFrozonePlayerSkidStop : public zPlayerSkidStop
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zFrozonePlayerSlip : public zPlayerSlip
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zFrozonePlayerWalk : public zPlayerWalk
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zFrozonePlayerRun : public zPlayerRun
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zFrozonePlayerFall : public zPlayerFall
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zFrozonePlayerLand : public zPlayerLand
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zFrozonePlayerJumpStart : public zPlayerJumpStart
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zFrozonePlayerLedge : public zPlayerLedge
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zFrozonePlayerDodge : public zPlayerDodge
{
    friend class zFXFrozoneDodge;

public:
    virtual void Setup();
    virtual void Begin();
    virtual void End();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void AddActionTransitions(xAnimTable* table);

    PLAYER_ACTION_STATE_CHECK(zFrozonePlayerDodge, DodgeFreezeCheck)

protected:
    zFXFrozoneDodge fx; // GUESSED NAME
};

class zFrozonePlayerNuke : public zPlayerNuke, public zShowerCBInterface
{
public:
    virtual void Setup();
    virtual void Reset();
    virtual void Begin();
    virtual void Collide(const xVec3& pos);
    virtual void Update(F32 dt);
    virtual void End();

protected:
    // GUESSED NAMES
    zShowerSystem shower;
    bool visualStarted;
    U32 leftStream;
    U32 rightStream;
    F32 time;
};

class zFrozonePlayerBridge : public zPlayerInteraction
{
public:
    virtual U32 GetID() { return ezFrozonePlayerActions_Bridge; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);

    PLAYER_ACTION_DEST_CHECK(zFrozonePlayerBridge, StartCheck)
    PLAYER_ACTION_STATE_CHECK(zFrozonePlayerBridge, DoneCheck)

    void GetRay(xRay3& ray);
    void SetLerp(const xVec3& dir, F32 dt);
    virtual void Update(F32 dt);

    PLAYER_ACTION_CHECK(zFrozonePlayerBridge, StartedCB)
    PLAYER_ACTION_CHECK(zFrozonePlayerBridge, DoneCB)

    virtual void Reset();
    virtual void End();

protected:
    U32 stream; // GUESSED NAME
};

class zFrozonePlayerPunch : public zPlayerPunch
{
public:
    virtual void SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level);
    virtual void Update(F32 dt);
    virtual void UpdateAttackStates(zCombatAttack* attackStates);
    void AddAttacks(zCombatAttack* attackStates, zCombatAttack::hitCallback hitCB);
    virtual void AddActionTransitions(xAnimTable* table);
};

#endif
