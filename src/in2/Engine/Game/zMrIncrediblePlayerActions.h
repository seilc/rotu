#ifndef ZMRINCREDIBLEPLAYERACTIONS_H
#define ZMRINCREDIBLEPLAYERACTIONS_H

#include "zCommonPlayerActions.h"

enum ezMrIPlayerActions
{
    ezMrIPlayerActions_Carry = 0x12
};

class zMrIPlayerCarry : public zCommonPlayerAction
{
public:
    U32 GetAnimCode() { return animCode; }

protected:
    U8 unkC[0xC];
    U32 animCode;
};

#endif
