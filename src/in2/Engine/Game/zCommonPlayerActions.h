#ifndef ZCOMMONPLAYERACTIONS_H
#define ZCOMMONPLAYERACTIONS_H

#include "zPlayerAction.h"

enum ezCommonPlayerActions
{
    ezCommonPlayerActions_Idle,
    ezCommonPlayerActions_SkidStop,
    ezCommonPlayerActions_Walk,
    ezCommonPlayerActions_Run,
    ezCommonPlayerActions_Slip,
    ezCommonPlayerActions_Jump,
    ezCommonPlayerActions_Fall,
    ezCommonPlayerActions_Land,
    ezCommonPlayerActions_Triggered,
    ezCommonPlayerActions_Dodge,
    ezCommonPlayerActions_Ledge,
    ezCommonPlayerActions_Hit,
    ezCommonPlayerActions_Launch,
    ezCommonPlayerActions_Defeated,
    ezCommonPlayerActions_Punch,
    ezCommonPlayerActions_Nuke,
    ezCommonPlayerActions_SwitchLever,
    ezCommonPlayerActions_Cheat
};

enum DodgeState
{
    DODGE_NONE,
    DODGE_START,
    DODGE_EXECUTE
};

enum DodgeDir
{
    DODGE_FRONT,
    DODGE_LEFT,
    DODGE_BACK,
    DODGE_RIGHT
};

class zCommonPlayerAction : public zPlayerAction
{
};

class zPlayerDodge : public zPlayerAction
{
protected:
    DodgeState dodgeState;
    DodgeDir dodgeDir;
};

#endif
