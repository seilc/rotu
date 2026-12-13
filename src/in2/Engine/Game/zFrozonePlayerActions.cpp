#include "xCommon.h"
#include "zFrozonePlayerActions.h"

#include "xCam.h"
#include "xClumpColl.h"
#include "xCollideSweptSphere.h"
#include "xGrid.h"
#include "xScrFx.h"
#include "xutil.h"
#include "zCombat.h"
#include "zDestructible.h"
#include "zEntTrigger.h"
#include "zFreezableObject.h"
#include "zFrostEffect.h"
#include "zFrozoneBlast.h"
#include "zFrozoneIce.h"
#include "zFXFrozoneSkis.h"
#include "zFXScreenDecal.h"
#include "zFXShockwave.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zNPCCommon.h"
#include "zNPCMgr.h"
#include "zNPCProjectileGrub.h"
#include "zNPCProjectileTrackingGrub.h"
#include "zOneLinerSystem.h"
#include "zParSysSnowsplosion.h"
#include "zRubbleGenerator.h"
#include "zScene.h"
#include "zUICustomHUD.h"

#define MAX_FREEZE_RESULTS 32 // GUESSED NAME

namespace
{

xTWEAKABLE F32 FREEZE_RAY_CONE_ANGLES[3] = { DEG2RAD(10.0f), DEG2RAD(12.5f), DEG2RAD(15.0f) };
xTWEAKABLE xVec3 FREEZE_RAY_OFFSET = { 0.0f, 0.0f, 0.0f };
xTWEAKABLE S16 szFrozoneHitPoints_Punch1[3] = { 3, 4, 6 };
xTWEAKABLE S16 szFrozoneHitPoints_Punch2[3] = { 5, 7, 10 };
xTWEAKABLE S16 szFrozoneHitPoints_Punch3[3] = { 8, 12, 16 };
xTWEAKABLE S16 szFrozoneHitPoints_Punch4[3] = { 15, 22, 30 };
xTWEAKABLE S16 szFrozoneHitPoints_IceGlide[3] = { 15, 22, 30 };
xTWEAKABLE F32 zFrozoneFreezeRayUpgradeMultipliers[3] = { 1.0f, 1.5f, 2.0f };

template <class T>
struct Results
{
    struct Result
    {
        // GUESSED NAMES
        T* object;
        F32 dist;
    };

    void Freeze(S32 closest, const xCone& cone);

    // GUESSED NAMES
    Result results[MAX_FREEZE_RESULTS];
    S32 count;
};

template <class T>
struct ResultComparer
{
    S32 operator()(const void* a, const void* b) const
    {
        const Results<T>::Result* ra = (const Results<T>::Result*)a;
        const Results<T>::Result* rb = (const Results<T>::Result*)b;
        if (ra->dist > rb->dist) {
            return 1;
        }
        if (ra->dist == rb->dist) {
            return 0;
        }
        return -1;
    }
};

template <class T>
struct FindFreezeEnt
{
    FindFreezeEnt(Results<T>& results, const xCone& cone) : cone(&cone), results(&results)
    {
        results.count = 0;
    }

    bool operator()(xEnt& ent);

