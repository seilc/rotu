#ifndef ZNPCMELEE_H
#define ZNPCMELEE_H

#include "xCounter.h"
#include "xDecal.h"
#include "zEntTrigger.h"
#include "zExplosion.h"
#include "zNPCJump.h"
#include "zNPCMove.h"

#include <rwcore.h>

// GUESSED NAMES
#define MAX_MELEE_SPARKS 3
#define NUM_MELEE_SPARK_BONES 11

struct zCutsceneMgr;
struct NCINEntry;
struct RpAtomic;
struct zShrapnelAsset;
struct xFXRibbon;
class zForceFieldEffect;
class zNPCCoverPoint;
struct zPlayer;
struct xMovePoint;

namespace zNPC {

class zNPCMelee;
class zNPCMeleeDeath;
class zNPCMeleeChooseAttack;
class zNPCMeleeChase;
class zNPCMeleeShuffleAndTaunt;
class zNPCMeleeStepIn;
class zNPCMeleeFrozen;
class zNPCMeleeThaw;
class zNPCMeleeDefaultJumpSpawn;
class zNPCMeleeFrozenProjectile;
class zNPCMeleeScare;
class zNPCMeleeBlock;
class zNPCMeleeBlockHit;
class zNPCMeleeJumpTransient;
class zNPCMeleeDamageStanding;
class zNPCMeleeCover;
class zNPCMeleeSwitchLever;
class zNPCMeleeRunaway;
class zNPCMeleeRunawayWait;
class zNPCMeleeReturnToArea;
class zNPCMeleeWaitInArea;
class zNPCIncidentalMoveTo;
class zNPCIncidentalPerformAction;

class zNPCMeleePatrol : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleePatrol"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool CanBeInterruptedForIncidental() { return true; }

    void SetTargetMovePoint(xBase* movePoint);

    xMovePoint* targetMovePoint; // GUESSED NAME
};

class zNPCMeleeIdle : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeIdle"; }
    virtual bool systemEvent(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual void setup();
    virtual bool grabbable(GrabType) { return true; }
};

class zNPCMeleeNotice : public zNPCCommonBehavior
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeNotice"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
};

class zNPCMeleeCombatIdle : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeCombatIdle"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool CanBeInterruptedForIncidental() { return true; }

    F32 waitTimer; // GUESSED NAME
};

class zNPCMeleeEscapeNoEnterVolume : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeEscapeNoEnterVolume"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool TreatNoEnterAsCollision() { return false; }

    // GUESSED NAMES
    bool escaped;
    xTriggerAsset* triggerAsset;
    xVec3 escapePos;
};

class zNPCMeleeWaitNoEnterVolume : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeWaitNoEnterVolume"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);

    bool DoneTaunting();
    U32 VolumeOn() { return xEntIsEnabled(noEnterVolume); }
    void SetNoEnterVolume(zEntTrigger* volume) { noEnterVolume = volume; }

    // GUESSED NAMES
    zEntTrigger* noEnterVolume;
    F32 waitTimer;
    F32 tauntTimer;
    F32 alertTimer;
};

class zNPCMeleeJumpBase : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeJumpBase"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool TreatNoEnterAsCollision() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual void NoEnterCollision(zEntTrigger* trigger);
    virtual bool CanBeFrozen() { return false; }
    virtual void JumpInit(const xVec3& target, F32 height);
    virtual void JumpInit(const xVec3& target, const xVec3&);
    virtual bool IsJumpComplete();

    // GUESSED NAMES
    zNPCJump jump;
    F32 jumpHeight;
    xVec3 jumpPeak;
    xVec3 jumpTarget;
    bool startJump;
    bool faceJumpDirection;
    bool jumpComplete;
    bool landed;
    F32 dustEmitRemaining;
    F32 dustTimer;
};

class zNPCMeleeJumpTransient : public zNPCMeleeJumpBase
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeJumpTransient"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool isTransientComplete();
};

