#ifndef ZCOMMONPLAYER_H
#define ZCOMMONPLAYER_H

#include "zPlayer.h"

#define MAX_EXP_POINTS 27500

struct pointer_asset;
struct xEnv;
struct xHierarchyBoundInitData;
struct zSurfAssetIN;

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

class zCommonPlayer : public zPlayer
{
public:
    static void WalkOnEnable(bool);
    void GetBonePos(xVec3* result, S32 index, const xVec3* offset, xMat4x3* matArray);
    void GetBoneMat(xMat4x3* mat, S32 index, xMat4x3* boneMats);
    zCommonPlayer();
    F32 GetHealthPercentage();
    bool IsSneaking() const;
    zCommonPlayerUpgradeLevel GetUpgradeLevel(zCommonPlayerUpgradeType forThisType);

    bool Get_usingPower() const { return (uCommonPlayerFlags >> 8) & 0x1; }

    U32 GetExperiencePoints() { return expPoints; }
    U32 GetExperiencePointsToUpgrade();
    void GiveExperiencePoints(U32 points);
    S32 GetAvailableUpgradePoints();
    U32 GetNukes() { return nukes; }
    U32 GetNukeCapacity() { return powerUpTbl[ezCommonPlayerUpgradeType_NukeCnt] + 1; }
    void GiveNuke(U32 num);

    virtual void Init(xEntAsset* asset);
    virtual void BoundUpdate(xVec3* _pos);
    virtual bool AllowInteraction(zInteraction*);
    virtual void AttackHit(bool);
    virtual void BeginUpdate(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Render();
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void Reset();
    virtual bool IsDead() const;
    virtual void Exit();
    virtual void Save(xSerial* serial);
    virtual void Load(xSerial* serial);
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
    virtual void PostRenderCleanup();
    virtual void RenderCustomUI();
    virtual bool CanTakeDamage() const;
    virtual void GiveHealth(S32 hitPoints, bool from_pickup);
    virtual void ResetHealth();
    virtual bool NeedsHealth() const;
    virtual bool IsVisible() const;
    virtual xVec3 get_target();
    virtual void EnemyKilled(zNPC::zNPCCommon* npc);
    virtual void ParseIni();
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable*);
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    virtual void RegisterCollision(const SphereCollisionResults& sceneCollide);
    virtual bool StayOnGround();
    virtual void DefaultMove(xScene* s, F32 dt, xEntFrame* frame);
    bool GotoInteraction(zInteraction* action, pointer_asset* pointer);
    void StopInteraction(zInteraction* action);
    virtual void DefaultBeginUpdate(F32 dt);
    virtual void DefaultUpdate(F32 dt, bool);
    virtual void DefaultEndUpdate(F32 dt);
    virtual void PlayGetHitSound() {}
    virtual S32 EnvCollision(xSweptSphere* sphere, xEnv*);
    virtual void BreakGrab() {}
    void DisableGravity(bool gravityDisabled) { if (gravityDisabled) Set_gravityDisabled(); else Clear_gravityDisabled(); }
    virtual bool DefaultCollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos);
    virtual void InitActions() = 0;
    virtual bool DoCriticalCollisionCheck() const;
    virtual char* GetComboSection(S32 section) const;
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const { return NULL; }
    virtual F32 GetHierarchyMasterRadius() const { return 0.0f; }
    virtual void AbsControl(F32 x, F32 z, F32 dt);
    virtual void Rumble(U32 rumbleType);
    virtual void SetupRumbles();
    virtual void HandleFootstepCustom(zSurfAssetIN*) {}
    virtual void SavedFriend();
    virtual void SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level);
    virtual void LoadUpgrades();
    virtual void UpdateAttackFX(F32 dt) = 0;

    zPlayerActionManager actionManager;

private:
    U8 unkE3C[0x308];

public:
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
    U8 unk1178[0x1B8];
};

extern F32 CENTER_OF_MASS_HEIGHT;

#endif
