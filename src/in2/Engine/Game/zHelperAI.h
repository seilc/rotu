#ifndef ZHELPERAI_H
#define ZHELPERAI_H

#include "types.h"

class zPlayerInput;

class zHelperAI
{
public:
    void SetPlayerInput(zPlayerInput*);
    bool IsInteractioning() const;
    void Update(F32);
};

#endif
