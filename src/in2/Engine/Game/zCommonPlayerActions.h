#ifndef ZCOMMONPLAYERACTIONS_H
#define ZCOMMONPLAYERACTIONS_H

#include "zCombatAttack.h"
#include "zCommonPlayer.h"
#include "zInteraction.h"

// GUESSED NAMES
enum ezCommonPlayerActions
{
    ezCommonPlayerActions_Idle,
    ezCommonPlayerActions_SkidStop,
    ezCommonPlayerActions_Walk,
    ezCommonPlayerActions_Run,
    ezCommonPlayerActions_Slip,
    ezCommonPlayerActions_Jump,
    ezCommonPlayerActions_Fall,
    ezCommonPlayerActions_Land,
    ezCommonPlayerActions_Triggered,
    ezCommonPlayerActions_Dodge,
    ezCommonPlayerActions_Ledge,
    ezCommonPlayerActions_Hit,
    ezCommonPlayerActions_Launch,
    ezCommonPlayerActions_Defeated,
    ezCommonPlayerActions_Punch,
    ezCommonPlayerActions_Nuke,
    ezCommonPlayerActions_SwitchLever,
    ezCommonPlayerActions_Cheat
};

class zCommonPlayerAction : public zPlayerAction
{
public:
    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, LandCheck)
    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, FallCheck)
    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, WalkAnyCheck)
    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, RunAnyCheck)
};

class zPlayerIdle : public zPlayerAction
{
public:
    static const char* GetTransitionString() { return "Idle*"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddRunningLandTransitionsFrom(xAnimTable* table, const char* fromStates);
    static void AddTransitionsTo(zPlayerActionManager* manager, xAnimTable* table, const char* state);
    virtual U32 GetID() { return ezCommonPlayerActions_Idle; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Begin();

    PLAYER_ACTION_DEST_CHECK(zPlayerIdle, IdleNormalCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerIdle, IdleEnemyCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerIdle, InactiveCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerIdle, AIInactiveCheck)
    PLAYER_ACTION_CHECK(zPlayerIdle, FrontPlayerHitCheck)
    PLAYER_ACTION_CHECK(zPlayerIdle, BackPlayerHitCheck)
    U32 IdleAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    PLAYER_ACTION_CHECK(zPlayerIdle, IdleCB)
    PLAYER_ACTION_CHECK(zPlayerIdle, InactiveIdleCB)

    PLAYER_ACTION_BEFORE(zPlayerIdle, IdleBeforeHandler12)
    PLAYER_ACTION_BEFORE(zPlayerIdle, IdleBeforeHandler3)
    PLAYER_ACTION_BEFORE(zPlayerIdle, IdleBeforeHandler4)
    void IdleBeforeHandler(xAnimPlay* play, xAnimState* state, xAnimFile** extras, U32 extraCount);
};

class zPlayerSkidStop : public zPlayerAction
{
public:
    static const char* GetTransitionString() { return "SkidStop#"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_SkidStop; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Begin();

    PLAYER_ACTION_DEST_CHECK(zPlayerSkidStop, IdleNormalStopCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerSkidStop, IdleEnemyStopCheck)
};

class zPlayerWalk : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "Walk#"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddRunNormalTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddRunEnemyTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual U32 GetID() { return ezCommonPlayerActions_Walk; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);

    PLAYER_ACTION_DEST_CHECK(zPlayerWalk, WalkNormalCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerWalk, WalkEnemyCheck)
};

class zPlayerRun : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "Run#"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddWalkNormalTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddWalkEnemyTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual U32 GetID() { return ezCommonPlayerActions_Run; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);

    PLAYER_ACTION_DEST_CHECK(zPlayerRun, RunNormalCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerRun, RunEnemyCheck)
};

class zPlayerSlip : public zPlayerAction
{
public:
    static const char* GetTransitionString() { return "Slip#"; }

    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Slip; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);

    PLAYER_ACTION_DEST_CHECK(zPlayerSlip, SlipCheck)
};

class zPlayerJumpStart : public zPlayerAction
{
public:
    static const char* GetTransitionString() { return "JumpStart#"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddRunningTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual U32 GetID() { return ezCommonPlayerActions_Jump; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Begin();

    PLAYER_ACTION_DEST_CHECK(zPlayerJumpStart, JumpCheck)
};

class zPlayerFall : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "Fall*"; }

    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddRunningTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddMatchedTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual U32 GetID() { return ezCommonPlayerActions_Fall; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
};

class zPlayerLand : public zCommonPlayerAction
{
public:
    virtual U32 GetID() { return ezCommonPlayerActions_Land; }
    static const char* GetTransitionString() { return "Land*"; }

    PLAYER_ACTION_DEST_CHECK(zPlayerLand, LandWalkCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerLand, LandRunCheck)

    PLAYER_ACTION_BEFORE(zPlayerLand, LandBeforeEnter)

    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddHighTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Begin();

protected:
    U32 landHint;
};

class zPlayerTriggered : public zPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Triggered; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void End();

    PLAYER_ACTION_DEST_CHECK(zPlayerTriggered, TriggeredAnimCheck)

    void TriggerAnim(S32 index, xBase* sender);

    static const S32 numTriggeredAnims = 4;

protected:
    xAnimState* triggeredAnims[numTriggeredAnims];
    xBase* triggeredAnimSender;
    S32 triggeredAnimIndex;
};

class zPlayerDodge : public zPlayerAction
{
public:
    enum DodgeState
    {
        DODGE_NONE,
        DODGE_START,
        DODGE_EXECUTE
    };

