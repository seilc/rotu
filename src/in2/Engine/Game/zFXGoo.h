#ifndef ZFXGOO_H
#define ZFXGOO_H

#include "types.h"

struct RpAtomic;
struct xModelInstance;
struct xEnt;
struct zFXGooInstance;

void zFXGooEnable(xModelInstance* gooModel, S32 freezeGroup);
void zFXGoo_SceneEnter();
void zFXGoo_SceneReset();
void zFXGoo_SceneExit();
void zFXGooUpdateInstance(zFXGooInstance* goo, F32 dt);
void zFXGooUpdate(F32 dt);
RpAtomic* zFXGooRenderAtomic(RpAtomic* atomic);
S32 zFXGooIs(xEnt* obj, F32& depth, U32 playerCheck);
void zFXGooEventSetWarb(xEnt* ent, const F32* warb);
void zFXGooEventSetFreezeDuration(xEnt* ent, F32 duration);
void zFXGooEventMelt(xEnt* ent);

#endif
