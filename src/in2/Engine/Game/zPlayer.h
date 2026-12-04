#ifndef ZPLAYER_H
#define ZPLAYER_H

#include "zEnt.h"
#include "zPlayerAction.h"
#include "xModelBlur.h"
#include "zPlayerInput.h"
#include "zHelperAI.h"
#include "zMeshCircle.h"
#include "zMeshPosition.h"
#include "xJSP.h"
#include "zNPCAttacker.h"
#include "xEntDrive.h"
#include "xDecal.h"
#include "zCombat.h"

struct zScene;
struct zSlideCam;
struct zJump;
struct xModelAssetParam;
class zInteraction;
struct xSweptSphere;
struct SphereCollisionResults;

namespace zHud {
class HealthMeter;
class SuperMoveVials;
class ExperiencePointMeter;
}

struct zPlayerCheckPoint
{
    xVec3 position;
    F32 rotation;
};

struct zPlayer : zEnt
{
    static const S32 MAX_EXTRA_SPHERES = 5;

    S32 index;

    virtual void Init(xEntAsset* asset);
    virtual void SceneSetup();
    virtual void SceneEnter(zScene*);
    virtual void SceneExit(zScene*);
    virtual void BoundUpdate(xVec3* _pos) = 0;
    virtual bool AllowInteraction(zInteraction*);
    virtual void AttackHit(bool) {}
    virtual void BeginUpdate(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Render();
    virtual bool WasRendered() const;
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void Reset();
    virtual bool IsDead() const;
    virtual void Exit();
    virtual bool IsDoingNuke() const;
    virtual void Save(xSerial* serial);
    virtual void Load(xSerial* serial);
    virtual void BeforeAnimMatrices(xAnimPlay*, xQuat*, xVec3*, S32);
    virtual bool Damage(const zCombatDamageInfo& damageInfo);

    void SetLorezModelID(U32 id) { lorezModelID = id; }

    xEntDrive* GetDrive()
    {
        return &drv;
    }

    virtual xEnt* GetCarriedEntity();
    virtual S32* GetHeadBones();
    virtual void PostRenderCleanup();
    virtual void RenderCustomUI();
    virtual bool CanTakeDamage() const;
    virtual void LoadCheckPoint();
    virtual void LoadCheckPointB(xVec3 pos, F32 ang);
    virtual void StoreCheckPoint(const zPlayerCheckPoint& theCheckPoint);

    zPlayerCheckPoint& GetCheckPoint() { return checkPoint; }

    virtual void SetCamera() {}
    virtual void RenderEffects();
    virtual void SetJump(zJump* new_jump);
    virtual U32 JumpCheck() const;

    virtual void GiveHealth(S32 hitPoints, bool from_pickup);
    virtual void ResetHealth();
    virtual bool NeedsHealth() const;
    virtual const xVec3& GetFloorNormal() const;

    bool IsFloorColliding() const { return Get_floor_collision() && CollisionOn(); }

    virtual const xVec3* GetFloorPosition() const { return &floor_pos; }
    virtual const char** GetBoneNames() const;
    virtual bool IsVisible() const;
    virtual void RenderTransparent(F32 alpha);

    void ResetStats()
    {
        playStats = PlayerStats();
    }

    virtual bool NeedsIncrediPower() const;
    virtual void GiveIncrediPower(S16, bool);
    virtual void TakeIncrediPower(F32);
    virtual bool IsSwimming() const;
    virtual bool IsPunching();
    virtual bool IsIdle();
    virtual bool IsFalling();

    zPlayerInput& GetPlayerInput() { return playerInput; }
    zHelperAI& GetHelperAI() { return helperAI; }
    const zMeshPosition& GetCurrentMeshPos() const { return currentMeshPos; }
    void SetCurrentMeshPos(zMeshPosition* pos) { currentMeshPos = *pos; }

    bool CollisionOn() const { return Get_collisionOn(); }

    virtual bool FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby, bool);
    virtual void FindStaticCollisions(const xSphere** spheres, S32 numSpheres, const xVec3& initialDisplacement, const xVec3& validDepenetration);
    virtual xVec3 get_target();
    virtual F32 GetScreenFadeTime();
    virtual F32 StartScreenFadeAt();

    S32 GetCollisionSpheres(const xSphere** sphereArray);
    S32 GetCameraFocus();
    bool mblur_active() const;
    bool mblur_activate(F32 lifetime, F32 alpha);
    void mblur_set_lifetime(F32 value, F32 time);
    void mblur_set_alpha(F32 value, F32 time);
    S32 NPCAttackerGetTotal(ezNPCAttackerType inType);
    static bool AllControlOff();

    virtual bool IsInteractioning();

    bool CanSayOneLiner();
    void MakeAIPlayer();
    void MakeHumanPlayer(zPad*, bool);
    void MakeHumanPlayerPort(S32, bool);
    bool IsUsingLeftHUD();
    bool IsUsingRightHUD() { return !IsUsingLeftHUD(); }
    void Portaling(U32);

    static void GiveGalleryPickupPoints(S32);
    static S32 GetGalleryPickupPoints();
    static void ClearGalleryPickupPoints() { galleryPickupPoints = 0; }
    static void SwitchedNavmeshes();

    void Set_gravityDisabled() { zPlayerFlags |= (1 << 4); }

    void Set_cutsceneReady() { zPlayerFlags |= (1 << 14); }