    // GUESSED NAMES
    const xCone* cone;
    Results<T>* results;
};

xVec3 GetRayDir(const zNPC::zNPCCommon* npc, const xVec3& origin)
{
    xVec3 dir;
    dir.Sub(npc->bound.sph.center, origin);
    return dir;
}

xVec3 GetRayDir(const zNPCProjectile* projectile, const xVec3& origin)
{
    xVec3 dir;
    dir.Sub(projectile->GetPosition(), origin);
    return dir;
}

xVec3 GetRayDir(const zFreezableObject* object, const xVec3& origin)
{
    xVec3 dir = { object->frame->mat.pos.x - origin.x, 0.0f, object->frame->mat.pos.z - origin.z };
    dir.Scale(MIN(0.0f, dir.length() - 1.25f));
    return dir;
}

void FreezeObject(zNPC::zNPCCommon* npc)
{
    zCommonPlayer* frozone = (zCommonPlayer*)CURPLAYERS.GetFrozone();
    F32 multiplier = zFrozoneFreezeRayUpgradeMultipliers[frozone->GetUpgradeLevel(ezCommonPlayerUpgradeType_Distance)];
    if (npc->Freeze(globals.update_dt * multiplier)) {
        zOneLinerSystemPlay(frozone, zOLT_FreezeEnemy);
        frozone->playStats.rangeDamage++;
    }
}

void FreezeObject(zFreezableObject* object)
{
    object->Freezing();
}

void FreezeObject(zNPCProjectile* projectile)
{
    projectile->Freeze();
    ((zCommonPlayer*)CURPLAYERS.GetFrozone())->playStats.rangeDamage++;
}

template <class T>
bool LOS(const T* object, const xVec3& origin)
{
    xRay3 ray;
    ray.origin = origin;
    ray.min_t = 0.0f;
    ray.flags = XRAY3_USE_MAX;
    ray.dir = GetRayDir(object, ray.origin);

    F32 len2 = ray.dir.length2();
    if (xfeq0(len2)) {
        return true;
    }

    ray.max_t = xsqrt(len2);
    ray.dir.Scale(1.0f / ray.max_t);

    xCollis coll;
    coll.flags = k_HIT_IGNORE_INVISIBLE;
    coll.dist = HUGE;
    coll.optr = NULL;
    coll.mptr = NULL;
    xRayHitsSceneFlags(globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    return !(coll.flags & k_HIT_IT) || coll.optr == object;
}

template <class T>
S32 FindClosestLOS(const Results<T>& results, const xVec3& origin)
{
    for (S32 i = 0; i < results.count; i++) {
        if (LOS(results.results[i].object, origin)) {
            return i;
        }
    }
    return results.count;
}

template <class T>
void Results<T>::Freeze(S32 closest, const xCone& cone)
{
    if (closest < count && results[closest].dist <= cone.height) {
        FreezeObject(results[closest].object);
        for (S32 i = closest + 1; i < count; i++) {
            if (results[i].dist > cone.height) {
                break;
            }
            if (LOS(results[i].object, cone.start)) {
                FreezeObject(results[i].object);
            }
        }
    }
}

template <class T>
bool FreezeObjectCollision(const xCone& cone, Results<T>& results, xGrid& grid)
{
    xBound bound;
    xBoundFromSphere(bound, cone.start, cone.height / icos(cone.angle));
    FindFreezeEnt<T> cb(results, cone);
    xGridCheckBound(grid, bound, bound.qcd, cb);
    if (results.count > 0) {
        ResultComparer<T> comparer;
        quicksort(results.results, results.count, sizeof(Results<T>::Result), comparer);
        return true;
    }
    return false;
}

template <>
bool FindFreezeEnt<zNPC::zNPCCommon>::operator()(xEnt& ent)
{
    if (results->count >= MAX_FREEZE_RESULTS) {
        return false;
    }

    zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)&ent;
    if (npc->GetNPCType() == eNPCType_Rat || npc->GetNPCType() == eNPCType_Chicken) {
        return true;
    }

    xSphere sphere;
    xBoundGetSphere(sphere, ent.bound);
    if (npc->IsShielding()) {
        sphere.r = MAX(sphere.r, npc->GetShieldScale());
    }

    F32 dist;
    if (cone->Inside(sphere, &dist)) {
        results->results[results->count].object = npc;
        results->results[results->count].dist = dist;
        if (npc->IsShielding()) {
            results->results[results->count].dist -= npc->GetShieldScale();
        }
        results->count++;
    }
    return true;
}

template <>
bool FindFreezeEnt<zFreezableObject>::operator()(xEnt& ent)
{
    if (results->count >= MAX_FREEZE_RESULTS) {
        return false;
    }

    if (ent.baseType != eBaseTypeFreezableObject) {
        return true;
    }

    if (!(ent.flags & k_XENT_IS_VISIBLE)) {
        return true;
    }

    xVec3 dir;
    dir.Sub(ent.frame->mat.pos, cone->start);
    F32 along = dir.dot(cone->dir);

    xVec3 flat = { dir.x, 0.0f, dir.z };
    flat.normalize();
    F32 cosAngle = flat.dot(cone->dir);
    F32 sinAngle = xsqrt(CLAMP(1.0f - xsqr(cosAngle), 0.0f, 1.0f));

    if (along > 1.25f + cone->height || along < 0.0f) {
        return true;
    }

    F32 coneRadius = along * itan(cone->angle);
    F32 flatDist = xsqrt(xsqr(dir.x) + xsqr(dir.z));
    F32 perpDist = flatDist * sinAngle;

    if (perpDist > 1.25f + coneRadius) {
        return true;
    }

    F32 inside = MAX(0.0f, perpDist - 1.25f);
    F32 halfHeight = xsqrt(xsqr(coneRadius) - xsqr(inside));
    F32 top = 4.0f + dir.y;
    if ((top > halfHeight && dir.y > halfHeight) || (top < -halfHeight && dir.y < -halfHeight)) {
        return true;
    }

    results->results[results->count].object = (zFreezableObject*)&ent;
    results->results[results->count].dist = along;
    results->count++;
    return true;
}

template <class T>
inline T* PushTempArray(S32 count)
{
    return (T*)xMEMPUSHTEMP(count * sizeof(T));
}

typedef Results<zNPCProjectile> ProjectileResults; // GUESSED NAME

bool FreezeGrubCollision(const xCone& cone, ProjectileResults& results)
{
    zNPCProjectileSystem<zNPCProjectileGrub, 40>* grubs = zNPCProjectileBase<zNPCProjectileGrub, eProjectileGrub, 40>::GetSystem();
    zNPCProjectileSystem<zNPCProjectileTrackingGrub, 40>* trackingGrubs = zNPCProjectileBase<zNPCProjectileTrackingGrub, eProjectileTrackingGrub, 40>::GetSystem();

    results.count = 0;
    S32 total = grubs->GetActiveCount() + trackingGrubs->GetActiveCount();
    if (total <= 0) {
        return false;
    }

    zNPCProjectile** projectiles = PushTempArray<zNPCProjectile*>(total);
    if (!projectiles) {
        return false;
    }

    S32 count = 0;
    for (S32 i = 0; i < grubs->GetActiveCount(); i++) {
        projectiles[count++] = grubs->Get(i);
    }
    for (S32 i = 0; i < trackingGrubs->GetActiveCount(); i++) {
        projectiles[count++] = trackingGrubs->Get(i);
    }

    for (S32 i = 0; i < total; i++) {
        if (results.count >= MAX_FREEZE_RESULTS) {
            break;
        }

        xVec3 dir;
        xVec3 pos = projectiles[i]->GetPosition();

        dir.Sub(pos, cone.start);
        dir.AddScale(cone.dir, 0.3f);
        F32 dist = dir.dot(cone.dir);
        F32 len2 = dir.length2();

        if (xfeq0(len2) || (xfeq0(dir.x) && xfeq0(dir.z))) {
            results.results[results.count].object = projectiles[i];
            results.results[results.count].dist = 0.0f;
            results.count++;
            continue;
        }

        if (dist < 0.75f && dist > 0.0f) {
            xVec3 flat = dir;
            flat.y = 0.0f;
            flat.normalize();
            F32 len = xsqrt(len2);
            F32 cosAngle = flat.dot(cone.dir) / len;
            if (cosAngle >= icos(DEG2RAD(10.0f) + cone.angle) && xabs(dir.y) <= dist * itan(DEG2RAD(60.0f))) {
                results.results[results.count].object = projectiles[i];
                results.results[results.count].dist = dist;
                results.count++;
                continue;
            }
        }

        if (cone.Inside(pos, projectiles[i]->GetRadius(), &dist)) {
            results.results[results.count].object = projectiles[i];
            results.results[results.count].dist = dist;
            results.count++;
        }
    }

    xMEMPOPTEMP(projectiles);

    if (results.count > 0) {
        ResultComparer<zNPCProjectile> comparer;
        quicksort(results.results, results.count, sizeof(ProjectileResults::Result), comparer);
        return true;
    }
    return false;
}

bool PlayerCollision(zPlayer* player, xRay3& ray)
{
    const xSphere* spheres[zPlayer::MAX_EXTRA_SPHERES];
    S32 count = player->GetCollisionSpheres(spheres);
    bool hit = false;
    for (S32 i = 0; i < count; i++) {
        xIsect isect = {};
        iSphereIsectRay(spheres[i], &ray, &isect);
        if (isect.penned <= 0.0f) {
            hit = true;
            ray.max_t = isect.dist;
        }
    }
    return hit;
}

} // namespace

F32 zFrozonePlayerFreeze::GetFreezeRayRange() const
{
    return 10.0f;
}

void zFrozonePlayerFreeze::Reset()
{
    freezing = false;
    waitForRelease = false;
    rotateDir = ROTATE_NONE;
    streamID = 0;
}

void zFrozonePlayerFreeze::Begin()
{
    player->playStats.rangeDamage++;
    player->SetSpeed(0);
    stopped = false;
    if (xEntGetAnimFlags(player)) {
        StartFreezeAttackCB(NULL, NULL);
    }
}

void zFrozonePlayerFreeze::AddStates(xAnimTable* table)
{
    NewState(table, "FreezeBegin01", AnimState_EndTransition, 0);
    NewState(table, "FreezeLand01", AnimState_EndTransition, 0);
    NewState(table, "FreezeRotateNone01", AnimState_EndLoop, 0x100000);
    NewState(table, "FreezeRotateRight01", AnimState_EndLoop, 0x40000);
    NewState(table, "FreezeRotateLeft01", AnimState_EndLoop, 0x80000);
    NewState(table, "FreezeEnd01", AnimState_EndTransition, 0);
}

void zFrozonePlayerFreeze::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "FreezeBegin01 FreezeLand01", "FreezeRotateRight01", anRotateRightCheck, anStartFreezeAttackCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1001, 0, 0.15f);
    xAnimTableNewTransition(table, "FreezeBegin01 FreezeLand01", "FreezeRotateLeft01", anRotateLeftCheck, anStartFreezeAttackCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1001, 0, 0.15f);
    xAnimTableNewTransition(table, "FreezeBegin01 FreezeLand01", "FreezeRotateNone01", NULL, anStartFreezeAttackCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "FreezeRotate*", "FreezeRotateRight01", anRotateRightCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "FreezeRotate*", "FreezeRotateLeft01", anRotateLeftCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "FreezeRotate*", "FreezeRotateNone01", anRotateNoneCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Freeze*", "FreezeEnd01", anButtonOffCheck, anStopFreezeAttackCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zFrozonePlayerFreeze::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "Freeze*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "Freeze*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, "Freeze*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, "Freeze*");
    zFrozonePlayerIdle::AddTransitionsTo(manager, table, "FreezeEnd01");
    zCommonPlayerActionsNormalTransitions(manager, table, "FreezeEnd01", 1000, 0.15f);
}

void zFrozonePlayerFreeze::AddLandingTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "FreezeLand01", anStartLandCheck, 1100, 0.15f, 0, 0);
}

void zFrozonePlayerFreeze::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "FreezeRotateNone01", anRotateNoneStartCheck, priority + 2, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "FreezeRotateRight01", anRotateRightStartCheck, priority + 1, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "FreezeRotateRight01", anRotateLeftStartCheck, priority + 1, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "FreezeBegin01", anStartCheck, priority, blend, flags, userFlags);
}

