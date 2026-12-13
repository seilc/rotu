#ifndef ZCOMMONPLAYER_H
#define ZCOMMONPLAYER_H

#include "zPlayer.h"
#include "zPlayerConstrainer.h"
#include "zPlayerOneLinerData.h"
#include "zGlobals.h"
#include "xJaw.h"

#define MAX_EXP_POINTS 27500 // GUESSED NAME

struct pointer_asset;
struct xNearFloorPoly;
struct zParEmitter;
struct xEnv;
struct xHierarchyBoundInitData;
struct zSurfAssetIN;
class zCombatAttack;
class zInteraction;

enum zCommonPlayerUpgradeType
{
    ezCommonPlayerUpgradeType_Melee,
    ezCommonPlayerUpgradeType_AirMelee,
    ezCommonPlayerUpgradeType_Distance,
    ezCommonPlayerUpgradeType_Health,
    ezCommonPlayerUpgradeType_NukeCnt,
    ezCommonPlayerUpgradeType_Count
};

enum zCommonPlayerUpgradeLevel
{
    ezCommonPlayerUpgradeLevel_Normal,
    ezCommonPlayerUpgradeLevel_Level1,
    ezCommonPlayerUpgradeLevel_Level2,
    ezCommonPlayerUpgradeLevel_Count
};

enum ezCommonPlayerRumbleType // GUESSED NAME
{
    // GUESSED NAMES, except ezCommonPlayerRumbleType_Count
    ezCommonPlayerRumbleType_Small,
    ezCommonPlayerRumbleType_Medium,
    ezCommonPlayerRumbleType_Large,
    ezCommonPlayerRumbleType_Count
};

struct zCommonPlayer : zPlayer
{
    enum HitType
    {
        eHitType_None = -1,
        eHitType_BackGround,
        eHitType_FrontGround,
        eHitType_BackAir,
        eHitType_FrontAir,
        eHitType_BackPlayerHit,
        eHitType_FrontPlayerHit,
        eHitType_InfiniteFall,
        eHitType_FallInGoo,
        eHitType_OffMesh // GUESSED NAME
    };

    enum LedgeState
    {
        LedgeState_None,
        LedgeState_JumpInterp,
        LedgeState_Grab,
        LedgeState_Count,
        LedgeState_ForceSize = FORCEENUMSIZEINT
    };

    struct LedgeGrabParams
    {
        LedgeState state;
        struct
        {
            bool hasGrabbedLedge : 1;
            bool inLedgeAnim : 1;
            bool foundValidLedge : 1;
            U32 pad : 27;
        } flags;
        F32 delay;
        xVec3 playerToLedge;
        xVec3 player_bound_pos;
        xVec3 grab_position;
        xVec3 flipUpTrans;
    };

    struct FootLockInfo
    {
        xVec3 offset;
        S32 bone;
        xVec3 lockPos;
    };

    class StepFX
    {
        friend struct zCommonPlayer;

        struct zFootstepDetect
        {
            xVec3 last_emit_position;
            bool was_lifted;
        };

        class zDecalEmitterList;

        zSurfAssetIN* currentSurface;
        zSurfAssetIN* lastSurface;
        F32 lastSurfaceTime;
        zFootstepDetect footsteps[2];
        zDecalEmitterList* decals;
        F32 dust_emit_time_L;
        F32 dust_time_L;
        F32 dust_emit_remaining_L;
        F32 dust_emit_time_R;
        F32 dust_time_R;
        F32 dust_emit_remaining_R;

    public:
        struct zDecalEmitterWithID;

        void Init_StepFX();
        void Update_StepFXLeaveCurrentSurface();
        zSurfAssetIN* Update_StepFXGetNewSurface(zCommonPlayer* player);
        void Update_StepFXUpdateLastSurface(F32 dt);
        void Update_StepFXSurfaces(F32 dt, zCommonPlayer* player);
        void Update_StepFX(F32 dt, U32 leftAnkleIndex, U32 leftToeIndex, U32 rightAnkleIndex, U32 rightToeIndex, zCommonPlayer* player);
        bool Update_StepFXDetect(F32 dt, zFootstepDetect& footstep, const xVec3& anklePos, const xVec3& toePos, zCommonPlayer* player);
        void Update_StepFXDust(F32 dt, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& plane, zCommonPlayer* player, F32, F32);
        void Update_StepFXEmit(F32 dt, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& plane, xSndGroupHandle sound, zParEmitter* emitter, zDecalEmitterWithID* decal, zCommonPlayer* player);
    };

    struct Point
    {
        F32 value;
        F32 time;
    };

    struct MoveSupressParams
    {
        Point points[3];
        bool pointsInitialized[3];
        bool verified_init;
        U32 num_segments;
        F32 cur_time;
        F32 cur_supression;
    };

