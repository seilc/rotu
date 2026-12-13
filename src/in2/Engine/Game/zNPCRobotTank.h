#ifndef ZNPCROBOTTANK_H
#define ZNPCROBOTTANK_H

#include "zExplosion.h"
#include "zNPCCommon.h"
#include "zNPCMove.h"

#include <rwcore.h>

struct zCutsceneMgr;
struct NCINEntry;
struct RpAtomic;
struct xResponseCurve;
struct zShrapnelAsset;
class zNPCProjectileMetalSheet;

namespace xDecal {
struct emit_context;
}

namespace zNPC {

// GUESSED NAMES
enum ezTankAction
{
    ezTankAction_None = -1,
    ezTankAction_Melee,
    ezTankAction_Throw,
    ezTankAction_Taunt,
    ezTankAction_LongTaunt
};

class zNPCTankAttackPattern
{
public:
    zNPCTankAttackPattern()
    {
        pattern = 0;
        ResetAction();
    }

    S32 GetCurrentAction();
    void UpdateCurrentAction();
    void SetPattern(S32 inPattern);
    void ResetAction() { action = 0; }

private:
    // GUESSED NAMES
    S32 pattern;
    S32 action;
};

#define MAX_TANK_ICICLES 13 // GUESSED NAME

class zTankBodyIcicle
{
public:
    // GUESSED NAMES
    struct TankIcicle
    {
        xModelInstance* model;
        S32 bone;
        F32 maxScale;
        F32 scale;
        F32 alpha;
        F32 fadeInTime;
        F32 rotation;
    };

    void Init(xEnt* inOwner);
    void Grow(F32 dt);
    void Render();
    void Shatter();

    // GUESSED NAMES
    TankIcicle icicles[MAX_TANK_ICICLES];
    S32 lastIcicle;
    xEnt* owner;
    F32 growth;
};

#define MAX_TANK_FROSTS 12 // GUESSED NAME

class zTankBodyFrost
{
public:
    struct TankFrost
    {
        // GUESSED NAMES
        xModelInstance* model;
        S32 bone;
        F32 alpha;
        F32 fadeInTime;
    };

    void Init(xEnt* inOwner);
    void Grow(F32 dt);
    void Render();
    void Shatter();

    // GUESSED NAMES
    TankFrost frosts[MAX_TANK_FROSTS];
    xEnt* owner;
    S32 numFrosts;
    F32 nextFrostTimer;
};

class zNPCRobotTankMeleeAttack : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankMeleeAttack"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual F32 GetAIHelperHintSafeDistance() { return 7.0f; }

    void SetIsSpinAttack(bool inSpin) { isSpinAttack = inSpin; }

private:
    // GUESSED NAMES
    S32 spinning;
    xEnt* target;
    U8 unk58[4];
    bool slamHit;
    bool isSpinAttack;
};

class zNPCRobotTankTaunt : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankTaunt"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual F32 GetAIHelperHintSafeDistance() { return 7.0f; }

    bool TransitionToCombatIdle();
    void UpdateTarget();

private:
    // GUESSED NAMES
    F32 tauntTimer;
    xEnt* target;
    F32 targetTimer;
};

class zNPCRobotTankLongTaunt : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankLongTaunt"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual F32 GetAIHelperHintSafeDistance() { return 7.0f; }

    bool TransitionToCombatIdle();
    void UpdateTarget();

private:
    // GUESSED NAMES
    F32 tauntTimer;
    xEnt* target;
    F32 targetTimer;
};

#define MAX_TANK_THROWN_SHEETS 3 // GUESSED NAME

class zNPCRobotTankThrowAttack : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankThrowAttack"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void updateBehavior(F32 dt);
    virtual F32 GetAIHelperHintSafeDistance() { return 7.0f; }

private:
    // GUESSED NAMES
    xEnt* target;
    U8 unk54[4];
    S32 numSheets;
    zNPCProjectileMetalSheet* sheets[MAX_TANK_THROWN_SHEETS];
};