void zFrozonePlayerFreeze::AddPunchTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "FreezeRotateNone01", anPunchInterruptRotateNoneStartCheck, 1002, 0.15f, 0, 0);
    AddActionTransition(table, fromStates, "FreezeRotateRight01", anPunchInterruptRotateRightStartCheck, 1001, 0.15f, 0, 0);
    AddActionTransition(table, fromStates, "FreezeRotateRight01", anPunchInterruptRotateLeftStartCheck, 1001, 0.15f, 0, 0);
    AddActionTransition(table, fromStates, "FreezeBegin01", anPunchInterruptStartCheck, 1000, 0.15f, 0, 0);
}

U32 zFrozonePlayerFreeze::RotateRightCheck(xAnimTransition*, xAnimSingle*)
{
    return rotateDir == ROTATE_RIGHT;
}

U32 zFrozonePlayerFreeze::RotateLeftCheck(xAnimTransition*, xAnimSingle*)
{
    return rotateDir == ROTATE_LEFT;
}

U32 zFrozonePlayerFreeze::RotateNoneCheck(xAnimTransition*, xAnimSingle*)
{
    return rotateDir == ROTATE_NONE;
}

U32 zFrozonePlayerFreeze::StartCheck(xAnimTransition*, xAnimSingle*)
{
    if (waitForRelease) {
        return player->GetPlayerInput().on.contextMove && buttonReleased;
    }
    return player->GetPlayerInput().on.contextMove;
}

U32 zFrozonePlayerFreeze::RotateLeftStartCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return upgradeLevel != ezCommonPlayerUpgradeLevel_Normal && StartCheck(tran, anim) && rotateDir == ROTATE_LEFT;
}

U32 zFrozonePlayerFreeze::RotateRightStartCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return upgradeLevel != ezCommonPlayerUpgradeLevel_Normal && StartCheck(tran, anim) && rotateDir == ROTATE_RIGHT;
}

U32 zFrozonePlayerFreeze::RotateNoneStartCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (upgradeLevel != ezCommonPlayerUpgradeLevel_Normal && StartCheck(tran, anim)) {
        F32 turn = GetTurnValue();
        if (turn > 0.0f) {
            rotateDir = ROTATE_LEFT;
            return FALSE;
        } else if (turn < 0.0f) {
            rotateDir = ROTATE_RIGHT;
            return FALSE;
        } else {
            rotateDir = ROTATE_NONE;
            return TRUE;
        }
    }
    return FALSE;
}

U32 zFrozonePlayerFreeze::StartLandCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return StartCheck(tran, anim) && LandCheck(tran, anim) && upgradeLevel == ezCommonPlayerUpgradeLevel_Normal;
}

U32 zFrozonePlayerFreeze::ButtonOffCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->GetPlayerInput().on.contextMove;
}

U32 zFrozonePlayerFreeze::StartFreezeAttackCB(xAnimTransition*, xAnimSingle*)
{
    freezing = true;
    streamID = zFrozoneBlast::ActivateStream(NULL);
    return 0;
}

U32 zFrozonePlayerFreeze::StopFreezeAttackCB(xAnimTransition*, xAnimSingle*)
{
    freezing = false;
    stopped = true;
    if (streamID) {
        zFrozoneBlast::StopStream(streamID);
        streamID = 0;
    }
    return 0;
}

void zFrozonePlayerFreeze::EndUpdate(F32 dt)
{
    player->DefaultEndUpdate(dt);
    if (freezing) {
        FreezeRayCollision(dt);
    }
}

void zFrozonePlayerFreeze::GetFreezeRayOrigin(xVec3& origin)
{
    player->GetBonePos(&origin, 26, &FREEZE_RAY_OFFSET, (xMat4x3*)player->model->Mat);
}

void zFrozonePlayerFreeze::FrozenObjectFountainCollision(const xRay3& ray)
{
    zScene* scene = globals.sceneCur;
    if (numActiveGenerators > 0) {
        zRubbleGenerator* current = (zRubbleGenerator*)scene->baseList[eBaseTypeRubbleGenerator];
        zRubbleGenerator* last = current + scene->baseCount[eBaseTypeRubbleGenerator];
        while (current < last) {
            if (current->IsFrozenObjectFountain()) {
                for (U32 i = 0; i < current->GetSpawnToCount(); i++) {
                    xVec3 dir = current->GetPosition(i);
                    dir.Sub(ray.origin);
                    F32 along = dir.dot(ray.dir);
                    if (along >= 0.0f && along <= ray.max_t) {
                        dir.AddScale(ray.dir, -along);
                        if (dir.length2() <= xsqr(1.5f)) {
                            current->SetHitByFreezeRay();
                        }
                    }
                }
            }
            current++;
        }
    }
}

