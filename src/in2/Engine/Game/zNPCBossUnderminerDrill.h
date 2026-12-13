#ifndef ZNPCBOSSUNDERMINERDRILL_H
#define ZNPCBOSSUNDERMINERDRILL_H

#include "zNPCCommon.h"
#include "xGlobals.h"
#include "zPlayer.h"
#include "zNPCBehavior.h"
#include "zNPCMove.h"
#include "zNPCTypes.h"
#include "xDecal.h"
#include "xLaserBolt.h"
#include "xMath.h"
#include "zExplosion.h"

class zNPCBossUnderminerUM;
struct zParticleGeneratorEarthDust;
struct zShrapnelAsset;

enum eUMBossStage
{
    // GUESSED NAMES
    eUMBossStageA,
    eUMBossStageB,
    eUMBossStageC,
    eUMBossStageD,
    eUMBossStageE,
    eUMBossStageF
};

enum eDamage
{
    eDamageNone,
    // GUESSED NAMES
    eDamageLight,
    eDamageHeavy,
    eDamageCount
};

enum eSound
{
    // GUESSED NAMES
    eSoundNone,
    eSoundHit,
    eSoundTaunt,
    eSoundCommand,
    eSoundMonologue,
    eSoundIsHit,
    eSoundMissile3,
    eSoundMissile4,
    eSoundLaser,
    eSoundDeath,
    eSoundSlashHit,
    eSoundSlashStart,
    eSoundSlashLoop,
    eSoundRamStart,
    eSoundRamLoop,
    eSoundRamStop,
    eSoundJumpLoop,
    eSoundJumpStop,
    eSoundMissileReady,
    eSoundMissileStop,
    eSoundMissileLaunch,
    eSoundMissileLock,
    eSoundCount
};

// GUESSED NAMES, except MAX_SPARKS
#define MAX_BODY_ICICLES 13
#define MAX_SPARKS 5
#define MAX_SPARK_TIMERS 3

class zUMBodyIcicle
{
public:
    void Init(xEnt* ent);
    void Grow(F32 dt);
    void Render();
    void Shatter();

    struct icicle
    {
        // GUESSED NAMES, except model, scale
        xModelInstance* model;
        U32 bone;
        F32 maxScale;
        F32 scale;
        F32 alpha;
        F32 fadeTime;
        F32 rot;
    };

    // GUESSED NAMES
    icicle icicles[MAX_BODY_ICICLES];
    S32 last;
    xEnt* ent;
    F32 growAccum;
};

class zNPCBossUnderminerDrillIdle : public zNPC::idle
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCBossUnderminerDrillIdle"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }
};

class zNPCBossUnderminerDrillCommand : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCBossUnderminerDrillCommand"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }

    // GUESSED NAMES
    xSndHandle dialogHandle;
    U8 done;
    bool unk55;
};

class zNPCBossUnderminerDrillTaunt : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCBossUnderminerDrillTaunt"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }

    // GUESSED NAMES
    S32 tauntIndex;
    xSndHandle dialogHandle;
};

class zNPCBossUnderminerDrillJumpToArena : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCBossUnderminerDrillJumpToArena"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }

    bool AttackHit(bool* hitPlayer0, bool* hitPlayer1);

    // GUESSED NAMES
    xVec3 target;
    xVec3 dir;
    xSndHandle jumpSound;
};

class zNPCBossUnderminerDrillJumpFromArena : public zNPC::idle
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCBossUnderminerDrillJumpFromArena"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }

    // GUESSED NAMES
    xVec3 target;
    xVec3 dir;
    xSndHandle jumpSound;
    F32 jumpTime;
};

class zNPCBossUnderminerDrillSlash : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCBossUnderminerDrillSlash"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return true; }

    bool AttackHit(bool* hitPlayer0, bool* hitPlayer1);

    // GUESSED NAMES
    xSndHandle loopSound;
    xVec3 targetPos;
    F32 speed;
    F32 maxSpeed;
    F32 timer;
};