class zNPCMeleeStepIn : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeStepIn"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void NoEnterCollision(zEntTrigger* trigger);
};

class zNPCMeleeShuffleAndTaunt : public zNPCMove
{
public:
    enum
    {
        // GUESSED NAMES
        SHUFFLE,
        TAUNT,
        WAIT,
        SIDE_LEFT,
        SIDE_RIGHT
    };

    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeShuffleAndTaunt"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool CanBeInterruptedForIncidental() { return true; }

    void ShuffleToWeakSide();

    // GUESSED NAMES
    S32 state;
    F32 stateTimer;
    S32 side;
    xEnt* target;
    F32 chaseDistance;
    bool skipWait;
    F32 dustEmitRemaining;
    F32 waitTimer;
};

class zNPCWidgetAttack
{
public:
    void enter(zNPCMelee* npc);
    void update(zNPCMelee* npc, F32 dt);
    void exit(zNPCMelee* npc);

    // GUESSED NAMES
    F32 timer;
    bool done;
};

class zNPCMeleeMeleeAttack : public move
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeMeleeAttack"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual void SetAsNotCurrent();
    virtual void setup();
    virtual bool DodgeTransitionAllowable() { return false; }

    // GUESSED NAMES
    U32 shockwaveDone;
    U32 attackAnim;
    zNPCWidgetAttack widget;
};

class zNPCMeleeSwitchLever : public zNPCMove
{
public:
    enum
    {
        // GUESSED NAMES
        APPROACH,
        MOVE_TO_LEVER,
        PULL,
        FINISH,
        DONE
    };

    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeSwitchLever"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();

    void GetLeverMoveToPos(xVec3* pos);
    void GetLeverFaceDir(xVec3* dir);

    // GUESSED NAMES
    S32 state;
    xVec3 moveToPos;
    F32 grabSwitchTime;
    bool locked;
};

class zNPCMeleeChase : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeChase"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void NoEnterCollision(zEntTrigger* trigger);
    virtual F32 delay() { return 0.2f; }

    // GUESSED NAMES
    U32 anim;
    S32 animPending;
};

class zNPCMeleeReturnToArea : public zNPCMove
{
public:
    virtual const char* getName() { return "zNPCMeleeReturnToArea"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void NoEnterCollision(zEntTrigger* trigger);

    xVec3 center; // GUESSED NAME
};

class zNPCMeleeWaitInArea : public move
{
public:
    virtual const char* getName() { return "zNPCMeleeWaitInArea"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool CanBeInterruptedForIncidental() { return true; }

    F32 waitTimer; // GUESSED NAME
};

class zNPCMeleeRunaway : public zNPCMove
{
public:
    virtual const char* getName() { return "zNPCMeleeRunaway"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void NoEnterCollision(zEntTrigger* trigger);

    void UpdateMoveDirection();

    // GUESSED NAMES
    xVec3 moveDir;
    F32 runTimer;
    bool shuffleBack;
};

class zNPCMeleeRunawayWait : public zNPCMove
{
public:
    virtual const char* getName() { return "zNPCMeleeRunawayWait"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);

