#ifndef ZENT_H
#define ZENT_H

#include "xEnt.h"

struct zReactiveAnimationData;
struct zReactiveGenre;
struct zSimpleMgr;

struct zEnt : xEnt
{
    xAnimTable* atbl;
};

struct zEntAnimData
{
    union
    {
        struct
        {
            zReactiveAnimationData* reactiveAnimationData;
            zReactiveGenre* reactGenre;
            zSimpleMgr* smgrExtra;
        };
        struct
        {
            void* anim;
            F32 animTime;
        };
    };

    void SetAnim(void* ptr)
    {
        anim = ptr;
    }

    void ClearAnim()
    {
        anim = NULL;
    }

    void ClearTime()
    {
        animTime = 0.0f;
    }
};

void zEntInit(zEnt* ent, xEntAsset* asset, U32 type);
void zEntSetup(zEnt* ent);
void zEntSave(zEnt* ent, xSerial* s);
void zEntLoad(zEnt* ent, xSerial* s);
void zEntReset(zEnt* ent);
void zEntEventAllOfType(U32 toEvent, U32 type);
void zEntParseModelInfo(xEnt* ent, U32 assetID);
void zEntAnimEventCore(xModelInstance* model, xAnimTable* atbl, U32 animEvent, const F32* animParam, xEnt*);
void zEntAnimEvent(zEnt* ent, U32 animEvent, const F32* animParam);
xModelInstance* zEntRecurseModelInfo(void* info, xEnt* ent);
void zEntGetShadowParams(xEnt* ent, xVec3* center, xVec3* radius, F32* strength, xEntShadow::radius_enum rtype);
void zEntGetShadowParams(xEnt* ent, xVec3* center, F32* radius, F32* strength, xEntShadow::radius_enum rtype);
void zEntSetOrientation(const xMat4x3& mat, RwMatrix* modelmat, bool use_world_up);

#endif
