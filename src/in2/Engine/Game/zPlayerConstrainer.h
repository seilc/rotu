#ifndef ZPLAYERCONSTRAINER_H
#define ZPLAYERCONSTRAINER_H

#include "types.h"

class zPlayerConstrainer
{
    static F32 sNearWall;
    static F32 sFarWall;

public:
    static void SetConstraints(F32 nearWall, F32 farWall);
    static void GetDefaults(F32& nearWall, F32& farWall);
    static F32 GetFarWall() { return sFarWall; }
    static F32 GetNearWall() { return sNearWall; }
};

#endif
