#ifndef ZNPCASSETGROUNDSHOOTER_H
#define ZNPCASSETGROUNDSHOOTER_H

#include "zNPCAsset.h"

struct zNPCAssetGroundShooter : zNPCAsset
{
    enum { VERSION = 1 };

    U8 firingPattern;
};

#endif