void zFrozonePlayerFreeze::FreezeRayCollision(F32 dt)
{
    xRay3 ray;
    GetFreezeRayOrigin(ray.origin);

    xSphere sphere;
    sphere.center = ray.origin;
    sphere.r = 0.38f;

    xCollis sphereColl;
    sphereColl.flags = k_HIT_CALC_DIST | k_HIT_CALC_DEPEN;
    sphereColl.dist = HUGE;
    sphereColl.optr = NULL;
    sphereColl.mptr = NULL;
    xSphereHitsScene(globals.sceneCur, &sphere, &sphereColl, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    if (sphereColl.flags & k_HIT_IT) {
        sphereColl.depen.normalize();
        ray.origin.AddScale(player->frame->mat.at, -0.38f);
    }

    ray.dir = player->frame->mat.at;
    ray.min_t = 0.0f;
    ray.max_t = GetFreezeRayRange();
    ray.flags = XRAY3_USE_MAX;

    xCollis coll;
    coll.flags = k_HIT_IGNORE_INVISIBLE | k_HIT_CALC_NORM;
    coll.dist = HUGE;
    coll.optr = NULL;
    coll.mptr = NULL;
    coll.norm = xVec3::m_Null;

    U32 filter = xClumpColl_SetFilterFlags(0, 0xC, 0xC);
    xRayHitsSceneFlags(globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    bool hitScene = coll.flags & k_HIT_IT;

    xCone cone;
    cone.start = ray.origin;
    cone.dir = ray.dir;
    cone.angle = FREEZE_RAY_CONE_ANGLES[upgradeLevel];
    if (hitScene) {
        ray.max_t = cone.height = coll.dist;
    } else {
        cone.height = GetFreezeRayRange();
    }

    bool hitPlayer = PlayerCollision(player->GetOtherPlayer(), ray);
    if (hitPlayer) {
        cone.height = ray.max_t;
    }

    FrozenObjectFountainCollision(ray);

    bool hitObject = false;

    Results<zNPC::zNPCCommon> npcs;
    S32 closestNPC = MAX_FREEZE_RESULTS;
    if (FreezeObjectCollision(cone, npcs, npcs_grid)) {
        closestNPC = FindClosestLOS(npcs, cone.start);
        if (closestNPC < npcs.count) {
            hitObject = true;
            cone.height = ray.max_t = 0.5f + npcs.results[closestNPC].dist;
        }
    }

    Results<zFreezableObject> objects;
    S32 closestObject = MAX_FREEZE_RESULTS;
    if (FreezeObjectCollision(cone, objects, colls_grid)) {
        closestObject = FindClosestLOS(objects, cone.start);
        if (closestObject < objects.count) {
            hitObject = true;
            cone.height = ray.max_t = 0.5f + objects.results[closestObject].dist;
        }
    }

    ProjectileResults grubs;
    S32 closestGrub = MAX_FREEZE_RESULTS;
    if (FreezeGrubCollision(cone, grubs)) {
        closestGrub = FindClosestLOS(grubs, cone.start);
        if (closestGrub < grubs.count) {
            hitObject = true;
            cone.height = ray.max_t = 0.5f + grubs.results[closestGrub].dist;
        }
    }

    npcs.Freeze(closestNPC, cone);
    objects.Freeze(closestObject, cone);
    grubs.Freeze(closestGrub, cone);

    xClumpColl_RestoreFilterFlags(filter);

    if (!hitObject && !hitPlayer && hitScene) {
        ray.max_t = coll.dist;
        F32 emitRate = 0.3f;
        if (xEntGetAnimFlags(player) & 0xC0000) {
            emitRate = 0.035f * player->model->Anim->Single->CurrentSpeed;
        }
        zFrostEffect::ApplyFrost(ray, emitRate, 0.0f);
    }

    bool splash = hitObject || hitScene || hitPlayer;
    if (splash) {
        xVec3 pos;
        pos.AddScale(ray.origin, ray.dir, ray.max_t);
        zFrozoneBlast::CollisionSplash(&pos, &coll.norm, dt);
    }

    zFrozoneBlast::UpdateStream(streamID, &ray, splash);
}

F32 zFrozonePlayerFreeze::GetTurnValue()
{
    F32 x = player->GetPlayerInput().stick1.x, y = player->GetPlayerInput().stick1.y;
    F32 angle = player->GetAngleCameraSpace(xatan2(x, y));
    F32 mag = MAX(xabs(x), xabs(y));
    F32 diff = xClampAnglePI_PI(angle - xatan2(player->frame->mat.at.x, player->frame->mat.at.z));
    if (mag > 0.0f && (diff < -5.0f * M_PI / 180.0f || diff > 5.0f * M_PI / 180.0f)) {
        return mag * CLAMP(diff / M_PI_2, -1.0f, 1.0f);
    }
    return 0.0f;
}

void zFrozonePlayerFreeze::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    if (stopped) {
        player->DefaultMove(s, dt, frame);
        return;
    }

    xAnimSingle* single = player->model->Anim->Single;
    F32 turn = GetTurnValue();
    if (turn > 0.0f) {
        rotateDir = ROTATE_LEFT;
        if (xEntGetAnimFlags(player) & 0x80000) {
            single->CurrentSpeed = turn;
        }
    } else if (turn < 0.0f) {
        rotateDir = ROTATE_RIGHT;
        if (xEntGetAnimFlags(player) & 0x40000) {
            single->CurrentSpeed = -turn;
        }
    } else {
        rotateDir = ROTATE_NONE;
        single->CurrentSpeed = 1.0f;
    }
    player->HandleMovement(s, dt, frame);
}

void zFrozonePlayerFreeze::Timestep(F32)
{
    if (waitForRelease && player->GetPlayerInput().released.contextMove) {
        buttonReleased = true;
        waitForRelease = false;
    }
}

void zFrozonePlayerFreeze::End()
{
    freezing = false;
    if (streamID) {
        zFrozoneBlast::StopStream(streamID);
        streamID = 0;
    }
}

void zFrozonePlayerFreeze::SetUpgradeLevel(zCombatAttack*, zCommonPlayerUpgradeLevel level)
{
    upgradeLevel = level;
    zFrozoneBlast::SetPowerupLevel(level);
    zFreezableObject::SetFreezeLevel(level);
}

namespace
{

xTWEAKABLE zFrozoneIceConfig glideConfig = { 2.5f, 0.8f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f, 0.2f, MeltType_INSTANT };

void GlideHitCB(xEnt* hitter, const zCombatAttack* attack, xEnt* hittee, const xVec3*, const xVec3*)
{
    if (hittee && hittee->baseType == eBaseTypeNPC) {
        ((zFrozonePlayerIceGlide*)((zCommonPlayer*)hitter)->actionManager.GetAction(ezFrozonePlayerActions_IceGlide))->ReactToNPCHit(
            (zNPC::zNPCCommon*)hittee, attack);
    }
}

} // namespace

void zFrozonePlayerIceGlide::Reset()
{
    glideLocked = false;
    falling = false;
    trigger = NULL;
}

void zFrozonePlayerIceGlide::Begin()
{
    if (player->GetPlayerInput().on.contextMove) {
        ((zFrozonePlayerFreeze*)manager->GetAction(ezFrozonePlayerActions_Freeze))->IceGlided();
    }

    actionButton = player->GetPlayerInput().pressed.actionMove;
    glideTime = 0.0f;
    buttonReleased = false;
    stop = false;
    blasted = false;
    player->SetJump(NULL);
    if (player->Get_humanPlayer()) {
        player->Set_navMeshCollision(false);
    }
    player->Set_gravityDisabled();
    zFrozoneIceSetConfig(&glideConfig);
    zFrozoneIceBridgeStart(true);

    xVec3 velocity;
    xVec3Sub(velocity, player->frame->mat.pos, player->frame->oldmat.pos);
    velocity.y = 0.0f;
    speed = velocity.length() / player->GetLastDT();
    verticalSpeed = 0.0f;
    F32 speedLeft = 10.0f - speed;
    acceleration = (speed * speedLeft + 0.5f * speedLeft * speedLeft) / 7.0f;
    glideLocked = true;
    distance = 0.0f;
    lastHitObjectCount = 0;
    hitFrozenNPC = false;
    blendVelocity = 0.0f;
    zFXFrozoneSkis::Begin();
}

void zFrozonePlayerIceGlide::Timestep(F32)
{
    if (glideLocked && player->Get_floor_collision() && !player->Get_floor_is_npc() && manager->GetCurrentActionID() != GetID()) {
        glideLocked = false;
    }

    if (!blasted && !buttonReleased && glideTime > 0.15f) {
        blasted = true;

        xVec3 velocity;
        velocity.Sub(player->frame->mat.pos, player->frame->oldmat.pos);
        velocity.y = 0.0f;
        speed = velocity.length() / player->GetLastDT();

        xRay3 ray;
        xEntFrame* frame = player->frame;
        player->GetBonePos(&ray.origin, 26, &xVec3::m_Null, (xMat4x3*)player->model->Mat);

        ray.dir.AddScale(frame->mat.pos, frame->mat.at, 0.2f * speed + 1.0f);
        ray.dir.Sub(ray.origin);
        ray.max_t = 1.0f;
        ray.min_t = 0.0f;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
        zFrozoneBlast::SingleBlast(&ray, 0.2f * speed + 10.0f, true);
    }
}

void zFrozonePlayerIceGlide::PostControlUpdate(F32 dt)
{
    if (falling) {
        if (manager->GetCurrentActionID() == ezFrozonePlayerActions_IceGlide || manager->GetCurrentActionID() == ezCommonPlayerActions_Fall) {
            xVec3& dpos = player->frame->dpos;
            F32 len = dpos.length();
            F32 dist = speed * dt;
            if (xfeq0(len)) {
                dpos.Scale(player->frame->mat.at, dist);
            } else {
                dpos.Scale(dist / dpos.length());
            }
        } else {
            falling = false;
        }
    }
}

void zFrozonePlayerIceGlide::End()
{
    player->Clear_gravityDisabled();
    player->Set_navMeshCollision(true);
    speed = 5.0f;
    zFrozoneIceBridgeStop();
    zFXFrozoneSkis::End(true);
}

static bool hitDirect(zCommonPlayer* player, xEnt* ent)
{
    bool direct = false;
    if (ent->bound.type == k_XBOUNDTYPE_SPHERE) {
        direct = player->frame->mat.pos.y - ent->bound.sph.center.y - ent->bound.sph.r < 0.5f;
    } else if (ent->bound.type == k_XBOUNDTYPE_OBB) {
        direct = player->frame->mat.pos.y - ent->bound.box.box.upper.y < 0.5f;
    }
    return direct;
}

void zFrozonePlayerIceGlide::ReactToNPCHit(zNPC::zNPCCommon* npc, const zCombatAttack*)
{
    if (!stop) {
        bool direct = hitDirect(player, npc);
        bool react = false;
        switch (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_AirMelee)) {
        case ezCommonPlayerUpgradeLevel_Normal:
            stop = direct;
            break;
        case ezCommonPlayerUpgradeLevel_Level1:
            if (npc->GetNPCType() == eNPCType_Enforcer || npc->GetNPCType() == eNPCType_RobotTank) {
                stop = direct;
            } else {
                react = direct && npc->IsFrozen();
            }
            break;
        case ezCommonPlayerUpgradeLevel_Level2:
            if (npc->GetNPCType() == eNPCType_Enforcer || npc->GetNPCType() == eNPCType_RobotTank) {
                stop = direct;
            } else {
                react = direct;
            }
            break;
        }

        if (react) {
            distance = 0.0f;
            verticalSpeed = 0.0f;
            hitFrozenNPC = true;
        }
    }
}

