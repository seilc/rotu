#ifndef ZHELPERAI_H
#define ZHELPERAI_H

#include "xMath3.h"
#include "xVec3.h"
#include "zMeshPosition.h"

class zHelperAI;
class zPlayerInput;
struct xEnt;
struct zEntTrigger;
struct zPlayer;
struct zScene;

namespace zNPC {
class zNPCCommon;
}

class zHelperAIState
{
public:
    enum eHelperAIState
    {
        // GUESSED NAMES
        eHelperAIState_Follow,
        eHelperAIState_CloseFollow,
        eHelperAIState_Guard,
        eHelperAIState_Attack,
        eHelperAIState_GetOutOfHumanPlayersWay,
        eHelperAIState_GetOutOfNoEnterVolume,
        eHelperAIState_WalkOnScreen,
        eHelperAIState_Count
    };

    virtual void EnterState() = 0;
    virtual void UpdateState(F32 dt) = 0;
    virtual void ExitState() = 0;
    virtual void SceneEnter() = 0;
    virtual void SwitchNavMesh(F32 dt) = 0;
    virtual void PlaySndEnter() = 0;

    void SetOwner(zHelperAI* newOwner);
    void SetStateID(eHelperAIState id);

    // GUESSED NAMES
    zHelperAI* owner;
    eHelperAIState stateID;
};

class FollowHumanPlayerState : public zHelperAIState
{
public:
    FollowHumanPlayerState();

    void SetFollowDistances(F32 farDistance, F32 nearDistance);
    void SceneEnter();
    void PlaySndEnter();
    void EnterState();
    void UpdateState(F32 dt);
    void ExitState();
    void SwitchNavMesh(F32 dt);

    // GUESSED NAMES
    bool entered;
    F32 farDistance;
    F32 nearDistance;
};

class GuardPositionState : public zHelperAIState
{
public:
    GuardPositionState();

    void SceneEnter();
    void PlaySndEnter();
    bool MovingToGuardPos();
    void EnterState();
    void UpdateState(F32 dt);
    bool InvalidateGuardPosition(xEnt& ent);
    void InvalidateGuardPosition();
    void ExitState();
    void SwitchNavMesh(F32 dt);

    // GUESSED NAMES
    zMeshPosition guardPos;
    bool movingToGuardPos;
    F32 blockedTimer;
    bool keepGuardPos;
    xMat4x3 driveMat;
    xEnt* driveEnt;
};

class AttackState : public zHelperAIState
{
public:
    AttackState();

    void SceneEnter();
    void PlaySndEnter();
    void PlaySndDoSpecialMove();
    void PlaySndDisengageAttackState();
    void EnterState();
    void UpdateState(F32 dt);
    void ExitState();
    bool FinishedAttacking(F32 dt);
    bool DecideToAttack(F32 dt);
    bool DoSpecialMove(F32 dt);
    bool FinishedSpecialMove();
    void SwitchNavMesh(F32 dt);

    // GUESSED NAMES
    zNPC::zNPCCommon* target;
    F32 specialMoveTimer;
    F32 jumpAttackTimer;
    F32 comboTimer;
    F32 attackInterval;
    U32 specialMoveAttacks;
    F32 blockedTimer;
    bool blocked;
};

class GetOutOfHumanPlayersWayState : public zHelperAIState
{
public:
    void SceneEnter();
    void PlaySndEnter();
    void SetMoveAwayParameters(F32 minDistance, F32 maxDistance, F32 moveTime, F32 getOutOfWayDelay, xVec3* awayFrom,
                               bool reverse, bool towardHuman);
    void EnterState();
    void UpdateState(F32 dt);
    void ExitState();
    void SwitchNavMesh(F32 dt);
    bool FinishedMovingAway(F32 dt);

    // GUESSED NAMES
    bool moving;
    F32 moveTimer;
    F32 moveTime;
    F32 minDistance;
    F32 maxDistance;
    F32 getOutOfWayDelay;
    xVec3* awayFrom;
    U8 unk28[0x8];
    zMeshPosition targetPos;
    bool reverse;
    bool towardHuman;
};

