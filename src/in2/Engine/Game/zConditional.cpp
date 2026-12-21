#include "xCommon.h"
#include "zConditional.h"

#include "xEvent.h"
#include "zEvent.h"
#include "zScene.h"
#include "zVar.h"

void zConditionalInit(void* b, void* asset)
{
    zConditionalInit((xBase*)b, (zCondAsset*)asset);
}
void zConditionalInit(xBase* b, zCondAsset* asset)
{
    zConditional* c = (zConditional*)b;

    xBaseInit(b, asset);

    c->eventFunc = zConditionalEventCB;
    c->asset = asset;

    if (c->linkCount)
        c->link = (xLinkAsset*)(c->asset + 1);
    else
        c->link = NULL;

    for (S32 i = 0; i < eVarEntryCount; i++) {
        if (c->asset->expr1 == zVarEntryTable[i].varNameID) {
            c->varEntry = &zVarEntryTable[i];
            break;
        }
    }
}

void zConditionalReset(zConditional* ent)
{
    xBaseReset(ent, ent->asset);
}

void zConditionalSave(zConditional* ent, xSerial* s)
{
    xBaseSave(ent, s);
}

void zConditionalLoad(zConditional* ent, xSerial* s)
{
    xBaseLoad(ent, s);
}

U32 zConditional_GetCount(zConditional* c)
{
    zVarEntry* v = NULL;

    void* context = NULL;

    for (S32 i = 0; i < eVarEntryCount; i++) {
        if (c->asset->expr1 == zVarEntryTable[i].varNameID) {
            v = &zVarEntryTable[i];
            if (i == eVarEntryCounterValue || i == eVarEntryIsEnabled || i == eVarEntryIsVisible ||
                i == eVarEntryIsReferenceNULL) {
                U32 id = c->asset->value_asset;
                if (id) context = zSceneFindObject(id);
            }
        }
    }

    if (!v)
        return 0;

    U32 temp = v->varCB(context);

    if (temp >= 1 && temp <= 20) {
        return eEventCount1 + temp - 1;
    } else if (temp == 0) {
        return eEventCount0;
    } else {
        return 0;
    }
}

U32 zConditional_Evaluate(zConditional* c)
{
    U32 temp;
    void* context = NULL;

    if (!c->varEntry)
        return FALSE;

    if (c->varEntry->entry == eVarEntryCounterValue || c->varEntry->entry == eVarEntryIsEnabled ||
        c->varEntry->entry == eVarEntryIsVisible || c->varEntry->entry == eVarEntryIsReferenceNULL ||
        c->varEntry->entry == eVarEntryIsSceneUnlocked) {
        U32 id = c->asset->value_asset;
        if (id) context = zSceneFindObject(id);
    }

    temp = c->varEntry->varCB(context);
    switch (c->asset->op) {
    case k_ZCONDASSET_OP_EQ:
        if (temp == c->asset->constNum)
            return TRUE;
        else
            return FALSE;

    case k_ZCONDASSET_OP_GT:
        if (temp > c->asset->constNum)
            return TRUE;
        else
            return FALSE;

    case k_ZCONDASSET_OP_LT:
        if (temp < c->asset->constNum)
            return TRUE;
        else
            return FALSE;

    case k_ZCONDASSET_OP_GE:
        if (temp >= c->asset->constNum)
            return TRUE;
        else
            return FALSE;

    case k_ZCONDASSET_OP_LE:
        if (temp <= c->asset->constNum)
            return TRUE;
        else
            return FALSE;

    case k_ZCONDASSET_OP_NE:
        if (temp != c->asset->constNum)
            return TRUE;
        else
            return FALSE;

    default:
        return FALSE;
    }
}

void zConditionalEventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zConditional* t = (zConditional*)to;

    switch (toEvent) {
    case eEventEvaluate:
        if (zConditional_Evaluate(t))
            zEntEvent(t, t, eEventTrue);
        else
            zEntEvent(t, t, eEventFalse);
        break;

    case eEvaluateCounterValue:
    {
        U32 event = zConditional_GetCount(t);
        if (event)
            zEntEvent(t, t, event);
        break;
    }

    case eEventTrue:
    case eEventFalse:
        break;

    case eEventReset:
    case eEventDebugReset:
        zConditionalReset(t);
        break;
    }
}