    struct AttackFX
    {
        U32 anim;
        F32 start;
        F32 end;
        U16 flags;
        U8 upgrade;
        U8 bone;
        F32 dt;
        xMat4x3* mat;
        U32 num;
        void* data;
    };

    enum AutoMoveMode
    {
        eAutoMoveOff,
        eAutoMoveMoving,
        eAutoMoveInterp
    };

    zPlayerActionManager actionManager;
    bool has_picked_up_incredimeter;
    bool has_picked_up_health;
    bool has_grabbed_zipline;
    F32 stickFlickMinTimer;
    F32 stickFlickMaxTimer;
    F32 stickFlickAngle;
    F32 stickFlickUnit[2];
    LedgeGrabParams ledge;
    F32 walkOnTimer; // GUESSED NAME

protected:
    zPlayerOneLinerData oneLinerData;
    F32 collisionMasterRadius;

public:
    zPlayerJump normal_jump;
    zHelperAIJump helper_ai_jump; // GUESSED NAME
    S32 surfaceDamage;
    zHitSource surfaceSource;
    xVec3 surfaceKnockback;

protected:
    F32 surfAccelWalk;
    F32 surfAccelRun;
    F32 surfDecelIdle;
    F32 surfDecelSkid;
    F32 surfSlickRatio;
    F32 surfSlickTimer;
    F32 surfPeakRatio;
    F32 surfMaxSpeed;
    F32 surfSlipTimer;
    F32 dust_emit_time;
    F32 dust_time;
    F32 dust_emit_remaining;
    F32 smoke_emit_increment;
    F32 max_smoke_emit_time;
    F32 smoke_emit_timer;
    F32 smoke_emit_remaining;
    F32 smoke_offset;
    FootLockInfo leftFoot;
    FootLockInfo rightFoot;
    S32 splashType; // GUESSED NAME

public:
    StepFX stepfx;

private:
    F32 hangTimer;
    F32 last_dt;

public:
    HitType currentHitType;
    xVec3 damageVec;
    F32 hitTimer;
    S32 hitJuggleCount;
    F32 respawnTimer; // GUESSED NAME

private:
    MoveSupressParams move_supress;

public:
    zInteraction* currAction;
    F32 walkToActionTimer;
    F32 autoMoveSpeed;
    AutoMoveMode autoMoveMode;
    F32 autoMoveDist;
    pointer_asset* autoMovePointer;
    xBase* autoMoveSender;
    F32 extraIdleTimer;
    F32 walkLerp;
    S32 finishingMove;
    zNPC::zNPCCommon* lastHitNPC;

protected:
    U32 powerUpTbl[5];

private:
    U32 expPoints;
    U32 expPointsToUpgrade;
    U32 nukes;
    U8 speed;

public:
    U32 upgradeLevel;
    U32 uCommonPlayerFlags;

private:
    xMat4x3 playerAbsMat;
    xVec3 lastFloorNorm;
    F32 maxVelmag;
    F32 leanLerp;
    F32 helperAIMoveSpeedNormal[6]; // GUESSED NAME
    F32 helperAIMoveSpeedJump[6]; // GUESSED NAME
    F32 helperAIMoveSpeedSwim[6]; // GUESSED NAME
    F32 moveSpeedNormal[6];
    F32 moveSpeedJump[6];
    F32 moveSpeedSwim[6];
    F32 moveSpeedSlideStop[6];
    F32 moveSpeedSneak[6];
    F32 normalTurnFactor;
    F32 attackTurnFactor;
    F32 swimTurnFactor;
    F32 airTurnFactor;
    F32 stoppedTurnSpeedUp;
    F32 animWalk[3];
    F32 animRun[3];
    F32 animSwim[3];
    struct
    {
        S16 incrediPower;
    } checkpoint;
    bool shouldTurnToFace;
    bool allowTurnToFaceAbort;
    F32 turnToFaceAngle;
    F32 turnToFaceSpeed;
    F32 lastMag;
    F32 lastAngle;
    F32 moveAcceleration;
    F32 moveDeceleration;
    F32 runTimer;
    F32 minimumRunTime;
    F32 turnInPlaceTimer;
    F32 stickMagnitude;
    F32 stickAngle;
    mutable F32 facingAngle;
    mutable bool facingAngleValid;
    bool useThrowTarget;
    xVec3 throwTarget;
    F32 skidStopDeceleration;
    F32 skidStopDecelTime;
    F32 skidStopLerpTime;
    zPlayerConstrainer constrainer;
    bool pushedPlayerLastFrame;
    xVec3 pushedPlayerEnemyPos;

public:
    static U32 NUKE_CAPACITY_START;