class zNPCBossUnderminerDrillFrozen : public zNPCCommonBehavior
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCBossUnderminerDrillFrozen"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual bool DamageTransitionAllowable() { return state == 1 && !shaking; }

    bool SetStateFrozen();

    // GUESSED NAMES
    F32 timer;
    F32 thawTime;
    S32 state;
    zShrapnelAsset* thawShrapnel;
    F32 shakeDir;
    bool shaking;
    F32 hitShakeTimer;
    bool wasHit;
    U8 unk4C[0x4];
};

class zNPCBossUnderminerDrillMissile : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCBossUnderminerDrillJumpFromArena"; } // BUG: should be "zNPCBossUnderminerDrillMissile"
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void preRender();
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }

    void Aim(F32 dt, bool left);
    void FireProjectile(bool left);

    U8 unk50[0x18];
    // GUESSED NAMES
    F32 timer;
    F32 shotTimer;
    F32 lastDt;
    bool aiming;
    xSndHandle dialogHandle;
    S32 shotsLeft;
    xMat4x3 launchMat;
};

class zNPCBossUnderminerDrillSwing : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCBossUnderminerDrillSwing"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool CanBeFrozen();
    virtual bool CanBeTargeted();

    bool AttackHit(bool* hitPlayer0, bool* hitPlayer1);

    // GUESSED NAMES
    xSndHandle loopSound;
    F32 stateTimer;
    U8 unk58[0xC];
    F32 speed;
    xVec3 dir;
    F32 maxSpeed;
};

class zNPCBossUnderminerDrillSpin : public zNPCMove
{
public:
    virtual const char* getName() { return "zNPCBossUnderminerDrillSpin"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }

    bool AttackHit(bool* hitPlayer0, bool* hitPlayer1);

    F32 angle; // GUESSED NAME
};

class zNPCBossUnderminerDrillHitReact : public zNPCMove
{
public:
    virtual const char* getName() { return "zNPCBossUnderminerDrillHitReact"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }

    // GUESSED NAMES
    xSndHandle dialogHandle;
    F32 timer;
    U8 unk58[0xC];
};

class zNPCBossUnderminerDrillRun : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCBossUnderminerDrillRun"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }

    bool AttackHit(bool* hitPlayer0, bool* hitPlayer1);

    // GUESSED NAMES
    xSndHandle loopSound;
    xVec3 target;
    xVec3 moveDir;
    F32 speed;
};

class zNPCBossUnderminerDrillLaser : public zNPCMove
{
public:
    // GUESSED NAMES
    struct cannon
    {
        F32 yaw;
        F32 yaw_vel;
        F32 yaw_goal;
        F32 yaw_accel;
        F32 yaw_max_vel;
        F32 pitch;
        F32 pitch_vel;
        F32 pitch_goal;
        F32 pitch_accel;
        F32 pitch_max_vel;
        xEnt* ent;
        U8 unk2C[0x10];
    };

    virtual const char* getName() { return "zNPCBossUnderminerDrillLaser"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual void setup();
    virtual void reset();
    virtual bool CanBeFrozen() { return false; }
    virtual bool CanBeTargeted() { return false; }
    virtual void render_extra();

    void ResetLaser();
    void start_firing(F32 dt);
    void refresh_target();
    void EmitBolts(F32 dt);
    void InterpolateRotation(S32 which, F32 dt);
    void set_turn_speed(F32 yaw_accel, F32 yaw_max_vel, F32 pitch_accel, F32 pitch_max_vel);
    F32 GetYawToTarget(const xVec3& from, const xVec3& to);
    F32 GetPitchToTarget(const xVec3& from, const xVec3& to);
    void AimAtTarget(F32 dt);

    // GUESSED NAMES
    bool firstVolley;
    U8 unk51[0xF];
    bool delayed;
    F32 delayTimer;
    U8 unk68[0x4];
    F32 time;
    F32 end_time;
    F32 cooldown;
    U8 unk78[0x38];
    xVec3 target;
    F32 emitted;
    F32 flare_time;
    S32 volley;
    cannon cannons[2];
    xResponseCurve flare_curve;
};

class zNPCBossUnderminerDrill : public zNPC::zNPCCommon
{
public:
    zNPCBossUnderminerDrill();

