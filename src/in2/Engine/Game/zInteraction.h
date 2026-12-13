#ifndef ZINTERACTION_H
#define ZINTERACTION_H

#include "xBase.h"
#include "xMath3.h"
#include "zFrozoneIce.h"
#include "zInteractionAsset.h"
#include "zOtherAsset.h"

struct xAnimSingle;
struct xAnimTransition;
struct xEnt;
struct xLight;
class xNurbs;
struct zCommonPlayer;
struct zEntTrigger;
struct zProgressScript;
struct zScene;

enum zInteractionType
{
    // GUESSED NAMES, except eInteractionTypeCount
    eInteractionTypeLift,
    eInteractionTypeIceBridge,
    eInteractionTypeSwitchLever,
    eInteractionTypeCount
};

class zInteraction : public xBase
{
protected:
    xEnt* object;
    zEntTrigger* trigger;
    zCommonPlayer* interactingPlayer;
    zInteractionType type;
    zInteractionAsset* asset;
    F32 logoAlpha;
    bool activated;
    bool available;

public:
    zInteraction(zInteractionAsset* theAsset);
    void Reset();
    bool CheckTrigger(zCommonPlayer* player);
    bool StartInteracting(zCommonPlayer* player);
    void DisplayHud(zCommonPlayer* player);
    void Update(F32 dt);
    void RenderIcon();

    virtual void Start(zCommonPlayer* player) { interactingPlayer = player; }
    virtual void Stop();
    virtual void Ready() {}
    zInteractionType GetType() const { return type; }
    xEnt* GetObject() { return object; }
};

enum zLiftState
{
    eLiftStateIdle,
    eLiftStateStruggle,
    eLiftStateDrop,
    eLiftStateToss,
    eLiftStateCount,
    eLiftStateForceSize = FORCEENUMSIZEINT
};

struct zLiftTranslate
{
    F32 origHeight;
};

struct zLiftRotate
{
    xVec3 rotVec;
    xMat3x3 origMat;
    F32 currAngle;
};

struct zLiftInfo
{
    union
    {
        zLiftTranslate lift;
        zLiftRotate tilt;
    };
};

// zLift::runFlags
#define k_ZLIFT_COMPLETED 0x1 // GUESSED NAME

class zLift : public zInteraction
{
public:
    static void SceneInit(zScene* zsc);
    static void SceneReset(zScene* zsc);
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);

    zLift(zLiftAsset* theAsset);
    void ResetLift();
    void ResetTilt();
    void Reset();
    virtual void Start(zCommonPlayer* player);
    virtual void Stop();
    void Completed();
    virtual void Ready();
    void EvaluateContact();
    void Update(F32 dt);
    void MoveLift();
    void CalcTilt();
    void MoveTilt();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    zLiftAsset* GetAsset() { return (zLiftAsset*)asset; }
    zLiftState GetState() const { return liftState; }

protected:
    zLiftState liftState;
    zProgressScript* forward;
    pointer_asset* stand;
    F32 speed;
    xVec3 contactOffset;
    xVec3 contactPoint;
    zLiftInfo info;
    U32 runFlags;
};

// GUESSED NAMES
enum zIceBridgeState
{
    eIceBridgeStateIdle,
    eIceBridgeStateBuild
};

class zIceBridge : public zInteraction
{
public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
    static void SceneReset(zScene* zsc);

    zIceBridge(zIceBridgeAsset* theAsset);
    virtual void Start(zCommonPlayer* player);
    virtual void Stop();
    void Completed();
    void Update(F32 dt);
    void PostUpdate(F32 dt);
    virtual void Ready();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    zIceBridgeAsset* GetAsset() { return (zIceBridgeAsset*)asset; }
    zIceBridgeState GetState() { return bridgeState; }
    xVec3 GetCurrentPos() { return endPos; }

protected:
    // GUESSED NAMES
    zIceBridgeState bridgeState;
    xNurbs* path;
    pointer_asset* stand;
    F32 time;
    zFrozoneIceConfig config;
    xVec3 endPos;
    bool collisionPending;
};

enum zSwitchLeverState
{
    eSwitchLeverOff,
    eSwitchLeverOn,
    eSwitchLeverSwitchingOff,
    eSwitchLeverSwitchingOn,
    eSwitchLeverCount
};

class zSwitchLever : public zInteraction
{
public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
    static void SceneReset(zScene* zsc);

    zSwitchLever(zSwitchLeverAsset* theAsset);
    void SwitchedOn(bool sendEvent);
    void SwitchedOff(bool sendEvent);
    void SwitchChangeCB(xAnimTransition*, xAnimSingle* anim);
    void Reset();
    void CollisionOn();
    void CollisionOff();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void Activate(bool active);
    virtual void Start(zCommonPlayer* thePlayer);
    virtual void Stop();
    void Update(F32 dt);
    void RenderModels();
    virtual void Ready();
    bool Available();
    bool Lock(xEnt* ent);
    void Unlock(xEnt* ent);

    bool Switching() { return state == eSwitchLeverSwitchingOff || state == eSwitchLeverSwitchingOn; }
    zSwitchLeverAsset* GetAsset() { return (zSwitchLeverAsset*)asset; }
    zSwitchLeverState GetState() { return state; }
    xVec3* GetLocation() { return &((zSwitchLeverAsset*)asset)->location; }

protected:
    pointer_asset playerLocation;
    xLight* light;
    zSwitchLeverState state;
    F32 animPercent;
    xEnt* lockedEntity;
    xBase* sparksOff;
    xBase* sparksOn;
};

void zInteraction_SceneInit(zScene* zsc);
void zInteraction_SceneReset(zScene* zsc);
void zInteraction_Update(F32 dt);
void zInteraction_PostUpdate(F32 dt);
void zInteraction_RenderIcons();
void zInteraction_RenderModels();

#endif