    F32 waitTimer; // GUESSED NAME
};

class zNPCMeleeProjectile : public move
{
public:
    enum DeathType
    {
        eDeathType_Fade,
        eDeathType_Explode
    };

    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeProjectile"; }
    virtual bool disableTargetTest() { return true; }
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool punchable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool systemEvent(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual bool damage(zCombatDamageInfo& damageInfo);
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual void setup();
    virtual void reset();
    virtual bool runnable(F32 dt);
    virtual U32 ThrowableCollide(F32&, xEnt*, const xVec3*, const xVec3*, F32, F32, void*);

    void reset_position(S32 b1, S32 b2, bool checkRay);
    void ray_check_from_player();
    void setHurtAndRewardFlags(zCombatDamageInfo& damageInfo);
    void dead();
    void set_state_landing(const xVec3& world_contact_pos);
    void initial_damage();

    static S32 staticFlags;
    static xVec3 rootOffset[2][2];
    static xQuat rootQuat[2][2];

    S32 frameCount; // GUESSED NAME
    S32 flags;
    S32 damageToDo;
    S32 splashType; // GUESSED NAME
    U32 noSplash; // GUESSED NAME
    bool landed; // GUESSED NAME
    F32 default_bound_offset;
    F32 dustEmitRemaining; // GUESSED NAME
    F32 dustTime; // GUESSED NAME
    xVec3 dustPos; // GUESSED NAME
    xVec3 dustNormal; // GUESSED NAME
    xVec3 initial_velocity;
    F32 bilinear[2];
    xVec3 vel;
    xVec3 centerPos;
    xVec3 centerVel;
    xVec3 rotVec;
    F32 angVel;
    F32 koTimer;
    F32 koTime;
    xVec3 blendFromPos;
    xVec3 blendToPos;
    xQuat blendFromOri;
    xQuat blendToOri;
    F32 blendFactor;
    zShrapnelAsset* deathGrndUpFrag; // GUESSED NAME
    zShrapnelAsset* deathGrndDnFrag; // GUESSED NAME
    zShrapnelAsset* deathWallFrag; // GUESSED NAME
    zShrapnelAsset* hitFrag;
    xFXRibbon* ribbon;
    U32 waistBone;
    DeathType deathType;
    xBase* lastDamageFrom; // GUESSED NAME
    xMat4x3 rootToDraw;
};

class zNPCMeleeCarry : public zBehaviorImplementation<zNPCCommon>
{
public:
    zNPCMeleeCarry() : entered(false) {}

    static void create_anim_table(xAnimTable* table);

    static U32 anIsThrowBeginning(xAnimTransition* tran, xAnimSingle* anim, void* data)
    {
        zNPCCommon* npc = (zNPCCommon*)data;
        if (npc->get_current_behavior() == NULL) {
            return 0;
        }
        return ((zNPCMeleeCarry*)npc->get_current_behavior())->IsThrowBeginning(tran, anim);
    }

    static U32 anIsPlayerStopped(xAnimTransition* tran, xAnimSingle* anim, void* data)
    {
        zNPCCommon* npc = (zNPCCommon*)data;
        if (npc->get_current_behavior() == NULL) {
            return 0;
        }
        return ((zNPCMeleeCarry*)npc->get_current_behavior())->IsPlayerStopped(tran, anim);
    }

    static U32 anIsPlayerWalking(xAnimTransition* tran, xAnimSingle* anim, void* data)
    {
        zNPCCommon* npc = (zNPCCommon*)data;
        if (npc->get_current_behavior() == NULL) {
            return 0;
        }
        return ((zNPCMeleeCarry*)npc->get_current_behavior())->IsPlayerWalking(tran, anim);
    }