bool zFrozonePlayerIceGlide::CollisionResponse(const xVec3& pos, const SphereCollisionResults& results, xVec3& depen)
{
    xEnt* ent = (xEnt*)results.optr;
    zCombat* combat = player->GetCombat();
    const zCombatAttack* attack = combat->runningAttack;
    if (attack && ent && xEntIsVisible(ent)) {
        if (ent->baseType == eBaseTypeNPC) {
            ReactToNPCHit((zNPC::zNPCCommon*)ent, attack);
            player->Rumble(4);
        } else if (zDestructibleGetFromEntity(ent) && combat->hitObjectCount < zCombat::MAX_HIT_OBJECTS) {
            bool found = false;
            for (S32 i = 0; i < combat->hitObjectCount; i++) {
                if (combat->hitObjects[i] == ent) {
                    found = true;
                    break;
                }
            }

            if (found) {
                stop = ent->baseType != eBaseTypeNPC;
            } else {
                zCombatDamage(ent, zCombatDamageInfo(player, attack->damage, (zHitSource)attack->source, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
                combat->hitObjects[combat->hitObjectCount] = ent;
                combat->hitObjectCount++;
                player->Rumble(4);
            }
        } else if (ent->baseType != eBaseTypePlayer) {
            stop = true;
        }
    }

    return player->DefaultCollisionResponse(pos, results, depen);
}

void zFrozonePlayerIceGlide::AddStates(xAnimTable* table)
{
    NewState(table, "IceGlideBegin01", AnimState_EndTransition, 0x4040000);
    NewState(table, "IceGlideCycle01", AnimState_EndLoop, 0x8040010);
    NewState(table, "IceGlideHitFrozen01", AnimState_EndTransition, 0x4040010);
    NewState(table, "IceGlideEnd01", AnimState_EndTransition, 0x4000004);
}

void zFrozonePlayerIceGlide::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "IceGlideBegin01", "IceGlideCycle01", NULL, anCycleStartCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "IceGlideBegin01", "IceGlideHitFrozen01", anHitFrozenNPCCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "IceGlideCycle01", "IceGlideHitFrozen01", anHitFrozenNPCCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "IceGlideHitFrozen01", "IceGlideCycle01", NULL, anHitFrozenNPCDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "IceGlideCycle01 IceGlideHitFrozen01", "IceGlideEnd01", anStopGlideCheck, anFallStartCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zFrozonePlayerIceGlide::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "IceGlide*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "IceGlide*");
    manager->AddTransitionsTo(ezCommonPlayerActions_Fall, table, "IceGlideEnd01", 1000, 0.15f, AnimTransition_Default, 0);
    manager->AddTransitionsTo(ezCommonPlayerActions_Land, table, "IceGlide*", 1010, 0.15f, 0, 0);
    manager->AddTransitionsTo(ezCommonPlayerActions_Ledge, table, "IceGlide*", 1010, 0.15f, 0, 0);
    ((zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated))->AddFallTransitionsFrom(table, "IceGlide*");
}

void zFrozonePlayerIceGlide::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "IceGlideBegin01", anStartGlideCheck, priority, blend, flags, userFlags);
}

U32 zFrozonePlayerIceGlide::StartGlideCheck(xAnimTransition*, xAnimSingle*)
{
    if (trigger) {
        if (xEntIsEnabled(trigger)) {
            if (trigger->PointIntersects(player->frame->mat.pos)) {
                glideLocked = true;
            }
        } else {
            trigger = NULL;
        }
    }

    return (player->GetPlayerInput().on.actionMove || player->GetPlayerInput().on.contextMove) && !glideLocked && !CloseToGround();
}

U32 zFrozonePlayerIceGlide::StopGlideCheck(xAnimTransition*, xAnimSingle*)
{
    return stop || (buttonReleased && glideTime >= 0.2f) || distance > 7.0f;
}

U32 zFrozonePlayerIceGlide::HitFrozenNPCCheck(xAnimTransition*, xAnimSingle*)
{
    return hitFrozenNPC;
}

U32 zFrozonePlayerIceGlide::HitFrozenNPCDoneCB(xAnimTransition*, xAnimSingle*)
{
    hitFrozenNPC = false;
    return 0;
}

U32 zFrozonePlayerIceGlide::CycleStartCB(xAnimTransition*, xAnimSingle* anim)
{
    blend = anim->BilinearLerp[0] = 1.0f;
    return 0;
}

U32 zFrozonePlayerIceGlide::FallStartCB(xAnimTransition* tran, xAnimSingle*)
{
    player->Clear_gravityDisabled();
    if (!stop) {
        falling = true;
        acceleration = MIN(0.0f, (5.0f - speed) / tran->Dest->Data->Duration);
    }
    return 0;
}

void zFrozonePlayerIceGlide::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    if (!buttonReleased) {
        buttonReleased = actionButton ? !player->GetPlayerInput().on.actionMove : !player->GetPlayerInput().on.contextMove;
    }

    glideTime += dt;

    xAnimSingle* single = player->model->Anim->Single;
    bool cycling = (single->State->UserFlags & 0x40000) != 0;
    F32 x = player->GetPlayerInput().stick1.x, y = player->GetPlayerInput().stick1.y;
    if (cycling) {
        speed += acceleration * dt;
        if (speed > 10.0f) {
            speed = 10.0f;
        }

        if (!hitFrozenNPC) {
            verticalSpeed -= 3.0f * dt;
        }

        F32 angle = player->GetAngleCameraSpace(xatan2(x, y));
        F32 mag = MAX(xabs(x), xabs(y));
        F32 diff = xClampAnglePI_PI(angle - frame->rot.angle);
        F32 turn = CLAMP(diff / M_PI_2, -1.0f, 1.0f);
        F32 move = speed * dt;
        F32 speedScale = 1.0f;

        if (xEntGetAnimFlags(player) & 0x10) {
            F32 target = 1.0f;
            if (mag > 0.1f) {
                target = CLAMP(1.0f + -2.0f * turn, 0.0f, 2.0f);
            }
            xCam::spring_interp(single->BilinearLerp[0], blendVelocity, blend, target, dt, 12.0f);
            blend = single->BilinearLerp[0];
        }

        if (mag > 0.0f && (diff < -5.0f * M_PI / 180.0f || diff > 5.0f * M_PI / 180.0f)) {
            frame->drot.angle = turn * mag * xatan(move);
            frame->mode |= k_XENT_SET_DROT;
            speedScale = 0.75f * (1.0f - xabs(turn)) + 0.25f;

            F32 rotation = frame->drot.angle;
            F32 turnRate = rotation > 0.0f ? rotation : -rotation;
            if (turnRate > 0.2f) {
                xVec3 sprayDir = frame->mat.right;
                sprayDir.Scale(3.0f * -rotation);
                zFXIceSpray::Emit(frame->mat.pos, sprayDir, dt, 1000.0f * turnRate);
            }
        }

        distance += move * speedScale;
        xVec3ScaleC(frame->setDpos(), frame->mat.at, speed * dt);
        frame->setDpos().y += speedScale * (verticalSpeed * dt);
        player->HandleMovement(s, dt, frame);

        if (glideTime > 0.15f) {
            xVec3 foot;
            foot.AddScale(frame->mat.pos, frame->mat.up, -0.3f);
            xVec3 lead;
            lead.AddScale(foot, frame->mat.at, 1.0f);
            zFrozoneIceBridgeMove(lead, foot, false);
        }
    } else {
        speed -= acceleration * dt;
        player->DefaultMove(s, dt, frame);
        zFXFrozoneSkis::End(false);
    }
}