    bool Get_cutsceneReady() const { return (zPlayerFlags >> 14) & 0x1; }
    bool Get_defeated() const { return (zPlayerFlags >> 15) & 0x1; }

    bool Get_humanPlayer() const { return (zPlayerFlags >> 19) & 0x1; }

    void Clear_gravityDisabled() { zPlayerFlags &= ~(1 << 4); }

    void Clear_cutsceneReady() { zPlayerFlags &= ~(1 << 14); }

    bool Get_floor_collision() const { return (zPlayerFlags >> 1) & 0x1; }

    bool Get_collisionOn() const { return (zPlayerFlags >> 3) & 0x1; }

    bool IsCheating() const { return cheatMode; }

    zPad* GetPad()
    {
        return pad;
    }

    zPad* TakePad()
    {
        zPad* p = pad;
        pad = NULL;
        return p;
    }

    virtual void SetEnemyIsNear(bool isit);
    virtual void EnemyKilled(zNPC::zNPCCommon* npc);
    virtual void ParseIni();
    xAnimTable* CreateAnimTable();
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable*);
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    virtual void RegisterCollision(const SphereCollisionResults& sceneCollide);
    virtual bool StayOnGround();
    virtual bool CollideWithNPC();
    virtual F32 InitialDepenetrationVelocity();
    virtual void ReactiveAnimationCollided();

    xSurface* GetFloorSurface() const
    {
        return floor_surface;
    }

    zCombat* GetCombat() const
    {
        return zCombatGetFrom(this);
    }

    zCombat* GetCombat()
    {
        return zCombatGetFrom(this);
    }

    S32 GetCurrentHitPoints() const
    {
        const zCombat* combat = GetCombat();
        if (combat) {
            return combat->currentHitPoints;
        }

        return 0;
    }

    S32 GetMaximumHitPoints() const
    {
        const zCombat* combat = GetCombat();
        if (combat) {
            return combat->maximumHitPoints;
        }

        return 0;
    }

    struct PlayerStats
    {
        S32 enemiesDefeated;
        S32 meleeDamage;
        S32 airMeleeDamage;
        S32 rangeDamage;
        S32 dodgeDamage;
        S32 finishingMoves;
        S32 damageTaken;
        S32 biggestCombo;
        S32 timesDefeated;
    };

    struct mblur_data
    {
        xModelBlur::config_data cfg;
        xModelBlur blur;
    };

    xVec3 trigLastFramePos;
    zHud::HealthMeter* pHealthMeter;
    zHud::SuperMoveVials* pSuperMoveVials;
    zHud::ExperiencePointMeter* pExperiencePointMeter;
    xScene* sc;
    xMat4x3 lastmat;
    PlayerStats playStats;
    S32 brain_id;
    xVec3 floor_pos;
    xVec3 floor_normal;
    xSphere extraSpheres[MAX_EXTRA_SPHERES];
    S32 numExtraSpheres;
    S32 zPlayerFlags;
    F32 collision_underneath_height;
    F32 collision_underneath_time;
    mblur_data* mblur;

protected:
    zPad* pad;
    S32 teeter;
    F32 slipFadeTimer;
    S32 slide;
    F32 slideTimer;
    F32 controlOffTimer;
    F32 controlOnTime;
    U32 controlOff;
    U32 controlOnEvent;
    zPlayerCheckPoint checkPoint;
    bool cheatMode;
    zMeshPosition validMeshPos;
    zMeshPosition currentMeshPos;
    zMeshCircle meshCircle;
    zPlayerInput playerInput;
    U8 unk2D4[0xC];
    zHelperAI helperAI;
    xDecalSimple visuallyIdentifyDecal;
    xVec3 lastDeltaPos;
    F32 update_dt;
    F32 last_update_dt;
    xVec3 update_motion;
    xVec3 previous_position;
    zJump* jump;
    xVec3 predictRotate;
    xVec3 predictTranslate;
    F32 predictAngV;
    xVec3 predictCurrDir;
    F32 predictCurrVel;
    zSlideCam* slideCam;
    xJSPHeader* floor_jsp;
    xClumpCollBSPTriangle* floor_bspTriangle;
    xVec3 floorNorm;
    S32 slope;
    F32 floor_collision_timer;
    F32 floor_distance;
    xEnt* floor_entity;
    U32 floor_oid;
    xSurface* floor_surface;
    U32 collisionFlags;
    U8 currentIsNearLedge;
    U8 currentIsNearLedgeValid;
    F32 fallingTime;
    F32 idleAnimationTimer;
    F32 noStandFloorTimer;
    U32 lorezModelID;
    xModelInstance* lorezModel;
    xModelInstance* hirezModel;
    zNPCAttackerData npcAttacker[3];
    zNPC::zNPCCommon* roundRobinMelee;
    F32 roundRobinTimeOut;
    F32 enemyKilledComboTimer;
    S32 enemyKilledCombo;

private:
    F32 depenetration_velocity;
    xEntShadow entShadow_embedded;
    xShadowSimpleCache simpShadow_embedded;
    U32 loaded_assetid;
    xEntDrive drv;
    U8 unkD70[0x50];
    U16 parametersSize;
    xModelAssetParam* parameters;
    xEnt* reticleTarget;
    RpAtomic* reticleModel;
    F32 reticleRot;
    F32 reticleAlpha;
    xMat4x3 reticleMat;
    F32 idleSoundTimer;
    U32 oldSlidePen;

public:
    U32* hitSoundsMap;

    static S32 galleryPickupPoints;
};

#endif