    enum DodgeDir
    {
        DODGE_FRONT,
        DODGE_LEFT,
        DODGE_BACK,
        DODGE_RIGHT
    };

    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Dodge; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Begin();
    virtual void End();
    virtual void Timestep(F32 dt);

    void AddAttacks(zCombatAttack* attackStates, U16 dodgeBone, zCombatAttack::hitCallback hitCB);
    void StartDodgeBlur();
    void StopDodgeBlur();

    PLAYER_ACTION_DEST_CHECK(zPlayerDodge, DodgeFrontCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerDodge, DodgeLeftCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerDodge, DodgeBackCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerDodge, DodgeRightCheck)

    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgeJumpCheck)
    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgeWalk1Check)
    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgeWalk2Check)
    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgeRun1Check)
    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgeRun2Check)
    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgePunchCheck)
    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgeNukeCheck)

protected:
    DodgeState dodgeState;
    DodgeDir dodgeDir;
    F32 dodgeDRot;
    bool dodgeBlurring;
    F32 dodgeRollVelocity;
    F32 dodgeRunVelocity;
    F32 dodgeTimer;
};

class zPlayerLedge : public zPlayerAction
{
public:
    static const char* GetTransitionString() { return "LedgeLand01"; }

    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Ledge; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();

    PLAYER_ACTION_DEST_CHECK(zPlayerLedge, LedgeGrabCheck)
    PLAYER_ACTION_CHECK(zPlayerLedge, LedgeGrabUpCB)

    void AddAttacks(zCombatAttack* attackStates, U16 bone, zCombatAttack::hitCallback hitCB);
};

class zPlayerHit : public zPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Hit; }

    PLAYER_ACTION_DEST_CHECK(zPlayerHit, HitFrontCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerHit, HitBackCheck)

    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void End();
};

class zPlayerLaunch : public zCommonPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Launch; }

    PLAYER_ACTION_DEST_CHECK(zPlayerLaunch, LaunchFrontCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerLaunch, LaunchBackCheck)
    PLAYER_ACTION_CHECK(zPlayerLaunch, HitLandCB)

    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void End();
};

class zPlayerDefeated : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddMovingTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddLandFrontTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddLandBackTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddFallTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddGooTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddGooTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Defeated; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
    void SwitchPlayers();

    PLAYER_ACTION_DEST_CHECK(zPlayerDefeated, DeathCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerDefeated, LandDeadCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerDefeated, FallHitCheck)
    PLAYER_ACTION_CHECK(zPlayerDefeated, FallHitCB)
    PLAYER_ACTION_DEST_CHECK(zPlayerDefeated, FallInGooCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerDefeated, FallToDeathCheck)
    PLAYER_ACTION_STATE_CHECK(zPlayerDefeated, StandUpCheck)
    PLAYER_ACTION_STATE_CHECK(zPlayerDefeated, WalkOnCheck)
    PLAYER_ACTION_CHECK(zPlayerDefeated, EndCB)

protected:
    // GUESSED NAMES
    F32 recoverTimer;
    F32 switchTimer;
    bool canStandUp;
    bool waitingForWalkOn;
};

class zPlayerCheat : public zPlayerAction
{
public:
    virtual U32 GetID() { return ezCommonPlayerActions_Cheat; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);

    PLAYER_ACTION_DEST_CHECK(zPlayerCheat, CheatBeginCheck)

    PLAYER_ACTION_STATE_CHECK(zPlayerCheat, CheatEndCheck)
};

class zPlayerPunch : public zPlayerAction
{
public:
    static const char* GetTransitionString() { return "AttackPunch*"; }
    virtual U32 GetID() { return ezCommonPlayerActions_Punch; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
    virtual void SetUpgradeLevel(zCombatAttack*, zCommonPlayerUpgradeLevel) {}

    U32 PunchInterruptCheck(xAnimTransition* tran, xAnimSingle* anim);

    PLAYER_ACTION_CHECK(zPlayerPunch, Punch1CB)
    PLAYER_ACTION_CHECK(zPlayerPunch, Punch2CB)
    PLAYER_ACTION_CHECK(zPlayerPunch, Punch3CB)
    PLAYER_ACTION_CHECK(zPlayerPunch, Punch4CB)

    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchButtonCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchNoFinishCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchNoFinishCheck0)
    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchNoFinishCheck1)
    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchNoFinishCheck2)
    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchFinishCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchFinishCheck0)
    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchFinishCheck1)
    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchFinishCheck2)
};

class zPlayerNuke : public zPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Nuke; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Begin();
    virtual void End();

    PLAYER_ACTION_DEST_CHECK(zPlayerNuke, NukeCheck)
};

class zPlayerInteraction : public zPlayerAction
{
public:
    virtual void Begin();
    virtual void End();

    PLAYER_ACTION_STATE_CHECK(zPlayerInteraction, NotInteractingCheck)
    U32 StartCheck(zInteractionType type);
};

class zPlayerSwitchLever : public zPlayerInteraction
{
public:
    zPlayerSwitchLever(F32 switchTime) : switchTime(switchTime) {}

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_SwitchLever; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();

    PLAYER_ACTION_CHECK(zPlayerSwitchLever, LandCB)
    U32 TurnCheck(zSwitchLeverState state);
    PLAYER_ACTION_DEST_CHECK(zPlayerSwitchLever, TurnOffCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerSwitchLever, TurnOnCheck)

protected:
    F32 switchTime;
    bool started;
};

extern F32 zPlayerDodge_delay;

void zCommonPlayerActionsNormalTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* fromState, U16 priority, F32 blend, U32 flags = 0, U32 userFlags = 0);

#endif