    static void create_anim_table(xAnimTable* table);
    static void InitCombatAttacks();

    virtual const char* get_type_name() const { return "zNPCBossUnderminerDrill"; }

    class inst_type : public zNPC::zNPCInstance
    {
    public:
        inst_type(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
            : zNPCInstance(model_asset, type, npc_asset, npc_asset_size)
        {
        }

        virtual void create_data(void* mem)
        {
            npc_data = new (mem) zNPCBossUnderminerDrill;
            npc_data->init(this);
            npc_data->reset();
        }
    };

    virtual S32 GetNPCType() { return eNPCType_BossUnderminerDrill; }
    virtual void init(zNPC::zNPCInstance* init_inst);
    virtual void reset();
    virtual void update_bounds();
    virtual void render_extra();
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    virtual F32 GetAIHelperHintSafeDistance();
    virtual bool CanHelperAITarget();
    virtual zNPCCombatInitData* GetCombatData();
    virtual void UpdateFrozen(F32 dt);
    virtual void BuildStateMachine();
    virtual void SetDefaultAndEventStates();
    virtual void NPCFXUpdate(F32 dt);
    virtual void NPCFXRender();
    virtual void damage(const zCombatDamageInfo& damageInfo);
    virtual bool Freeze(F32 intensity);
    virtual void scene_exit();
    virtual void SetCombat();

    bool ShouldBeInvincible();
    void UpdateBolts(F32 dt);
    void SetupBoltEmitter();
    void RefreshBoltDecals();
    static void BoltImpactCallback(xLaserBoltEmitter::bolt& b, void* context);
    void ModelSwap(eDamage level, bool shatter);
    void EndCurrentStage();
    void SetTheStage(eUMBossStage stage);
    void SoundInitAssetTable();
    xSndHandle SoundPlayEffect(eSound sound, F32 volume = -1.0f);
    xSndHandle SoundPlayDialog(eSound sound);
    void SoundStop(xSndHandle& handle);
    void DoDamageAndKnockback(S32 player, bool knockback, S32 damage);
    void FaceCenter();
    void goToNextAttack();
    void updateBossMeter();
    void UpdateDamageStateFX(F32 dt);
    void EmitSmoke(F32 dt, U32 bone);
    void EmitSparks(U32 bone, bool burst);
    void UpdateSparks(F32 dt);
    void ShatterBodyIce();
    void EmitSteam(F32 dt, U32 bone);
    bool kneePlayerTooClose();
    bool playerTooClose();
    void CalcJump(xVec3 to, F32 gravity, F32 time);
    S32 EvalJump(F32 dt, F32 time, bool landing);
    F32 get_angle_difference(const xVec3* startDir, const xVec3* endDir) const;
    F32 apply_angle_diff(F32 angle_difference, F32 dt, F32 turning_speed);

    void SetReturnToThis(behavior* b) { returnToThis = b; }

    void ChangeTargettedPlayer()
    {
        if (!CURPLAYERS[(targettedPlayer + 1) & 1]->IsDead()) {
            targettedPlayer = (targettedPlayer + 1) & 1;
        }
    }

    void VerifyTargettedPlayer()
    {
        if (CURPLAYERS[targettedPlayer & 1]->IsDead()) {
            targettedPlayer = (targettedPlayer + 1) & 1;
        }
    }

    eDamage GetDamageLevel() const { return damageLevel; }

