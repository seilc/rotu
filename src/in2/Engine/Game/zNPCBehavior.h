#ifndef ZNPCBEHAVIOR_H
#define ZNPCBEHAVIOR_H

#include "zBehavior.h"
#include "zNPCCommon.h"

namespace zNPC {

class move : public zBehaviorImplementation<zNPCCommon>
{
public:
    virtual const char* getName() { return "move"; }
    virtual void setup();
    virtual void reset();

    F32 get_angle_difference(const xVec3* direction) const;
    F32 get_angle_difference(const xVec3* startDir, const xVec3* endDir) const;
    F32 turn_to_face(const xVec3* direction, F32 dt, F32 turning_speed = -1.0f);
    F32 turn_to_face_pos(xVec3* pos, F32 dt, F32 turning_speed);
    F32 apply_angle_diff(F32 angle_difference, F32 dt, F32 turning_speed);
    void accelerate(F32 dt, const xVec3& direction, bool change_anim_speed, F32 move_speed);
    void stop();

protected:
    F32 turn_speed;
    F32 move_speed;
    F32 min_speed;
    F32 acceleration;
    F32 speed;
};

class take_damage : public zBehaviorImplementation<zNPCCommon>
{
public:
    static void create_anim_table(xAnimTable* table); // UNUSED

    // UNUSED: needed to match (code from Incredibles GC)
    virtual const char* getName() { return "take_damage"; }
    virtual void enter_state(const zNPCCommonBehavior*); // UNUSED

private:
    bool hasBeenDamaged;
    xVec3 contact;
    xVec3 direction;
};

class idle : public zBehaviorImplementation<zNPCCommon>
{
public:
    virtual const char* getName() { return "idle"; }
    virtual void enter_state(const zNPCCommonBehavior*);
    virtual bool runnable(F32) { return true; }
};

class npc_death : public zBehaviorImplementation<zNPCCommon>
{
public:
    virtual const char* getName() { return "npc_death"; }
    void Kill();
    virtual S32 GetDeathType() { return -1; }
    virtual void SetDeathType(S32) {}
};

class npc_nuke : public zBehaviorImplementation<zNPCCommon>
{
public:
    virtual const char* getName() { return "npc_nuke"; }

    F32 nukeTimer;
};

}

#endif