    virtual const char* getName() { return "zNPCMeleeCarry"; }
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool disableTargetTest() { return true; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool systemEvent(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual bool damage(zCombatDamageInfo& damageInfo);
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual bool runnable(F32 dt);
    virtual void ThrowDone();
    virtual bool ShouldEscapeGrab();

    U32 IsThrowBeginning(xAnimTransition*, xAnimSingle*);
    U32 IsPlayerWalking(xAnimTransition*, xAnimSingle*);
    U32 IsPlayerStopped(xAnimTransition*, xAnimSingle*);

    bool entered;
    xVec3 prevCenter;
    xEnt* throwTarget;
    // GUESSED NAMES
    zPlayer* player;
    zCombatDamageInfo damageInfo;
    F32 carryTime;
    F32 arcEmitTimer;
};

class zNPCMeleeFrozenBaseClass : public zBehaviorImplementation<zNPCCommon>
{
public:
    virtual void setup();
    virtual void Shatter(xEnt* shatterer);

    zShrapnelAsset* shatterShrapnel; // GUESSED NAME
};

class zNPCMeleeFrozenCarry : public zNPCMeleeFrozenBaseClass
{
public:
    zNPCMeleeFrozenCarry() : entered(false) {}

    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeFrozenCarry"; }
    virtual bool DamageTransitionAllowable() { return false; }
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool disableTargetTest() { return true; }
    virtual U32 getThrowAnimCode() { return HASH_Medium; }
    virtual U32 ThrowableDestroy(void*, bool);
    virtual void setup();
    virtual bool runnable(F32 dt);
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void updateBehavior(F32 dt);
    virtual bool ShouldEscapeGrab();
    virtual U32 ThrowableCollide(F32& blastRadius, xEnt* hit, const xVec3* point, const xVec3* vel, F32 damageMultiplier, F32 radiusMultiplier, void*);
    virtual bool systemEvent(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    U32 ThrowDone(xAnimTransition*, xAnimSingle*);

    // GUESSED NAMES
    bool entered;
    bool grabAnimDone;
    xVec3 prevCenter;
    xEnt* throwTarget;
    zPlayer* player;
    F32 carryTime;
    zShrapnelAsset* crackShrapnel;
};

class zNPCMeleeFrozenProjectile : public zNPCMeleeFrozenBaseClass
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeFrozenProjectile"; }
    virtual bool DamageTransitionAllowable() { return false; }
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool disableTargetTest() { return true; }
    virtual bool punchable() { return false; }
    virtual U32 getThrowAnimCode() { return HASH_Medium; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual U32 ThrowableDestroy(void*, bool);
    virtual U32 ThrowableCollide(F32& blastRadius, xEnt* hit, const xVec3* point, const xVec3* vel, F32 damageMultiplier, F32 radiusMultiplier, void*);
    virtual void reset();
    virtual bool damage(zCombatDamageInfo& damageInfo);
    virtual bool systemEvent(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void updateBehavior(F32 dt);
    virtual void setup();
};

class zNPCMeleeFrozen : public zNPCMeleeFrozenBaseClass
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeFrozen"; }
    virtual bool grabbable(GrabType) { return true; }
    virtual U32 getThrowAnimCode() { return HASH_Medium; }
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual U32 ThrowableDestroy(void*, bool);
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual bool damage(zCombatDamageInfo& damageInfo);
    virtual void updateBehavior(F32 dt);
    virtual void setup();
    virtual void exitBehavior();

    // GUESSED NAMES
    F32 thawTimer;
    F32 thawTime;
    F32 freezeAmount;
    zShrapnelAsset* thawShrapnel;
    F32 shakeDir;
};

class zNPCMeleeThaw : public zBehaviorImplementation<zNPCCommon>
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeThaw"; }
    virtual bool CanBeFrozen() { return false; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
};

class zNPCMeleeDeath : public npc_death
{
public:
    virtual const char* getName() { return "zNPCMeleeDeath"; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual S32 GetDeathType();
    virtual void SetDeathType(S32 type);

    // GUESSED NAMES
    struct
    {
        U16 dying : 1;
        U16 deathType1 : 1;
        U16 deathType2 : 1;
        U16 deathType4 : 1;
    } deathFlags;
    xCounter* respawnCounter;
};

class zNPCMeleeDefaultJumpSpawn : public zNPCMeleeJumpBase
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeDefaultJumpSpawn"; }
    virtual bool CanBeTargeted() { return false; }
    virtual void exitBehavior();
    virtual bool DamageTransitionAllowable();
};

class zNPCMeleeScare : public zNPCMeleeJumpBase
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeScare"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();

    U32 GetCustomAnimID(S32 index) { return customAnimIDs[index]; }
    void SetCustomAnim(U32 id, S32 index) { customAnimIDs[index] = id; }

    U32 customAnimIDs[6]; // GUESSED NAME
};

class zNPCMeleeBlock : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeBlock"; }
    virtual bool DamageTransitionAllowable() { return unblockable; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool damage(zCombatDamageInfo& damageInfo);
    virtual void setup();

    bool Unblockable(const zCombatDamageInfo& damageInfo);

    // GUESSED NAMES
    bool blocked;
    F32 blockTime;
    bool unblockable;
    S32 blockDamage;
};

class zNPCMeleeBlockHit : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeBlockHit"; }
    virtual bool DamageTransitionAllowable() { return unblockable; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool damage(zCombatDamageInfo& damageInfo);
    virtual void setup();

    void SetupBlockHit(const zCombatDamageInfo* damageInfo);
    bool Unblockable(const zCombatDamageInfo& damageInfo);

    // GUESSED NAMES
    bool unblockable;
    S32 canBlock;
    xVec3 hitFrom;
    S32 blockDamage;
};

class zNPCMeleeCover : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeCover"; }
    virtual bool CoverTransitionAllowable() { return true; }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void updateBehavior(F32 dt);

    zNPCCoverPoint* GetCoverPoint() { return coverPoint; }
    void SetCoverPoint(zNPCCoverPoint* point);

    // GUESSED NAMES
    zNPCCoverPoint* coverPoint;
    bool atCover;
};

class zNPCMeleeShield : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeShield"; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool DamageTransitionAllowable() { return damageAllowed; }
    virtual bool CoverTransitionAllowable() { return false; }
    virtual bool JumpTransitionAllowable() { return false; }
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual bool damage(zCombatDamageInfo& damageInfo);
    virtual void exitBehavior();
    virtual void SetAsNotCurrent();
    virtual void updateBehavior(F32 dt);
    virtual void preRender();
    virtual void render();
    virtual void SetupShield(U32, const xVec3& poi);
    virtual bool GetShieldStatus() { return shieldDone; }
    virtual void KeepShielding();