    // GUESSED NAMES
    zNPCBossUnderminerDrillIdle idleState;
    zNPCBossUnderminerDrillRun runState;
    zNPCBossUnderminerDrillTaunt tauntState;
    zNPCBossUnderminerDrillCommand commandState;
    zNPCBossUnderminerDrillJumpToArena jumpToArenaState;
    zNPCBossUnderminerDrillJumpFromArena jumpFromArenaState;
    zNPCBossUnderminerDrillSlash slashState;
    zNPCBossUnderminerDrillFrozen frozenState;
    zNPCBossUnderminerDrillMissile missileState;
    zNPCBossUnderminerDrillSwing swingState;
    zNPCBossUnderminerDrillSpin spinState;
    zNPCBossUnderminerDrillHitReact hitReactState;
    zNPCBossUnderminerDrillLaser laserState;
    behavior* returnToThis;
    zNPCBossUnderminerUM* um;
    struct
    {
        xLaserBoltEmitter laser;
        xLaserBoltEmitter::effect_data launch_effect[1];
        xLaserBoltEmitter::effect_data head_effect[2];
        xLaserBoltEmitter::effect_data impact_effect[2];
        xDecalEmitter trail;
        S32 impact_explosion;
        xDecal::emit_context decal_player;
        xResponseCurve decal_player_curve;
        xDecal::emit_context decal_env;
        xResponseCurve decal_env_curve;
        F32 hit_player_timer;
    } bolt;
    U8 unkCC8[0x4];
    eUMBossStage currentStage;
    S32 stageVariant;
    S32 unkCD4;
    F32 spinDelay;
    S32 attackPhase;
    bool unkCE0;
    S32 targettedPlayer;
    bool stageEnded;
    U8 unkCE9[0x3];
    xSndGroupHandle sounds[eSoundCount];
    U8 unkD44[0x10];
    zParticleGeneratorEarthDust* dirtGenerator;
    zParticleGeneratorEarthDust* dustGenerator;
    F32 dustTimer;
    bool dustActive;
    bool damaged;
    S32 damageSource;
    S32 damageType;
    bool unkD6C;
    xVec3 hitDirection;
    bool unkD7C;
    bool minionsDead;
    S32 unkD80;
    bool unkD84;
    bool unkD85;
    bool unkD86;
    bool aimLeft;
    U8 unkD88[0x8];
    xMat3x3 aimRot;
    xParabola jumpParabola;
    F32 jumpTime;
    xEnt* platform;
    bool platformMoving;
    xVec3 platformPos;
    S32 runCount;
    zUMBodyIcicle bodyIcicle;
    F32 thawTimer;
    bool thawing;
    U8 unkF7D[0x3];
    F32 unkF80;
    zShrapnelAsset* iceShrapnel;
    S32 unkF88;
    xSndHandle tauntSound;
    F32 dialogTimer;
    U8 runNext;
    U8 slashNext;
    U8 unkF96;
    U8 swingNext;
    U8 missileNext;
    U8 idleNext;
    U8 tauntNext;
    U8 jumpToArenaNext;
    U8 jumpFromArenaNext;
    U8 spinNext;
    U8 hitReactNext;
    U8 laserNext;
    bool unkFA0;
    bool unkFA1;
    bool unkFA2;
    U8 unkFA3[0x1];
    F32 unkFA4;
    F32 unkFA8;
    F32 unkFAC;
    F32 unkFB0;
    F32 unkFB4;
    xVec3 unkFB8;
    F32 unkFC4;
    xVec3 unkFC8;
    F32 unkFD4;
    xVec3 unkFD8;
    F32 unkFE4;
    eDamage damageLevel;
    zShrapnelAsset* damageShrapnel;
    F32 steamAccum;
    F32 smokeAccum;
    struct
    {
        bool burst;
        F32 time;
        U32 bone;
        U8 unkC[0x8];
        zExplosion::trail_emitter emitter;
    } sparks[MAX_SPARKS];
    U8 unk114C[0x4];
    F32 unk1150;
    xVec3 unk1154;
    zExplosion::trail_emitter unk1160;
    F32 sparkTimers[MAX_SPARK_TIMERS];
    U8 unk119C[0x4];
};

void zNPCBossUnderminerDrill_KillMe();

extern zNPCBossUnderminerDrill* boss;

#endif
