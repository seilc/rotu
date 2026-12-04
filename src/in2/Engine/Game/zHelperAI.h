#ifndef ZHELPERAI_H
#define ZHELPERAI_H

#include "types.h"

class zPlayerInput;
struct xEnt;
struct zPlayer;
struct zScene;

class zHelperAIState
{
public:
    enum eHelperAIState
    {
        eHelperAIState_Follow,
        eHelperAIState_CloseFollow,
        eHelperAIState_Guard
    };
};

class zHelperAI
{
public:
    zHelperAI();
    ~zHelperAI();

    void SceneEnter(zScene* scene);
    void SceneExit(zScene* scene);
    void Reset();
    void SetPlayer(zPlayer* player);
    void SetPlayerInput(zPlayerInput*);
    void WalkOnScreen(zPlayerInput* input);
    bool IsInteractioning() const;
    void Update(F32);
    void InvalidateGuardPosition(xEnt&);
    void SwitchNavMesh(F32);
    void Portaling(U32);
    void EnableAttackState(bool enable);
    bool IsOkToGuard();
    void SetCurrentState(zHelperAIState::eHelperAIState state);

    zHelperAIState::eHelperAIState GetCurrentState() const { return currentState; }

    U8 unk0[0x17C];
    zHelperAIState::eHelperAIState currentState;
    U8 unk180[0x90];
};

#endif
