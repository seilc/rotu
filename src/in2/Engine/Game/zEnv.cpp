#include "xCommon.h"
#include "zEnv.h"

#include "xEnt.h"
#include "xEnv.h"
#include "xGroup.h"
#include "xstransvc.h"
#include "xSurface.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zScene.h"
#include "zSurface.h"

xTWEAKABLE bool renderJSPs = true;

void zEnvInit(void* env, void* easset)
{
    zEnvInit((zEnv*)env, (xEnvAsset*)easset);
}

void zEnvInit(zEnv* env, xEnvAsset* easset)
{
    xBaseInit(env, easset);

    env->easset = easset;
    env->eventFunc = zEnvEventCB;

    if (env->linkCount) {
        env->link = (xLinkAsset*)(env->easset + 1);
    }

    globals.sceneCur->zen = env;
    globals.sceneCur->zen = env;

    xEnvLoadJSPList(globals.sceneCur->env, 0);

    S32 mapper_count = xSTAssetCountByType('MAPR');
    for (S32 i = 0; i < mapper_count; i++) {
        U32 size;
        xBase* material_map = (xBase*)xSTFindAssetByType('MAPR', i, &size);

        zSurfaceRegisterMapper(material_map->id);
    }

    xEntGrowGlobalBoundingBox(&easset->minBounds);
    xEntGrowGlobalBoundingBox(&easset->maxBounds);

    if (easset->flags & 0x1) {
        for (S32 i = 0; i < globals.sceneCur->env->geom->jsp_count; i++) {
            xEntGrowGlobalBoundingBox(&globals.sceneCur->env->geom->jsp_bound[i].upper);
            xEntGrowGlobalBoundingBox(&globals.sceneCur->env->geom->jsp_bound[i].lower);
        }
    }
}

void zEnvSetup(zEnv* env)
{
    xBaseSetup(env);

    iEnvLightingBasics(globals.sceneCur->env->geom, env->easset);
}

void zEnvStartingCamera(zEnv* env)
{
}

void zEnvRender(xEnv* env)
{
    if (renderJSPs) {
        RpWorld* world = env->geom->world;

        S32 num = RpWorldGetNumMaterials(world);
        for (S32 i = 0; i < num; i++) {
            const xSurface* sp = zSurfaceGetSurface(i);
            zSurfaceProps* pp = (zSurfaceProps*)sp->moprops;

            if (!pp || !pp->asset) {
                continue;
            }

            if (pp->texanim_flags & SURF_TEXANIM_ON) {
                S32 tdx = 0;
                RpMaterial* mp = RpWorldGetMaterial(world, i);

                if (mp) {
                    xGroup* g = (xGroup*)pp->texanim[tdx].group_ptr;
                    if (g) {
                        U32 texid = xGroupGetItem(g, pp->texanim[tdx].group_idx);
                        RwTexture* texptr = (RwTexture*)xSTFindAsset(texid);
                        if (texptr) {
                            RpMaterialSetTexture(mp, texptr);
                        }
                    }
                }
            }
        }

        xEnvRender(env, false);
    }
}

void zEnvSave(zEnv* ent, xSerial* s)
{
    xBaseSave(ent, s);
}

void zEnvLoad(zEnv* ent, xSerial* s)
{
    xBaseLoad(ent, s);
}

void zEnvReset(zEnv* env)
{
    xBaseReset(env, env->easset);
}

void zEnvEventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventReset:
    case eEventDebugReset:
        zEnvReset((zEnv*)to);
        break;

    case eEventSceneBegin:
        xEnvResetJSPVisibilities(globals.sceneCur->env);
        break;

    case eEventOn:
        iEnvJSPOn(globals.sceneCur->env->geom, (xJSPHeader*)toParamWidget);
        break;

    case eEventOff:
        iEnvJSPOff(globals.sceneCur->env->geom, (xJSPHeader*)toParamWidget);
        break;

    case eEventJSPVisibilityIncrement:
        iEnvJSPVisibilityInc(globals.sceneCur->env->geom, (xJSPHeader*)toParamWidget);
        break;

    case eEventJSPVisibilityDecrement:
        iEnvJSPVisibilityDec(globals.sceneCur->env->geom, (xJSPHeader*)toParamWidget);
        break;

    case eEventSetLightKit:
        gCurXEnv->lightKit = (xLightKit*)toParamWidget;
        break;
    }
}