    F32 CalcRippleStrength(F32 damage);
    void ShieldFX(F32 dt);

    // GUESSED NAMES
    bool damageAllowed;
    bool shieldDone;
    F32 shieldTime;
    bool fadingOut;
    F32 fadeTimer;
    xVec3 shieldPoi;
    zForceFieldEffect* forceField;
    F32 rippleTimer;
};

class zNPCMeleeDamageStanding : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCMeleeDamageStanding"; }
    virtual bool DamageTransitionAllowable() { return true; }
    virtual bool grabbable(GrabType) { return true; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void updateBehavior(F32 dt);
    virtual bool damage(zCombatDamageInfo& damageInfo);
    virtual void setup();

    // GUESSED NAMES
    zShrapnelAsset* hitShrapnel;
    xVec3 hitDir;
};

class zNPCIncidentalMoveTo : public zNPCMove
{
public:
    virtual const char* getName() { return "zNPCIncidentalMoveTo"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void NoEnterCollision(zEntTrigger* trigger);

    bool arrived; // GUESSED NAME
};

class zNPCIncidentalPerformAction : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCIncidentalPerformAction"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual void NoEnterCollision(zEntTrigger* trigger);

    F32 actionTimer; // GUESSED NAME
};

class zNPCMeleeChooseAttack : public zBehaviorImplementation<zNPCCommon>
{
public:
    virtual const char* getName() { return "zNPCMeleeChooseAttackState"; }
};

class zNPCHumanThrowable : public zNPCCommon
{
public:
    virtual void scene_setup();
    virtual U32 get_throw_anim_code();
    virtual void culling_changed();
};

class zNPCMelee : public zNPCHumanThrowable
{
public:
    zNPCMelee();

    static void InitCombatAttacks();