void zFrozonePlayerIceGlide::AddAttacks(zCombatAttack* attackStates)
{
    attackStates[17].state = HASH_IceGlideBegin01;
    attackStates[17].attackStart = 0.0f;
    attackStates[17].attackEnd = -1.0f;
    attackStates[17].attackRadius = 1.0f;
    attackStates[17].source = zHS_ICE_GLIDE_LEVEL1;
    attackStates[17].hitBones[0].bone = 0;
    attackStates[17].hitBones[0].boneOffset.assign(0.0f, -0.7f, 0.5f);
    attackStates[17].hitBones[1].bone = 0;
    attackStates[17].hitBones[1].boneOffset.assign(0.0f, 0.0f, 0.0f);
    attackStates[17].hitCB = GlideHitCB;

    attackStates[18] = attackStates[17];
    attackStates[18].state = HASH_IceGlideCycle01;

    attackStates[19] = attackStates[17];
    attackStates[19].state = HASH_IceGlideHitFrozen01;

    attackStates[20] = attackStates[17];
    attackStates[20].state = HASH_IceGlideEnd01;
}

bool zFrozonePlayerIceGlide::CloseToGround()
{
    xVec3 down = { 0.0f, -1.0f, 0.0f };
    xRay3 ray;
    ray.origin = player->frame->mat.pos;
    ray.dir = down;
    ray.min_t = 0.0f;
    ray.max_t = 1.0f;
    ray.flags = XRAY3_USE_MAX;

    xCollis coll;
    coll.flags = 0;
    coll.dist = HUGE;
    coll.optr = NULL;
    coll.mptr = NULL;
    xRayHitsSceneFlags(globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    if (coll.flags & k_HIT_IT) {
        if (coll.optr && zDestructibleGetFromEntity((xEnt*)coll.optr)) {
            return false;
        }
        return true;
    }
    return false;
}

void zFrozonePlayerIceGlide::Update(F32 dt)
{
    player->DefaultUpdate(dt, false);
    if (xEntGetAnimFlags(player) & 0x40000) {
        zCombat* combat = player->GetCombat();
        U8 count = combat->hitObjectCount;
        if (combat->hitObject && lastHitObjectCount != count) {
            if (count) {
                xEnt* ent = combat->hitObjects[count - 1];
                if (ent->baseType == eBaseTypeNPC || zDestructibleGetFromEntity(ent)) {
                    player->Rumble(4);
                }
            }
            zFXFrozoneSkis::CollisionEmit(player->model);
        }
        lastHitObjectCount = count;
    }
}

void zFrozonePlayerIceGlide::SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level)
{
    attackStates[17].source = zHS_ICE_GLIDE_LEVEL1 + level;
    attackStates[17].damage = szFrozoneHitPoints_IceGlide[level];
    attackStates[18].source = zHS_ICE_GLIDE_LEVEL1 + level;
    attackStates[18].damage = szFrozoneHitPoints_IceGlide[level];
    attackStates[19].source = zHS_ICE_GLIDE_LEVEL1 + level;
    attackStates[19].damage = szFrozoneHitPoints_IceGlide[level];
    attackStates[20].source = zHS_ICE_GLIDE_LEVEL1 + level;
    attackStates[20].damage = szFrozoneHitPoints_IceGlide[level];
    zFXFrozoneSkis::SetPowerupLevel(level);
}

void zFrozonePlayerIdle::AddTransitionsTo(zPlayerActionManager* manager, xAnimTable* table, const char* state)
{
    zPlayerIdle::AddTransitionsTo(manager, table, state);
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Freeze, table, state);
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Bridge, table, state);
}

void zFrozonePlayerIdle::AddActionTransitions(xAnimTable* table)
{
    zFrozonePlayerIdle::AddTransitionsTo(manager, table, GetTransitionString());
}

void zFrozonePlayerSkidStop::AddActionTransitions(xAnimTable* table)
{
    zPlayerSkidStop::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Freeze, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Bridge, table, GetTransitionString());
}

void zFrozonePlayerSlip::AddActionTransitions(xAnimTable* table)
{
    zPlayerSlip::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Freeze, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Bridge, table, GetTransitionString());
}

void zFrozonePlayerWalk::AddActionTransitions(xAnimTable* table)
{
    zPlayerWalk::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Freeze, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Bridge, table, GetTransitionString());
}

void zFrozonePlayerRun::AddActionTransitions(xAnimTable* table)
{
    zPlayerRun::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Freeze, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Bridge, table, GetTransitionString());
}

void zFrozonePlayerFall::AddActionTransitions(xAnimTable* table)
{
    zPlayerFall::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_IceGlide, table, GetTransitionString());
    zFrozonePlayerFreeze* freeze = (zFrozonePlayerFreeze*)manager->GetAction(ezFrozonePlayerActions_Freeze);
    freeze->AddLandingTransitionsFrom(table, GetTransitionString());
}

void zFrozonePlayerLand::AddActionTransitions(xAnimTable* table)
{
    zPlayerLand::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Freeze, table, GetTransitionString());
}

void zFrozonePlayerJumpStart::AddActionTransitions(xAnimTable* table)
{
    zPlayerJumpStart::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_IceGlide, table, GetTransitionString());
    zFrozonePlayerFreeze* freeze = (zFrozonePlayerFreeze*)manager->GetAction(ezFrozonePlayerActions_Freeze);
    freeze->AddLandingTransitionsFrom(table, GetTransitionString());
}

void zFrozonePlayerLedge::AddActionTransitions(xAnimTable* table)
{
    zPlayerLedge::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezFrozonePlayerActions_Freeze, table, GetTransitionString());
}

void zFrozonePlayerDodge::Setup()
{
    zPlayerAction::Setup();
    fx.Setup();
}

void zFrozonePlayerDodge::Begin()
{
    zPlayerDodge::Begin();
    fx.Begin();
}

void zFrozonePlayerDodge::End()
{
    zPlayerDodge::End();
    fx.End();
}

void zFrozonePlayerDodge::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    zPlayerDodge::Move(s, dt, frame);
    fx.Update(dt, frame, this);
}

void zFrozonePlayerDodge::AddActionTransitions(xAnimTable* table)
{
    zPlayerDodge::AddActionTransitions(table);
    AddActionTransition(table, "Dodge*", "FreezeBegin01", anDodgeFreezeCheck, 1000, 0.1f, 0, 0);
}

U32 zFrozonePlayerDodge::DodgeFreezeCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay) {
        return 0;
    }
    return ((zFrozonePlayerFreeze*)manager->GetAction(ezFrozonePlayerActions_Freeze))->StartCheck(tran, anim);
}

namespace
{

xTWEAKABLE zParSysSnowsplosionConfig snowConfig = { 1.0f, 2.0f, 0.4f, 0.6f, 3.0f, 6.0f, 4.0f, 1.0f, 1.5f, 80, 160, 155, false };
zFXShockwaveConfig snowShockwave;
zFXShockwaveConfig explosionShockwave;
xTWEAKABLE xCameraFXShakeParams cameraShake = { 0.1f, 0.4f, 0.05f, 0.5f, 0.0f, false };
xTWEAKABLE zShowerSystem::ConfigType nukeConfig = {
    { NULL, &cameraShake, HASH_fx_nuke_ice_comet, HASH_nuke_fro_hail_a_shrapnel, -1.0f, 1.0f, 3.0f, 100 },
    5,
    2.0f,
    5.0f,
    3.0f,
    0.1f,
    0.5f,
    30.0f,
    60.0f,
    0.4f,
    0.02f,
    15.0f
};
zFXScreenDecalConfig decalConfig = { 3.0f, 3.0f, 10.0f, { 0.0f, 0.0f, 1.0f, 1.0f }, HASH_fullscreen_frost_fx, NULL, 255 };

} // namespace

