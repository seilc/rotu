#ifndef ZNPCASSETROBOTTANK_H
#define ZNPCASSETROBOTTANK_H

#include "zNPCAsset.h"

struct zNPCAssetRobotTank : zNPCAsset
{
    enum { VERSION = 1 };

    S32 attackPattern;
};

#endif
