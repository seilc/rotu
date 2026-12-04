#ifndef ZNPCMELEE_H
#define ZNPCMELEE_H

#include "zNPCMove.h"

#include <rwcore.h>

struct zCutsceneMgr;
struct NCINEntry;
struct RpAtomic;
struct zShrapnelAsset;
class zForceFieldEffect;
struct zPlayer;

namespace zNPC {

class zNPCMelee
{
public:
    static void cinfxUpdateUT13(const zCutsceneMgr*, NCINEntry*, S32);
    static void cinfxAnimateUT13(const zCutsceneMgr*, NCINEntry*, RpAtomic*, RwMatrix*, U32, U32, U32&);
    static void cinfxRenderUT13(const zCutsceneMgr*, NCINEntry*);
};

class zNPCMeleeProjectile : public move
{
public:
    S32 frameCount;
    S32 flags;
};

class zNPCMeleeCarry : public zBehaviorImplementation<zNPCCommon>
{
public:
    zNPCMeleeCarry() : entered(false) {}

    virtual void ThrowDone();
    virtual bool ShouldEscapeGrab();

    bool entered;
    xVec3 prevCenter;
    xEnt* throwTarget;
    zPlayer* player;
    zCombatDamageInfo damageInfo;
    F32 carryTime;
    F32 arcEmitTimer;
};

class zNPCMeleeFrozenBaseClass : public zBehaviorImplementation<zNPCCommon>
{
public:
    virtual void Shatter(xEnt* shatterer);

    zShrapnelAsset* shatterShrapnel;
};

class zNPCMeleeFrozenCarry : public zNPCMeleeFrozenBaseClass
{
public:
    zNPCMeleeFrozenCarry() : entered(false) {}

    virtual bool ShouldEscapeGrab();

    bool entered;
    bool grabAnimDone;
    xVec3 prevCenter;
    xEnt* throwTarget;
    zPlayer* player;
    F32 carryTime;
    zShrapnelAsset* crackShrapnel;
};

class zNPCMeleeShield : public zNPCMove
{
public:
    virtual void SetupShield(U32, const xVec3& poi);
    virtual bool GetShieldStatus() { return shieldDone; }
    virtual void KeepShielding();

    bool damageAllowed;
    bool shieldDone;
    F32 shieldTime;
    bool fadingOut;
    F32 fadeTimer;
    xVec3 shieldPoi;
    zForceFieldEffect* forceField;
    F32 rippleTimer;
};

} // namespace zNPC

#endif