void zFrozonePlayerNuke::Setup()
{
    snowShockwave.maxTime = 0.5f;
    snowShockwave.maxScale.assign(5.0f);
    snowShockwave.modelFile = xModelFindAtomic(xStrHash("fx_nuke_ice_shock"));
    snowShockwave.surface = (xSurface*)xSTFindAsset(xStrHash("TEMP_SHOCKWAVE_SURF"));

    explosionShockwave.maxTime = 0.3f;
    explosionShockwave.maxScale.assign(10.0f);
    explosionShockwave.modelFile = xModelFindAtomic(xStrHash("fx_nuke_ice_shock"));
    explosionShockwave.surface = (xSurface*)xSTFindAsset(xStrHash("TEMP_SHOCKWAVE_SURF"));

    decalConfig.SetRasterFromID();
    shower.Setup(player, &nukeConfig);
}

void zFrozonePlayerNuke::Reset()
{
    leftStream = 0;
    rightStream = 0;
}

void zFrozonePlayerNuke::Begin()
{
    shower.Start(player->frame->mat.pos, this);
    zFXScreenDecalStart(&decalConfig);
    if (!globals.UnlimitedNukes) {
        pUICustomHUDManager->PowerUpFRORemove(player->GetNukes());
    }
    zPlayerNuke::Begin();
    visualStarted = false;
    time = 0.0f;
}

void zFrozonePlayerNuke::Collide(const xVec3& pos)
{
    zParSysSnowsplosionEmit(pos, snowConfig);
    zFXShockwaveStart(&snowShockwave, pos, 1.0f, true);
    zFXShockwaveStart(&explosionShockwave, pos, 1.0f, true);
    player->Rumble(3);
    if (!visualStarted) {
        zNPCMgrStartNukeMoveVisual(CURPLAYERS.GetFrozone(), &player->frame->mat.pos, nukeConfig.showerTime - player->model->Anim->Single->Time, 15.0f, 15.0f);
        visualStarted = true;
    }
}

void zFrozonePlayerNuke::Update(F32 dt)
{
    time += dt;
    if (time >= 0.45f && time < 3.0f) {
        if (time - dt < 0.45f) {
            leftStream = zFrozoneBlast::ActivateStream(NULL);
            rightStream = zFrozoneBlast::ActivateStream(NULL);
        }
        xRay3 ray;
        xEntFrame* frame = player->frame;
        ray.max_t = 9.0f;
        ray.min_t = 0.0f;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
        player->GetBonePos(&ray.origin, 26, &xVec3::m_Null, (xMat4x3*)player->model->Mat);
        ray.dir.AddScale(frame->mat.up, frame->mat.right, 0.18f);
        zFrozoneBlast::UpdateStream(leftStream, &ray, true);
        player->GetBonePos(&ray.origin, 38, &xVec3::m_Null, (xMat4x3*)player->model->Mat);
        ray.dir.AddScale(frame->mat.up, frame->mat.right, -0.18f);
        zFrozoneBlast::UpdateStream(rightStream, &ray, true);
    } else if (time >= 3.0f && time - dt > 3.0f) {
        if (leftStream) {
            zFrozoneBlast::StopStream(leftStream);
            leftStream = 0;
        }
        if (rightStream) {
            zFrozoneBlast::StopStream(rightStream);
            rightStream = 0;
        }
    }
    player->DefaultUpdate(dt, false);
    if (time < 3.0f) {
        if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_NukeCnt) == ezCommonPlayerUpgradeLevel_Level1) {
            zNPCMgrFreezeInRadius(&player->frame->mat.pos, 15.0f, 0.075f);
        } else if (player->GetUpgradeLevel(ezCommonPlayerUpgradeType_NukeCnt) == ezCommonPlayerUpgradeLevel_Level2) {
            zNPCMgrFreezeInRadius(&player->frame->mat.pos, 15.0f, 1.0f);
        }
    }
}

void zFrozonePlayerNuke::End()
{
    zPlayerNuke::End();
    if (leftStream) {
        zFrozoneBlast::StopStream(leftStream);
        leftStream = 0;
    }
    if (rightStream) {
        zFrozoneBlast::StopStream(rightStream);
        rightStream = 0;
    }
}

void zFrozonePlayerBridge::AddStates(xAnimTable* table)
{
    NewState(table, "BridgeStart01", AnimState_EndTransition, 0x20);
    NewState(table, "BridgeCycle01", AnimState_EndLoop, 0x20020);
    NewState(table, "BridgeDone01", AnimState_EndTransition, 0x20);
}

void zFrozonePlayerBridge::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "BridgeStart01", anStartCheck, priority, blend, flags, userFlags);
}

void zFrozonePlayerBridge::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "BridgeStart01", "BridgeCycle01", NULL, anStartedCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "BridgeCycle01", "BridgeDone01", anDoneCheck, anDoneCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zFrozonePlayerBridge::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "BridgeDone01", 1000, 0.15f);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "Bridge*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "Bridge*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, "Bridge*");
    AddActionTransition(table, "BridgeCycle01", "Idle01", anNotInteractingCheck, 1000, 0.15f, 0, 0);
}

U32 zFrozonePlayerBridge::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return zPlayerInteraction::StartCheck(eInteractionTypeIceBridge);
}

U32 zFrozonePlayerBridge::DoneCheck(xAnimTransition*, xAnimSingle*)
{
    zIceBridge* bridge = (zIceBridge*)player->currAction;
    return !bridge || bridge->GetState() == eIceBridgeStateIdle;
}

void zFrozonePlayerBridge::GetRay(xRay3& ray)
{
    zIceBridge* bridge = (zIceBridge*)player->currAction;
    player->GetBonePos(&ray.origin, 26, &FREEZE_RAY_OFFSET, (xMat4x3*)player->model->Mat);
    xVec3Sub(ray.dir, bridge->GetCurrentPos(), ray.origin);
    ray.min_t = 0.0f;
    ray.max_t = ray.dir.normalize();
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
}

void zFrozonePlayerBridge::SetLerp(const xVec3& dir, F32 dt)
{
    xEntFrame* frame = player->frame;
    xVec3 flat;
    flat.AddScale(dir, frame->mat.right, -frame->mat.right.dot(dir));
    flat.normalize();
    F32 angle = xacos(frame->mat.at.dot(flat));
    F32 lerp;
    if (dir.y > 0.0f) {
        lerp = 1.0f + MIN(1.0f, angle / DEG2RAD(40.0f));
    } else {
        lerp = 1.0f - MIN(1.0f, angle / DEG2RAD(30.0f));
    }
    xAnimSingle* single = player->model->Anim->Single;
    F32 maxDelta = 4.0f * dt;
    single->BilinearLerp[0] += MAX(-maxDelta, MIN(lerp - single->BilinearLerp[0], maxDelta));
}

void zFrozonePlayerBridge::Update(F32 dt)
{
    player->DefaultUpdate(dt, false);
    if (xEntGetAnimFlags(player) & 0x20000) {
        xRay3 ray;
        GetRay(ray);
        SetLerp(ray.dir, dt);
        zFrozoneBlast::UpdateStream(stream, &ray, true);
    }
}

U32 zFrozonePlayerBridge::StartedCB(xAnimTransition*, xAnimSingle* anim)
{
    if (player->currAction) {
        player->currAction->Ready();
    }
    zOneLinerSystemPlay(player, zOLT_IceBridge);
    xRay3 ray;
    GetRay(ray);
    anim->BilinearLerp[0] = 1.0f;
    stream = zFrozoneBlast::ActivateStream(&ray);
    return 0;
}