class zNPCRobotTankIdle : public zNPCCommonBehavior
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankIdle"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
};

class zNPCRobotTankNotice : public zNPCCommonBehavior
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankNotice"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual F32 GetAIHelperHintSafeDistance() { return 7.0f; }
};

class zNPCRobotTankCombatIdle : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankCombatIdle"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual F32 GetAIHelperHintSafeDistance() { return 7.0f; }

    void UpdateTarget();

private:
    // GUESSED NAMES
    xEnt* target;
    F32 targetTimer;
    F32 idleTimer;
};

class zNPCRobotTankMoveTo : public zNPCMove
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankMoveTo"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool CanBeFrozen();
    virtual F32 GetAIHelperHintSafeDistance() { return 7.0f; }

    bool HaveArrived() const { return arrived; }

private:
    // GUESSED NAMES
    S32 moveType;
    xVec3 dest;
    bool arrived;
};

class zNPCRobotTankFrozen : public zNPCCommonBehavior
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankFrozen"; }
    virtual void setup();
    virtual F32 GetAIHelperHintSafeDistance();
    virtual bool DamageTransitionAllowable();
    virtual bool DamageCanBeDealt() { return true; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();

    void ForceThaw();
    U32 SetStateFrozen(xAnimTransition* tran, xAnimSingle* single);
    bool FrozenTimeUp();
    bool FreezeDone() { return state == 3; }

    static U32 anSetStateFrozen(xAnimTransition* tran, xAnimSingle* single, void* object)
    {
        if (((zNPCCommon*)object)->get_current_behavior() == NULL) {
            return 0;
        }
        return ((zNPCRobotTankFrozen*)((zNPCCommon*)object)->get_current_behavior())->SetStateFrozen(tran, single);
    }

private:
    // GUESSED NAMES
    F32 timer;
    F32 thawTime;
    S32 state;
    zShrapnelAsset* thawShrapnel;
    F32 shakeDir;
    bool forceThaw;
};

class zNPCRobotTankDamage : public zNPCCommonBehavior
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankDamage"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool damage(zCombatDamageInfo& damageInfo);
    virtual bool DamageTransitionAllowable();
    virtual bool DamageCanBeDealt() { return true; }

    void ModifyDamage(zCombatDamageInfo& damageInfo);
    bool DamageDone() { return hasAnimEnded(NULL); }

    bool ToCombatIdle() { return DamageDone() && damageType == 0; }
    bool ToFrozen() { return DamageDone() && damageType == 1; }
    bool ToProne() { return DamageDone() && damageType == 2; }

private:
    S32 damageType; // GUESSED NAME
};

class zNPCRobotTankProne : public zNPCCommonBehavior
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCRobotTankProne"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual bool DamageTransitionAllowable();

    void ForceRecover();
    U32 ProneAnimChange(xAnimTransition* tran, xAnimSingle* single);
    bool ProneTimeUp();

    bool ProneDone() { return recovering && hasAnimEnded(NULL); }

    static U32 anProneAnimChange(xAnimTransition* tran, xAnimSingle* single, void* object)
    {
        if (((zNPCCommon*)object)->get_current_behavior() == NULL) {
            return 0;
        }
        return ((zNPCRobotTankProne*)((zNPCCommon*)object)->get_current_behavior())->ProneAnimChange(tran, single);
    }

private:
    // GUESSED NAMES
    F32 proneTime;
    F32 timer;
    bool recovering;
    bool forceRecover;
};

class zNPCRobotTankPreDeath : public zNPCCommonBehavior
{
public:
    virtual const char* getName() { return "zNPCRobotTankPreDeath"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual void exitBehavior();
    virtual bool DamageTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }

    bool PreDeathDone() const { return timer <= 0.0f; }

private:
    // GUESSED NAMES
    zShrapnelAsset* deathShrapnel;
    zShrapnelAsset* thawShrapnel;
    F32 timer;
};

