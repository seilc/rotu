#include "xCommon.h"
#include "zScript.h"

#include "xEvent.h"
#include "xstransvc.h"
#include "xString.h"
#include "zEvent.h"
#include "zPlayer.h"
#include "zScene.h"

void zScriptInit(void* b, void* tasset)
{
    zScriptInit((xBase*)b, (xScriptAsset*)tasset);
}

void zScriptInit(xBase* b, xScriptAsset* tasset)
{
    xBaseInit(b, tasset);

    zScript* t = (zScript*)b;
    b->eventFunc = zScriptEventCB;
    t->tasset = tasset;

    if (t->linkCount) {
        t->link = (xLinkAsset*)(t->tasset + 1);
        t->link = (xLinkAsset*)((xScriptEventAsset*)t->link + tasset->eventCount);
    } else {
        t->link = NULL;
    }

    zScriptReset(t);
}

void zScriptReset(zScript* t)
{
    xBaseReset(t, t->tasset);

    t->time = 0.0f;
    t->current = (xScriptEventAsset*)(t->tasset + 1);
    t->state = 0;
    t->scaleFactor = t->tasset->scaleFactor;
}

void zScriptSave(zScript* ent, xSerial* s)
{
    xBaseSave(ent, s);
}

void zScriptLoad(zScript* ent, xSerial* s)
{
    xBaseLoad(ent, s);
}

static bool zScriptExecuteEvents(zScript* t, F32 start, F32 end);

void zScriptEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    zScript* t = (zScript*)to;

    switch (toEvent) {
    default:
        break;
    case eEventRun:
        t->state = 1;
        if (t->time == 0.0f) {
            zScriptExecuteEvents(t, 0.0f, 0.000000001f);

            if (t->state == 1) {
                t->time = 0.000000001f;
            }
        }
        break;
    case eEventStop:
        if (t->state == 1 || t->state == 2) {
            t->state = 0;
        }
        break;
    case eEventTimerSet:
        if (toParam) {
            t->time = toParam[0];
            t->current = (xScriptEventAsset*)(t->tasset + 1);
        }
        break;
    case eEventExpired:
        zScriptReset(t);
        xBaseEnable(t);
        if (t->tasset->loop) {
            t->state = 1;
        }
        break;
    case eEventScriptReset:
        zScriptReset(t);
        break;
    case eEventReset:
    case eEventDebugReset:
        zScriptReset(t);
        break;
    case eEventSetScaleFactor:
        if (toParam) {
            t->scaleFactor = toParam[0];
        }
        break;
    case eEventPause:
        if (t->state == 1) {
            t->state = 2;
        }
        break;
    case eEventUnpause:
        if (t->state == 2) {
            t->state = 1;
        }
        break;
    }
}

static bool zScriptExecuteEvents(zScript* t, F32 start, F32 end)
{
    xScriptEventAsset* endEvent = (xScriptEventAsset*)(t->tasset + 1);
    endEvent += t->tasset->eventCount;

    for (; t->current != endEvent; t->current++) {
        if (t->current->time >= start) {
            if (t->current->time < end) {
                if (t->current->paramEvent != eEventScriptNoop && t->current->enabled) {
                    U32 widget;
                    if (t->current->widget == xStrHash("THIS_PLYR")) {
                        widget = gThisPlayer;
                    } else {
                        widget = t->current->widget;
                    }

                    xBase* b = zSceneFindObject(widget);
                    if (b) {
                        xBase* paramWidget = NULL;
                        if (t->current->paramWidget) {
                            paramWidget = zSceneFindObject(t->current->paramWidget);
                            if (!paramWidget) {
                                paramWidget = (xBase*)xSTFindAsset(t->current->paramWidget);
                            }
                        }

                        if (b != t) {
                            zEntEvent(t, b, t->current->paramEvent, t->current->param, paramWidget, t->current->paramWidget);
                        } else {
                            xScriptEventAsset* curr = t->current;
                            t->current++;
                            zEntEvent(t, t, curr->paramEvent, curr->param, paramWidget, curr->paramWidget);
                            return true;
                        }
                    }
                }

                if (t->state == 0) {
                    return true;
                }
            } else {
                return false;
            }
        }
    }

    zEntEvent(t, eEventExpired);
    return true;
}

void zScriptUpdate(xBase* to, xScene* sc, F32 dt)
{
    zScript* t = (zScript*)to;

    if (t->state == 1) {
        if (!zScriptExecuteEvents(t, t->time, t->time + dt)) {
            t->time += dt / t->scaleFactor;
        }
    }
}