U32 zFrozonePlayerBridge::DoneCB(xAnimTransition*, xAnimSingle*)
{
    player->currAction = NULL;
    zFrozoneBlast::StopStream(stream);
    stream = 0;
    return 0;
}

void zFrozonePlayerBridge::Reset()
{
    stream = 0;
}

void zFrozonePlayerBridge::End()
{
    if (stream) {
        zFrozoneBlast::StopStream(stream);
        stream = 0;
    }
    zPlayerInteraction::End();
}

static void InitAttackState(zCombatAttack* attack, char* state, F32 start, F32 end, F32 radius, U16 bone0, zHitSource source, S16 damage)
{
    attack->state = xStrHash(state);
    attack->attackStart = start;
    attack->attackEnd = end;
    attack->attackRadius = radius;
    attack->hitBones[0].bone = bone0;
    attack->source = source;
    attack->damage = damage;
}

static void AddEffects(zCombatAttack* attack, zAttackHitEffect hitEffect, zAttackEffect effect, F32 start, F32 end, U16 bone0, U16 bone1, zCombatAttack::hitCallback hitCB)
{
    attack->hitEffect |= hitEffect;

    attack->effect |= effect;
    attack->effectStart = start;
    attack->effectEnd = end;
    attack->effectBones[0].bone = bone0;
    attack->effectBones[1].bone = bone1;

    attack->hitCB = hitCB;
}

void zFrozonePlayerPunch::SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level)
{
    attackStates[5].source = zHS_PUNCH_FRO_1_LEVEL1 + level;
    attackStates[4].source = zHS_PUNCH_FRO_2_LEVEL1 + level;
    attackStates[6].source = zHS_PUNCH_FRO_3_LEVEL1 + level;
    attackStates[7].source = zHS_PUNCH_FRO_4_LEVEL1 + level;

    attackStates[1].source = zHS_PUNCH_FRO_1_LEVEL1 + level;
    attackStates[0].source = zHS_PUNCH_FRO_2_LEVEL1 + level;
    attackStates[2].source = zHS_PUNCH_FRO_3_LEVEL1 + level;
    attackStates[3].source = zHS_PUNCH_FRO_4_LEVEL1 + level;

    attackStates[5].damage = szFrozoneHitPoints_Punch1[level];
    attackStates[4].damage = szFrozoneHitPoints_Punch2[level];
    attackStates[6].damage = szFrozoneHitPoints_Punch3[level];
    attackStates[7].damage = szFrozoneHitPoints_Punch4[level];

    attackStates[1].damage = szFrozoneHitPoints_Punch1[level];
    attackStates[0].damage = szFrozoneHitPoints_Punch2[level];
    attackStates[2].damage = szFrozoneHitPoints_Punch3[level];
    attackStates[3].damage = szFrozoneHitPoints_Punch4[level];
}

void zFrozonePlayerPunch::Update(F32 dt)
{
    zPlayerPunch::Update(dt);
}

void zFrozonePlayerPunch::UpdateAttackStates(zCombatAttack*)
{
}

void zFrozonePlayerPunch::AddAttacks(zCombatAttack* attackStates, zCombatAttack::hitCallback hitCB)
{
    InitAttackState(&attackStates[5], "AttackPunch1L01", 0.11f, 0.35f, 0.7f, 0x29, zHS_PUNCH_FRO_1_LEVEL1, szFrozoneHitPoints_Punch1[0]);
    InitAttackState(&attackStates[4], "AttackPunch2L01", 0.11f, 0.35f, 0.7f, 0x29, zHS_PUNCH_FRO_2_LEVEL1, szFrozoneHitPoints_Punch2[0]);
    InitAttackState(&attackStates[6], "AttackPunch3L01", 0.11f, 0.35f, 0.7f, 0x29, zHS_PUNCH_FRO_3_LEVEL1, szFrozoneHitPoints_Punch3[0]);
    InitAttackState(&attackStates[7], "AttackPunch4L01", 0.16f, 0.4f, 0.8f, 0x29, zHS_PUNCH_FRO_4_LEVEL1, szFrozoneHitPoints_Punch4[0]);
    InitAttackState(&attackStates[15], "AttackPunch5L01", 0.11f, 0.35f, 0.7f, 0x1D, zHS_PUNCH_FRO_4_LEVEL2, szFrozoneHitPoints_Punch4[1]);
    InitAttackState(&attackStates[16], "AttackPunch6L01", 0.11f, 0.35f, 0.7f, 0x29, zHS_PUNCH_FRO_4_LEVEL3, szFrozoneHitPoints_Punch4[2]);

    AddEffects(&attackStates[5], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.14f, 0.27f, 0x20, 0xFFFF, hitCB);
    AddEffects(&attackStates[4], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.14f, 0.27f, 0x20, 0xFFFF, hitCB);
    AddEffects(&attackStates[6], zAHE_PUNCH_NORMAL, zAE_SIMPLE_STREAK, 0.14f, 0.27f, 0x20, 0xFFFF, hitCB);
    AddEffects(&attackStates[7], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.18f, 0.46f, 0x20, 0xFFFF, hitCB);
    AddEffects(&attackStates[15], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.18f, 0.46f, 0x20, 0xFFFF, hitCB);
    AddEffects(&attackStates[16], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.18f, 0.46f, 0x20, 0xFFFF, hitCB);

    InitAttackState(&attackStates[1], "AttackPunch1R01", 0.11f, 0.35f, 0.7f, 0x1D, zHS_PUNCH_FRO_1_LEVEL1, szFrozoneHitPoints_Punch1[0]);
    InitAttackState(&attackStates[0], "AttackPunch2R01", 0.11f, 0.35f, 0.7f, 0x1D, zHS_PUNCH_FRO_2_LEVEL1, szFrozoneHitPoints_Punch2[0]);
    InitAttackState(&attackStates[2], "AttackPunch3R01", 0.11f, 0.35f, 0.7f, 0x29, zHS_PUNCH_FRO_3_LEVEL1, szFrozoneHitPoints_Punch3[0]);
    InitAttackState(&attackStates[3], "AttackPunch4R01", 0.16f, 0.4f, 0.8f, 0x1D, zHS_PUNCH_FRO_4_LEVEL1, szFrozoneHitPoints_Punch4[0]);
    InitAttackState(&attackStates[13], "AttackPunch5R01", 0.11f, 0.35f, 0.7f, 0x29, zHS_PUNCH_FRO_4_LEVEL2, szFrozoneHitPoints_Punch4[1]);
    InitAttackState(&attackStates[14], "AttackPunch6R01", 0.11f, 0.35f, 0.7f, 0x29, zHS_PUNCH_FRO_4_LEVEL3, szFrozoneHitPoints_Punch4[2]);

    AddEffects(&attackStates[1], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.14f, 0.27f, 0x14, 0xFFFF, hitCB);
    AddEffects(&attackStates[0], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.14f, 0.27f, 0x14, 0xFFFF, hitCB);
    AddEffects(&attackStates[2], zAHE_PUNCH_NORMAL, zAE_SIMPLE_STREAK, 0.14f, 0.27f, 0x14, 0xFFFF, hitCB);
    AddEffects(&attackStates[3], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.18f, 0.46f, 0x20, 0xFFFF, hitCB);
    AddEffects(&attackStates[13], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.18f, 0.46f, 0x20, 0xFFFF, hitCB);
    AddEffects(&attackStates[14], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.18f, 0.46f, 0x20, 0xFFFF, hitCB);
}

void zFrozonePlayerPunch::AddActionTransitions(xAnimTable* table)
{
    zPlayerPunch::AddActionTransitions(table);
    zFrozonePlayerFreeze* freeze = (zFrozonePlayerFreeze*)manager->GetAction(ezFrozonePlayerActions_Freeze);
    freeze->AddPunchTransitionsFrom(table, GetTransitionString());
}
