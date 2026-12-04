#ifndef ZFROZONEPLAYERACTIONS_H
#define ZFROZONEPLAYERACTIONS_H

#include "zCommonPlayerActions.h"

enum ezFrozonePlayerActions
{
    ezFrozonePlayerActions_Freeze = 0x12,
    ezFrozonePlayerActions_IceGlide,
    ezFrozonePlayerActions_Bridge,
    ezFrozonePlayerActions_Count
};

class zFrozonePlayerDodge : public zPlayerDodge
{
    friend class zFXFrozoneDodge;
};

class zFrozonePlayerFreeze : public zCommonPlayerAction
{
public:
    F32 GetFreezeRayRange() const;
    void GetFreezeRayOrigin(xVec3&);
};

#endif