class GetOutOfNoEnterVolumeState : public zHelperAIState
{
public:
    void SceneEnter();
    void PlaySndEnter();
    void EnterState();
    void UpdateState(F32 dt);
    void ExitState();
    void SwitchNavMesh(F32 dt);
    bool FinishedGettingOut(F32 dt);

    // GUESSED NAMES
    bool moving;
    zMeshPosition targetPos;
    F32 timeLeft;
};

class zHelperAI
{
public:
    // GUESSED NAMES
    enum eProjectileDecision
    {
        eProjectileDecision_None,
        eProjectileDecision_Dodge,
        eProjectileDecision_DodgeLarge,
        eProjectileDecision_Freeze
    };

    zHelperAI();
    ~zHelperAI();

    void SceneEnter(zScene* scene);
    void SceneExit(zScene* scene);
    void Reset();
    void SetPlayer(zPlayer* newPlayer);
    zPlayer* GetHumanPlayer() const;
    void SetPlayerInput(zPlayerInput* input);
    void EnableAttackState(bool enable);
    void SetCurrentState(zHelperAIState::eHelperAIState state);
    zHelperAIState::eHelperAIState GetPrevState() const;
    void WalkOnScreen(zPlayerInput* input);
    void WorldToAnalogDeflection(F32 x, F32 z, F32* analogX, F32* analogY);
    void DoStaticCollisions();
    bool SwitchToAttackState(F32 dt);
    bool GetOutOfHumanPlayersWay(F32 dt);
    void ClearStaticCollisions();
    bool CheckJumpAndNoEnterVolumes(xVec3 direction, F32 radius, U32 triggerFilter, U32 entFilter);
    bool OkToJump() const;
    bool JumpIfNeeded(zMeshPosition& start, zMeshPosition& end, xVec3& direction);
    bool IsNearNoEnterVolume(xVec3 direction, F32 radius);
    xVec3 ChooseBestMoveDirection(xVec3 direction, F32 distance, F32 minDistance, bool towardHuman);
    void FreezeProjectiles(F32 dt);
    void DodgeProjectiles(F32 dt);
    void GetProjectileDecision(F32 dt);
    void MakeProjectileDecision(F32 dt);
    void Update(F32 dt);
    bool IsInteractioning() const;
    void SwitchNavMesh(F32 dt);
    bool IsOkToGuard();
    void Portaling(U32 portal);
    void AttackEntInTheWay();
    void FaceToCameraAt(F32 dt);
    void InvalidateGuardPosition(xEnt& ent);

    zHelperAIState::eHelperAIState GetCurrentState() const { return currentState; }

    static U8 ProjectileDecisionTable[3][3];

    // GUESSED NAMES
    FollowHumanPlayerState followState;
    FollowHumanPlayerState closeFollowState;
    GuardPositionState guardState;
    AttackState attackState;
    GetOutOfHumanPlayersWayState getOutOfWayState;
    GetOutOfNoEnterVolumeState getOutOfNoEnterVolumeState;
    FollowHumanPlayerState walkOnScreenState;
    zPlayer* player;
    F32 humanDistance;
    F32 offScreenTimer;
    zPlayerInput* playerInput;
    zHelperAIState::eHelperAIState currentState;
    zHelperAIState::eHelperAIState prevState;
    zHelperAIState* states[zHelperAIState::eHelperAIState_Count];
    S32 staticCollisionCount;
    S32 npcCollisionCount;
    U32 attackCount;
    bool attackStateEnabled;
    F32 attackDelay;
    F32 attackRange;
    bool comboEnabled;
    F32 getOutOfWayTimer;
    zEntTrigger* noEnterVolume;
    zEntTrigger* jumpVolume;
    xVec3 jumpLandingPos;
    xVec3 jumpDirection;
    bool interactioning;
    bool reactingToProjectile;
    F32 freezeTurnTimer;
    F32 freezeCooldown;
    eProjectileDecision projectileDecision;
    bool projectileDecisionMade;
    F32 projectileDecisionTimer;
    zNPC::zNPCCommon* attackTarget;
    F32 faceCameraDelay;
    F32 faceCameraTurnTimer;
    U8 unk204[0xC];
};

#endif
