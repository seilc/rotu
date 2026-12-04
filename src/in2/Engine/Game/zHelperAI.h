#ifndef ZHELPERAI_H
#define ZHELPERAI_H

#include "types.h"

class zPlayerInput;
struct xEnt;

class zHelperAI
{
public:
    zHelperAI();
    ~zHelperAI();

    void SetPlayerInput(zPlayerInput*);
    bool IsInteractioning() const;
    void Update(F32);
    void InvalidateGuardPosition(xEnt&);

    U8 unk0[0x214];
};

#endif
