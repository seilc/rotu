#include "xCommon.h"
#include "zPlayerAction.h"

#include "zCommonPlayer.h"

#include <string.h>

xAnimState* zPlayerAction::NewState(xAnimTable* table, const char* name, U32 flags, U32 userFlags, F32 speed, F32* boneBlend, F32* timeSnap, F32 fadeRecip, U16* fadeOffset, xAnimBeforeEnterCallback beforeEnter, xAnimStateCallback stateCallback, xAnimBeforeAnimMatricesCallback beforeAnimMatrices)
{
    return xAnimTableNewState(table, name, flags, userFlags, speed, boneBlend, timeSnap, fadeRecip, fadeOffset, this, beforeEnter, stateCallback, beforeAnimMatrices);
}

void zPlayerAction::NewStateMany(xAnimTable* table, const char* name, S32 howMany, U32 flags, U32 userFlags, F32 speed, F32* boneBlend, F32* timeSnap, F32 fadeRecip, U16* fadeOffset, xAnimBeforeEnterCallback beforeEnter, xAnimStateCallback stateCallback, xAnimBeforeAnimMatricesCallback beforeAnimMatrices)
{
    xAnimTableNewStateMany(table, name, howMany, flags, userFlags, speed, boneBlend, timeSnap,
                           fadeRecip, fadeOffset, this, beforeEnter, stateCallback, beforeAnimMatrices);
}

void zPlayerAction::AddActionTransition(xAnimTable* table, const char* source, const char* dest, xAnimTransitionCallback condition, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    xAnimTableNewTransition(table, source, dest, condition, ActionChange, flags, userFlags, 0.0f,
                            0.0f, priority, 0, blend);
}

U32 zPlayerAction::ActionChange(xAnimTransition* tran, xAnimSingle*, void*)
{
    zPlayerAction* nextAction = (zPlayerAction*)tran->Dest->CallbackData;
    nextAction->manager->SetCurrentAction(nextAction);
    return 0;
}

void zPlayerAction::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    player->DefaultMove(s, dt, frame);
}

void zPlayerAction::BeginUpdate(F32 dt)
{
    player->DefaultBeginUpdate(dt);
}

void zPlayerAction::Update(F32 dt)
{
    player->DefaultUpdate(dt, false);
}

void zPlayerAction::EndUpdate(F32 dt)
{
    player->DefaultEndUpdate(dt);
}

bool zPlayerAction::CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos)
{
    return player->DefaultCollisionResponse(currentDir, sceneCollide, responseDpos);
}

void zPlayerActionManager::SetCurrentAction(zPlayerAction* newCurrentAction)
{
    zPlayerAction* prevAction = currentAction;
    if (currentAction) {
        currentAction->End();
    }
    currentAction = newCurrentAction;
    currentAction->Begin();
}

U32 zPlayerActionManager::GetCurrentActionID() const
{
    return currentAction->GetID();
}

void zPlayerActionManager::Init(U32 actionCount)
{
    listSize = actionCount;
    U32 listMemSize = listSize * sizeof(zPlayerAction*);
    actionList = (zPlayerAction**)xMEMALLOC(listMemSize, 0);
    memset(actionList, 0, listMemSize);
    currentAction = NULL;
}

void zPlayerActionManager::Add(zCommonPlayer* player, zPlayerAction* action)
{
    action->player = player;
    action->manager = this;
    actionList[action->GetID()] = action;
}

void zPlayerActionManager::Setup()
{
    currentAction = NULL;
    for (U32 i = 0; i < listSize; i++) {
        actionList[i]->Setup();
    }
}
void zPlayerActionManager::Reset()
{
    if (currentAction) {
        currentAction->End();
        currentAction = NULL;
    }

    for (U32 i = 0; i < listSize; i++) {
        actionList[i]->Reset();
    }
}
void zPlayerActionManager::BeginUpdate(F32 dt)
{
    for (U32 i = 0; i < listSize; i++) {
        actionList[i]->Timestep(dt);
    }

    currentAction->BeginUpdate(dt);
}
void zPlayerActionManager::Update(F32 dt)
{
    currentAction->Update(dt);
}
void zPlayerActionManager::EndUpdate(F32 dt)
{
    currentAction->EndUpdate(dt);
}

void zPlayerActionManager::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    currentAction->Move(s, dt, frame);
}

void zPlayerActionManager::PostControlUpdate(F32 dt)
{
    for (U32 i = 0; i < listSize; i++) {
        actionList[i]->PostControlUpdate(dt);
    }
}

bool zPlayerActionManager::CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos)
{
    return currentAction->CollisionResponse(currentDir, sceneCollide, responseDpos);
}
void zPlayerActionManager::AddStates(xAnimTable* table)
{
    for (U32 i = 0; i < listSize; i++) {
        actionList[i]->AddStates(table);
    }
}
void zPlayerActionManager::AddTransitions(xAnimTable* table)
{
    for (U32 i = 0; i < listSize; i++) {
        actionList[i]->AddInternalTransitions(table);
        actionList[i]->AddActionTransitions(table);
    }
}

void zPlayerActionManager::AddStandardTransitionsTo(U32 actionID, xAnimTable* table, const char* fromStates)
{
    actionList[actionID]->AddStandardTransitionsFrom(table, fromStates);
}

void zPlayerActionManager::AddTransitionsTo(U32 actionID, xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    actionList[actionID]->AddTransitionsFrom(table, fromStates, priority, blend, flags, userFlags);
}

zPlayerAction* zPlayerActionManager::GetAction(U32 actionID)
{
    return actionList[actionID];
}

zPlayerAction* zPlayerActionManager::GetAction(U32 actionID) const
{
    return actionList[actionID];
}