    zCommonPlayer();
    virtual void Init(xEntAsset* asset);
    void LoadSetupUpgrades();
    virtual void Reset();
    virtual void Exit() { zPlayer::Exit(); }
    virtual void AttackHit(bool);
    virtual void Update(F32 dt);
    virtual void Save(xSerial* serial);
    virtual void Load(xSerial* serial);
    virtual void DefaultMove(xScene* s, F32 dt, xEntFrame* frame);
    virtual void DefaultBeginUpdate(F32 dt);
    virtual void DefaultUpdate(F32 dt, bool);
    void SetModelAlpha(F32 alpha);
    void SetExternalColorControl(bool set);
    void ResetFade();
    void StartFadeIn();
    void StartFadeInFromCurrentOpacity();
    void StartFadeOut();
    void UpdateFade(F32 dt);
    void UpdateWalkOn(F32 dt);
    void ResetWalkOn();
    static void WalkOnEnable(bool);
    virtual void EndUpdate(F32 dt);
    virtual void DefaultEndUpdate(F32 dt);
    virtual void PlayGetHitSound() {}
    virtual void Render();
    virtual void RenderCustomUI();
    virtual void PostRenderCleanup();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    void HandleControl(F32 dt);
    void HandleMovement(xScene*, F32 dt, xEntFrame* frame);
    void ClearCurrentAction();
    bool GotoInteraction(zInteraction* action, pointer_asset* pointer);
    void StopInteraction(zInteraction* action);
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual S32 EnvCollision(xSweptSphere* sphere, xEnv*);
    void DamagedFX(zHitSource source, const xVec3& hitLocation);
    virtual void EnemyKilled(zNPC::zNPCCommon* npc);
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
    virtual bool CanTakeDamage() const { return globals.settings.TakeDamage != 0; }
    bool IsBadlyHurt() const { return GetCombat()->currentHitPoints <= GetCombat()->maximumHitPoints / 4; }
    virtual bool IsDead() const;
    F32 GetHealthPercentage();
    virtual void GiveHealth(S32 hitPoints, bool from_pickup);
    virtual void ResetHealth();
    virtual bool NeedsHealth() const;
    virtual bool IsVisible() const { return true; }
    virtual void BreakGrab() {}
    virtual bool DefaultCollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    virtual void InitActions() = 0;
    S32 GetSpeed() const { return speed; }
    void SetSpeed(S32 s) { speed = s; }
    void DisableGravity(bool gravityDisabled) { if (gravityDisabled) Set_gravityDisabled(); else Clear_gravityDisabled(); }
    virtual void ParseIni();
    bool IsSneaking() const;
    U32 MoveInfo() const;
    virtual bool IsDoingNuke() const;
    void Update_Motion(F32 dt);
    void BoundUpdateBottomSphere(F32 radius);
    xVec3 GetBoundOffset();
    void BoundUpdateMidSphere(U32 chestBone, F32 radius);
    virtual void BoundUpdate(xVec3* _pos);
    void Update_CommonTimers(F32);
    void EGenUpdate(F32);
    virtual void BeginUpdate(F32 dt);
    void Update_Camera(F32);
    virtual xVec3 get_target();
    void ApplyAnimPhysics(F32);
    void InitCombat(zCombatAttack* attackTableStates, U16 attackTableStateCount);
    void Update_Velocity(F32 dt);
    virtual bool StayOnGround();
    virtual void RegisterCollision(const SphereCollisionResults& sceneCollide);
    void Update_FlyCheatMode(F32);
    F32 GetFacingAngle() const;
    F32 GetAngleCameraSpace(F32 angle);
    bool OnLedge() { return ledge.state != LedgeState_None; }
    void HandleArrive(xBase* sender);
    bool AutoDampenControls(F32* angle, F32* mag, F32);
    void Update_MoveSupression(F32 dt);
    F32 ProcessMovementSupression(F32 unsupressed_magnitude);
    void LeanUpdate(F32 diffAngle, F32 dt);
    virtual bool DoCriticalCollisionCheck() const;
    virtual const char* GetComboSection(S32 section) const;
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const { return NULL; }
    virtual F32 GetHierarchyMasterRadius() const { return 0.0f; }
    void EmitDust() { dust_time = dust_emit_time; }
    F32 GetSurfSlickRatio() { return surfSlickRatio; }
    xMat4x3* GetAbsMat() { return &playerAbsMat; }
    F32 GetLastDT() const { return last_dt; }
    virtual void AbsControl(F32 x, F32 z, F32 dt);
    void ResetHelperAISpeeds();
    void TweakHelperAISpeeds();
    bool IsEnemyNear() const { return Get_nearEnemy(); }
    void Init_Ledge();
    bool LedgeMove(F32 dt);
    void Update_Ledge(F32 dt);
    bool Update_LedgeHandleDetect(xNearFloorPoly& nfpoly, xVec3& centerPos, xVec3&);
    virtual void Rumble(U32 rumbleType);
    virtual void SetupRumbles();
    void ResetInvincibilityTimer();
    void ResetRespawnTimer();
    void Update_Control();
    virtual void HandleFootstepCustom(zSurfAssetIN*) {}
    virtual void SavedFriend();
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable* table);
    virtual void SetJump(zJump* new_jump);
    virtual bool IsInteractioning() { return currAction != NULL; }
    virtual bool AllowInteraction(zInteraction*) { return true; }
    zCommonPlayerUpgradeLevel GetUpgradeLevel(zCommonPlayerUpgradeType forThisType);
    virtual void SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level);
    virtual void LoadUpgrades();
    virtual void UpdateAttackFX(F32 dt) = 0;
    void InitAttackFX(AttackFX* list, U32 len);
    void MoveJaw(xJawSpeaker speaker, xVec3* jawTranslation, xQuat* jawQuat);
    bool IsDefinitelyOnScreen() const;
    bool TeleportFadeInOnScreen(const zPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
    zCommonPlayer* GetOtherPlayer() const;
    bool TeleportNearOtherPlayer();
    void UpdatePosToValid();
    bool TeleportSlightlyOffScreen();
    bool TeleportSlightlyOffScreen(const zPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
    bool TeleportNextToOtherPlayer(const zCommonPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
    bool TeleportAtOtherPlayer(const zCommonPlayer* other, zMeshPosition& meshPos, xVec3& pos) const;
    void GetBonePos(xVec3* result, S32 index, const xVec3* offset, xMat4x3* matArray);
    void GetBoneMat(xMat4x3* result, S32 index, xMat4x3* matArray);
    void setThrowTarget(const xVec3* target)
    {
        useThrowTarget = target != NULL;
        if (useThrowTarget) {
            throwTarget = *target;
        }
    }
    virtual S32 IsPunching();
    virtual S32 IsIdle();
    virtual S32 IsFalling();

    void Set_upCloseAndPersonal() { uCommonPlayerFlags |= (1 << 0); }
    void Set_turning() { uCommonPlayerFlags |= (1 << 1); }
    void Set_stopping() { uCommonPlayerFlags |= (1 << 4); }
    void Set_FadeIn() { uCommonPlayerFlags |= (1 << 12); }
    void Set_FadeOut() { uCommonPlayerFlags |= (1 << 13); }
    void Set_Invincibility() { uCommonPlayerFlags |= (1 << 14); }

    void Clear_turning() { uCommonPlayerFlags &= ~(1 << 1); }
    void Clear_stopping() { uCommonPlayerFlags &= ~(1 << 4); }
    void Clear_stopAiming() { uCommonPlayerFlags &= ~(1 << 5); }
    void Clear_ForceDeltaPos() { uCommonPlayerFlags &= ~(1 << 11); }
    void Clear_FadeIn() { uCommonPlayerFlags &= ~(1 << 12); }
    void Clear_FadeOut() { uCommonPlayerFlags &= ~(1 << 13); }
    void Clear_Invincibility() { uCommonPlayerFlags &= ~(1 << 14); }

    bool Get_turning() const { return (uCommonPlayerFlags >> 1) & 0x1; }
    bool Get_stopping() const { return (uCommonPlayerFlags >> 4) & 0x1; }
    bool Get_usingPower() const { return (uCommonPlayerFlags >> 8) & 0x1; }
    bool Get_turretTime() const { return (uCommonPlayerFlags >> 9) & 0x1; }
    bool Get_ForceDeltaPos() const { return (uCommonPlayerFlags >> 11) & 0x1; }
    bool Get_FadeIn() const { return (uCommonPlayerFlags >> 12) & 0x1; }
    bool Get_FadeOut() const { return (uCommonPlayerFlags >> 13) & 0x1; }
    bool Get_Invincibility() const { return (uCommonPlayerFlags >> 14) & 0x1; }

    F32 GetRunTimer() { return runTimer; }
    F32 GetMinimumRunTime() { return minimumRunTime; }

    U32 GetExperiencePoints() { return expPoints; }
    void ClearExperiencePoints() { expPoints = 0; }
    U32 GetExperiencePointsToUpgrade();
    void SetExperiencePointsToUpgrade(U32 points) { expPointsToUpgrade = points; }
    void GiveExperiencePoints(U32 points);
    S32 GetAvailableUpgradePoints();
    U32 GetNukes() { return nukes; }
    U32 GetNukeCapacity() { return powerUpTbl[ezCommonPlayerUpgradeType_NukeCnt] + 1; }
    void GiveNuke(U32 num);
    S32 TakeNuke(U32 num);
    void ClearNukes() { nukes = 0; }
};

extern F32 CENTER_OF_MASS_HEIGHT;

#endif