// GUESSED NAMES
#define MAX_TANK_SPARKS 5
#define MAX_TANK_BURST_SPARKS 3
#define MAX_TANK_DAMAGE_MODELS 3

class zNPCRobotTank : public zNPCCommon
{
public:
    // GUESSED NAMES
    struct TankSpark
    {
        bool burst;
        F32 time;
        U32 bone;
        U8 unk0C[8];
        zExplosion::trail_emitter emitter;
    };

    zNPCRobotTank();

    static void create_anim_table(xAnimTable* table);
    static void InitCombatAttacks();

    static void cinfxTankSlamUpdate(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxTankSlamAnimate(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxTankSlamRender(const zCutsceneMgr*, NCINEntry*);
    static void cinfxTankSlamAddTweaks(const char*, NCINEntry*);

    virtual void init(zNPCInstance* init_inst);
    virtual void reset();
    virtual void render_npc();
    virtual void render_npc_freezing();
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    virtual bool CanBeTargeted();
    virtual const char* get_type_name() const { return "human|zNPCRobotTank"; }

    class inst_type : public zNPC::zNPCInstance
    {
    public:
        inst_type(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
            : zNPCInstance(model_asset, type, npc_asset, npc_asset_size)
        {
        }

        virtual void create_data(void* mem)
        {
            npc_data = new (mem) zNPCRobotTank;
            npc_data->init(this);
            npc_data->reset();
        }
    };

    virtual S32 GetNPCType() { return eNPCType_RobotTank; }
    virtual U32 GetShadowBoneIndex() { return 2; }
    virtual S32 GetNukeBoneIndex() { return 3; }
    virtual void GetNukeBoneOffset(xVec3* offset) { offset->assign(0.0f, 7.0f, 0.0f); }
    virtual zNPCCombatInitData* GetCombatData();
    virtual U32 GetVariant();
    virtual bool IsFrozen() { return returnToThis == frozenState; }
    virtual void UpdateFrozen(F32 dt);
    virtual void BuildStateMachine();
    virtual void SetDefaultAndEventStates();
    virtual void update_npc(F32 dt);
    virtual void NPCFXUpdate(F32 dt);
    virtual void NPCFXRender();
    virtual bool destroy_throwable(zThrowableSize) { return true; }
    virtual void damage(const zCombatDamageInfo& damageInfo);
    virtual ezHitReaction GetDamageHitReaction(const zCombatDamageInfo& damageInfo, ezHitReactionState inState);
    virtual bool Freeze(F32 intensity);
    virtual F32 GetMeshCircleRadius() { return 3.0f; }
    virtual void SetCombat();
    virtual bool IsProne() { return returnToThis == proneState; }

    bool IsBoss() { return GetVariant() == 1; }
    F32 GetTurnSpeed() { return turnSpeed; }
    bool ShouldTurnToFace() const { return freezeValue <= 0.2f; }
    F32 GetDetectionRadius() const { return detectionRadius; }
    void SetDetectionRadius(F32 radius) { detectionRadius = radius; }
    bool IsInTransit() const { return inTransit; }
    void InTransitOn() { inTransit = true; }
    void InTransitOff() { inTransit = false; }
    xVec3* GetMoveToDest() { return &moveToDest; }
    S32 GetAccumulatedStandingDamage() const { return accumulatedStandingDamage; }
    void ResetAccumulatedStandingDamage() { accumulatedStandingDamage = 0; }
    void AddToAccumulatedStandingDamage(S32 amount) { accumulatedStandingDamage += amount; }
    void SetReturnToThis(behavior* inBehavior) { returnToThis = inBehavior; }
    bool IgnoringNuke() const { return ignoreNukeTimer >= 0.0f; }
    void ResetIgnoreNukeTimer() { ignoreNukeTimer = 4.0f; }
    bool ProneTimeUp() const { return proneState->ProneTimeUp(); }
    bool FrozenTimeUp() const { return frozenState->FrozenTimeUp(); }
    xVec3* GetReticlePos() { return &reticlePos; }

    void ChangeDamageState(S32 newState);
    static void EmitSlamFX(const xMat4x3& hammerMat, const xMat4x3& groundMat);
    void LaunchNukeHitShrapnel();
    void UpdateDamageStateFX(F32 dt);
    void EmitSmoke(F32 dt, U32 bone);
    void EmitSparks(U32 bone, bool burst);
    void EmitHitSpark(const xVec3& pos);
    void UpdateSparks(F32 dt);
    void EmitSteam(F32 dt, U32 bone);
    void ShatterBodyIce();

    static xDecal::emit_context slamDecal;
    static xResponseCurve slamDecalResponseCurve;

    // GUESSED NAMES
    zNPCRobotTankIdle* idleState;
    npc_death* deathState;
    zNPCRobotTankNotice* noticeState;
    zNPCRobotTankCombatIdle* combatIdleState;
    zNPCRobotTankMeleeAttack* meleeAttackState;
    zNPCRobotTankThrowAttack* throwAttackState;
    zNPCRobotTankTaunt* tauntState;
    zNPCRobotTankLongTaunt* longTauntState;
    zNPCRobotTankMoveTo* moveToState;
    zNPCRobotTankFrozen* frozenState;
    zNPCRobotTankDamage* damageState;
    zNPCRobotTankProne* proneState;
    zNPCRobotTankPreDeath* preDeathState;
    behavior* returnToThis;
    S32 accumulatedStandingDamage;
    xModelInstance* damageModels[2][MAX_TANK_DAMAGE_MODELS];
    S32 damageModelBones[MAX_TANK_DAMAGE_MODELS];
    S32 damageLevel;
    xModelInstance* headModel;
    xModelInstance* domeModel;
    zShrapnelAsset* damageStateShrapnel[3];
    zShrapnelAsset* nukeHitShrapnel;
    F32 smokeEmitted;
    F32 steamEmitted;
    TankSpark sparks[MAX_TANK_SPARKS];
    U8 unk628[4];
    F32 hitSparkTime;
    xVec3 hitSparkPos;
    zExplosion::trail_emitter hitSparkEmitter;
    F32 burstSparkTimers[MAX_TANK_BURST_SPARKS];
    zShrapnelAsset* iceShatterShrapnel;
    F32 ignoreNukeTimer;
    bool inTransit;
    xVec3 reticlePos;
    F32 detectionRadius;
    F32 turnSpeed;
    xVec3 moveToDest;
    xBase* moveToSender;
    S32 moveType;
    zNPCTankAttackPattern attackPattern;
    zTankBodyIcicle bodyIcicles;
    zTankBodyFrost bodyFrost;
    F32 thawDelay;
    bool thawing;
    F32 frozenDamageTime;
    U8 unk904[0xC];
};

void zNPCRobotTankChooseDamageAnim(xAnimPlay* play, xAnimState* state, void* object);
bool zNPCRobotTankMeleeAttackToCombatIdleTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankTauntToCombatIdleTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankLongTauntToCombatIdleTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankThrowAttackToCombatIdleTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankIdleToNoticeTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankNoticeToCombatIdleTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankCombatIdleToPreDeathTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankCombatIdleToMoveToTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankCombatIdleToProneTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankCombatIdleToMeleeAttackTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankCombatIdleToThrowAttackTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankCombatIdleToTauntTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankCombatIdleToLongTauntTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankMoveToToCombatIdleTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankFrozenToCombatIdleTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankDamageToPreDeathTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankDamageToCombatIdleTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankDamageToFrozenTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankDamageToProneTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankProneToCombatIdleTest(xEnt* owner, behavior* current, behavior* next);
bool zNPCRobotTankPreDeathToDeathTest(xEnt* owner, behavior* current, behavior* next);
void RenderModelFreezing(xModelInstance* model, F32 r, F32 g, F32 b, F32 a, RwTexture* texture);

} // namespace zNPC

#endif
