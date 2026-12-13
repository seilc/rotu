#ifndef ZVENT_H
#define ZVENT_H

#include "xBase.h"
#include "xDynAsset.h"
#include "xParEmitter.h"
#include "xSnd.h"

struct xCollis;
struct xEnt;
struct zVentType;

enum eVentState
{
    eVentStateIdle,
    eVentStateWarn,
    eVentStateDamage,
    eVentStateOff,
    eVentStateMax
};

// zVent::asset_type::flags
// GUESSED NAMES
#define k_ZVENT_BOULDER_DESTROY 0x1
#define k_ZVENT_USE_TIMERS 0x2
#define k_ZVENT_DAMAGE_SPONGEBALL 0x4

struct zVent : xBase
{
    struct asset_type : xDynAsset
    {
        U32 ventType;
        xVec3 loc;
        xVec3 dir;
        F32 lowerLeftX;
        F32 lowerLeftY;
        F32 lowerLeftZ;
        xVec3 upperRight;
        F32 boulderInfluence;
        U32 flags;
        F32 idleTime;
        F32 warnTime;
        F32 damageTime;
        S32 damagePoints;
    };

    const asset_type* asset;
    xMat4x3 mat;
    eVentState state;
    F32 timeRemaining;
    xSndHandle snd;
    xSndGroupHandle idleSndID;
    xSndGroupHandle warningSndID;
    xSndGroupHandle damageSndID;

private:
    zVentType* ventType;
    xVec3 initVelocity[eVentStateMax];
    xParEmitter idleEmit;
    xParEmitter warnEmit;
    xParEmitter damageEmit;

public:
    void load(const asset_type& a);
    void refreshMat();
    void reset();
    S32 checkHitPlayer(xEnt* tgt, xCollis* collide);
    void update(F32 dt);
    xSndHandle playSound(xSndGroupHandle sndID);
    void changeState(eVentState newState);
    void render();

    static void load(xBase& data, xDynAsset& asset, size_t asset_size);
    static void setupAll();
    static void updateAll(F32 dt);
    static void renderAll();
    void setup();
    static void cbDispatch(xBase*, xBase* to, U32 event, const F32*, xBase*, U32);
    void debugRender() {}
    void debugInit() {}
};

#endif
