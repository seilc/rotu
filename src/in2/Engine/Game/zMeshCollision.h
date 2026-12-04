#ifndef ZMESHCOLLISION_H
#define ZMESHCOLLISION_H

#include "xMath2.h"

struct xEntCollis;
class zMeshCircle;
class zMeshPosition;
class zSweptCircle;

bool zMeshCollisionSweptCircleToMesh(zSweptCircle& sweptCircle, zMeshPosition& meshPosition);
bool zMeshCollisionSweptCircleToCircles(zSweptCircle& sweptCircle, zMeshCircle* nearbyCircles);
bool zMeshCollisionSweptCircleEnemies(zMeshPosition& meshPosition, F32 radius, const xVec2& desiredDpos, zMeshCircle* nearbyCircles);
bool zMeshCollisionDepenetrateEnemies(zMeshPosition& meshPosition, F32 radius, zMeshCircle* nearbyCircles, U32 filterBaseType);
void zMeshCollisionFindEdgePenetrations(const zMeshPosition& meshPosition, F32 radius, xEntCollis* collis);

#endif
