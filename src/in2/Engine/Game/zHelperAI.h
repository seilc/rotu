#ifndef ZHELPERAI_H
#define ZHELPERAI_H

#include "types.h"

class zPlayerInput;
struct xEnt;

class zHelperAIState
{
public:
    enum eHelperAIState
    {
        eHelperAIState_LooseFollow,
        eHelperAIState_CloseFollow,
        eHelperAIState_Guard
    };
};

class zHelperAI
{
public:
    zHelperAI();
    ~zHelperAI();

    void SetPlayerInput(zPlayerInput*);
    bool IsInteractioning() const;
    void Update(F32);
    void InvalidateGuardPosition(xEnt&);
    void EnableAttackState(bool enable);

    zHelperAIState::eHelperAIState GetCurrentState() const { return currentState; }

    U8 unk0[0x17C];
    zHelperAIState::eHelperAIState currentState;
    U8 unk180[0x94];
};

#endif
