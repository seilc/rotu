#ifndef ZNPCJUMP_H
#define ZNPCJUMP_H

#include "xMath3.h"

class zNPCJump
{
    bool active;
    F32 height;
    F32 speed;
    F32 gravity;
    F32 velocity;
    F32 time;
    F32 totalTime;
    F32 timeUp;
    xVec3 target;
    xVec3 source;
    xVec3 position;

public:
    void Init(const xVec3& inSource, const xVec3& inTarget, F32 inGravity, F32 inHeight);
    bool PastApex() const;
    void Update(F32 dt);
    void GetDirection(xVec3& direction) const;
    bool IsActive() const;
    const xVec3& GetPosition() const { return position; }
    F32 GetTimeRemaining() const { return totalTime - time; }
    F32 GetHorizontalSpeed() const { return speed; }
};

#endif