    static void cinfxUpdateUT13(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxAnimateUT13(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxRenderUT13(const zCutsceneMgr*, NCINEntry*);

    static void create_anim_table(xAnimTable* table);

    virtual S32 GetNPCType() { return eNPCType_Humanoid; }
    virtual void init(zNPCInstance* init_inst);
    virtual void BuildStateMachine();
    virtual void SetDefaultAndEventStates();
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                             U32 to_param_widget_id);
    virtual const char* get_type_name() const { return "human|zNPCMelee"; }

    class inst_type : public zNPC::zNPCInstance
    {
    public:
        inst_type(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
            : zNPCInstance(model_asset, type, npc_asset, npc_asset_size)
        {
        }

        virtual void create_data(void* mem)
        {
            npc_data = new (mem) zNPCMelee;
            npc_data->init(this);
            npc_data->reset();
        }
    };

    virtual U32 GetShadowBoneIndex() { return 3; }
    virtual S32 GetNukeBoneIndex() { return 3; }
    virtual void GetNukeBoneOffset(xVec3* offset) { offset->assign(0.0f, 1.85f, 0.0f); }
    virtual void GetStunIconBoneOffset(xVec3* offset) { offset->assign(0.0f, 1.7f, 0.0f); }
    virtual S32 GetShieldGeneratorBoneIndex() { return 4; }
    virtual void GetShieldGeneratorBoneOffset(xVec3* offset) { offset->assign(0.34f, 0.162f, 0.365f); }
    virtual F32 GetShieldGeneratorBoneRotation() { return DEG2RAD(30.0f); }
    virtual xSndGroupHandle GetOneLinerSoundHandle(ezNPCOneLinerType type);
    virtual U32 GetInterestingIdleAnimID(U32 index);
    virtual U32 GetInterestingMovementAnimID(U32 index);
    virtual F32 GetInterestingIdleAnimTime(U32 index);
    virtual void NPCFXUpdate(F32 dt);
    virtual F32 GetShuffleAndTauntWaitTime();
    virtual void ProjectileCollisionOn();
    virtual void ProjectileCollisionOff();
    virtual void SetProjectileExtControl(bool extControl);
    virtual bool ShouldDisplayDamageVisual();
    virtual F32 GetShieldMidHeight();
    virtual F32 GetShieldScale();
    virtual void GetShieldOffset(xVec3& offset);
    virtual void damage(const zCombatDamageInfo& damageInfo);
    virtual bool ShouldEscapeGrab();
    virtual F32 GetMeshCircleRadius() { return 1.0f; }
    virtual void reset();
    virtual void SetCombat();
    virtual zNPCCombatInitData* GetCombatData();
    virtual void SetVariantFlags();
    virtual U32 GetVariant();
    virtual F32 GetWaitTime();
    virtual F32 weaponGetMaxRange();
    virtual const U32* SparksGetBones();
    virtual S32 SparksGetLeftIdx();
    virtual S32 SparksGetGeneralIdx();
    virtual S32 SparksGetRightIdx();
    virtual S32 SparksGetRandomIdx();
    virtual void InterestingIdleFX(U32 index);
    virtual void ResetInterestingIdleFX();
    virtual void BehaviorUpdate(F32 dt);

    void emit_sparks(S32 index, S32 amount);
    void emit_damage_smoke(S32 index, xVec3& pos, S32 amount);
    void EmitShockwaveDecal(xVec3& pos);
    void IgnoreLever();
    void SetIncidentalPartner(zNPCCommon* inPartner) { incidentalPartner = (zNPCMelee*)inPartner; }
    void SetIncidentalActionTimer(F32 inTime) { incidentalPerformActionState->actionTimer = inTime; }

    // GUESSED NAMES
    zNPCMeleeDeath* deathState;
    zNPCMeleeIdle* idleState;
    zNPCMeleeCombatIdle* combatIdleState;
    zNPCMeleeMeleeAttack* meleeAttackState;
    zNPCMeleeChooseAttack* chooseAttackState;
    zNPCMeleeChase* chaseState;
    zNPCMeleeShuffleAndTaunt* shuffleAndTauntState;
    zNPCMeleeStepIn* stepInState;
    zNPCMeleeProjectile* projectileState;
    zNPCMeleeFrozen* frozenState;
    zNPCMeleeThaw* thawState;
    zNPCMeleeDefaultJumpSpawn* defaultJumpSpawnState;
    zNPCMeleeCarry* carryState;
    zNPCMeleeFrozenCarry* frozenCarryState;
    zNPCMeleeFrozenProjectile* frozenProjectileState;
    zNPCMeleeScare* scareState;
    zNPCMeleeBlock* blockState;
    zNPCMeleeBlockHit* blockHitState;
    zNPCMeleeEscapeNoEnterVolume* escapeNoEnterVolumeState;
    zNPCMeleeWaitNoEnterVolume* waitNoEnterVolumeState;
    zNPCMeleeJumpTransient* jumpTransientState;
    zNPCMeleeDamageStanding* damageStandingState;
    zNPCMeleePatrol* patrolState;
    zNPCMeleeCover* coverState;
    zNPCMeleeSwitchLever* switchLeverState;
    zNPCMeleeShield* shieldState;
    zNPCMeleeNotice* noticeState;
    zNPCMeleeRunaway* runawayState;
    zNPCMeleeRunawayWait* runawayWaitState;
    zNPCMeleeReturnToArea* returnToAreaState;
    zNPCMeleeWaitInArea* waitInAreaState;
    zNPCIncidentalMoveTo* incidentalMoveToState;
    zNPCIncidentalPerformAction* incidentalPerformActionState;
    F32 attackDistance2;
    F32 attackBreakDistance2;
    F32 detectionRadius;
    F32 detectionRadius2;
    F32 sparkTimer;
    F32 smokeTimer;
    S32 smokeIdxA;
    S32 smokeIdxB;
    struct
    {
        F32 time;
        U32 bone;
        zExplosion::trail_emitter emitter;
    } sparks[MAX_MELEE_SPARKS];
    zNPCMelee* incidentalPartner;
    xVec3 weaponSmokePos;
    xVec3 smokePosA;
    xVec3 smokePosB;
    F32 damageSmokeEmitRemaining;
    F32 weaponSmokeEmitRemaining;
    U32 idleShockwaveDone;
    xDecal::emit_context decalContext;
    xResponseCurve decalResponseCurve;
};

bool zNPCMeleeIdleToNoticeTest(xEnt* owner, behavior*, behavior*);
bool zNPCMeleeNoticeToChooseAttackTest(xEnt*, behavior* current, behavior*);
bool zNPCMelee_CombatIdleToChooseAttackTest(xEnt* owner, behavior* current, behavior*);
bool zNPCMelee_EscapeNoEnterVolumeToChooseAttackTest(xEnt*, behavior* current, behavior*);
bool zNPCMeleeWaitNoEnterVolumeToChooseAttackTest(xEnt*, behavior* current, behavior*);
bool zNPCMelee_StepInToMeleeAttackTest(xEnt* owner, behavior*, behavior*);
bool zNPCMelee_ChooseAttackToMeleeAttackTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCMelee_ChooseAttackToStepInTest(xEnt* owner, behavior*, behavior*);
bool zNPCMelee_ChooseAttackToChaseTest(xEnt* owner, behavior*, behavior*);
bool zNPCMelee_ChaseToMeleeAttackTest(xEnt* owner, behavior*, behavior*);
bool zNPCMelee_RunawayToRunawayWaitTest(xEnt* owner, behavior* current, behavior*);
bool zNPCMelee_ProjectileToCombatIdleTest(xEnt* owner, behavior*, behavior*);
bool zNPCMelee_FrozenToThawTest(xEnt*, behavior* current, behavior*);
bool zNPCMelee_ThawToChooseAttackTest(xEnt*, behavior* current, behavior*);
bool zNPCMelee_NoTargetTest(xEnt* owner, behavior*, behavior*);
bool zNPCMeleeExitDefaultJumpSpawnTest(xEnt*, behavior* current, behavior*);
bool zNPCMeleeCoverToChooseAttackTest(xEnt* ent, behavior* current, behavior*);
bool zNPCMeleeShieldToChooseAttackTest(xEnt*, behavior* current, behavior*);
bool zNPCMelee_DamageStandingToRunawayTest(xEnt* ent, behavior* current, behavior*);
bool zNPCMeleeDamageStandingExitTest(xEnt*, behavior* current, behavior*);

} // namespace zNPC

#endif
