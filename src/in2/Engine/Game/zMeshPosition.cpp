#include "xCommon.h"
#include "zMeshPosition.h"

#include "xNavigationMeshAsset.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zEntTrigger.h"
#include "zNavigationMesh.h"

zMeshPosition::zMeshPosition()
{
    Invalidate();
}

void zMeshPosition::Invalidate()
{
    mesh = NULL;
    currentSubMesh = 0;
    currentTriangle = NO_TRIANGLE;
}

bool zMeshPosition::CheckIntegrity() const
{
    if (mesh == NULL) {
        return false;
    }

    if (currentSubMesh < 0 || currentSubMesh >= mesh->numSubMeshes) {
        return false;
    }

    if (currentTriangle < 0 || currentTriangle >= mesh->subMeshes[currentSubMesh].numTriangles) {
        return false;
    }

    return true;
}

bool zMeshPosition::Valid() const
{
    if (mesh == NULL) {
        return false;
    }

    if (currentSubMesh < 0 || currentSubMesh >= mesh->numSubMeshes) {
        return false;
    }

    if (currentTriangle < 0 || currentTriangle >= mesh->subMeshes[currentSubMesh].numTriangles) {
        return false;
    }

    return true;
}

bool zMeshPosition::IsMeshEnabled() const
{
    if (mesh == NULL)
        return false;
    if (mesh != zNavigationMesh::GetActiveNavMeshAsset()) {
        return false;
    }

    return true;
}

S32 zMeshPosition::GetPortal(const zMeshPosition& destination, xVec2* portal, F32 radius) const
{
    xVec3 tempPortal[2];
    S32 value = GetPortal(destination, tempPortal, radius);

    if (value != -1) {
        portal[0].assign(tempPortal[0].x, tempPortal[0].z);
        portal[1].assign(tempPortal[1].x, tempPortal[1].z);
    }

    return value;
}

S32 zMeshPosition::GetPortal(const zMeshPosition& destination, xVec3* portal, F32 radius) const
{
    if (CheckIntegrity() == false) {
        return -1;
    }
    if (destination.CheckIntegrity() == false) {
        return -1;
    }

    if (mesh != destination.mesh) {
        return -1;
    }

    if (InSameTriangle(destination)) {
        return -1;
    }

    if (currentSubMesh != destination.currentSubMesh) {
        S32 exitIndex = mesh->subMeshes[currentSubMesh].levelTwoRouteExits[destination.currentSubMesh];
        xNavigationMeshAssetSubMesh::Exit& exit = mesh->subMeshes[currentSubMesh].exits[exitIndex];

        zMeshPosition exitPosition;
        exitPosition.mesh = mesh;
        exitPosition.currentSubMesh = currentSubMesh;
        exitPosition.currentTriangle = exit.exitTriangleIndex;

        return GetPortal(exitPosition, portal, radius);
    }

    xNavigationMeshAssetSubMesh* subMesh = &mesh->subMeshes[currentSubMesh];

    S32 portalIndex = subMesh->lookup_next(currentTriangle, destination.currentTriangle);
    if (portalIndex > 2) portalIndex = 2;

    S32 otherPortalIndex = (portalIndex + 1) % 3;
    S32 next = subMesh->portal[currentTriangle * 3 + portalIndex];
    portal[0] = subMesh->vertices[subMesh->triangles[currentTriangle].vertex(portalIndex)];
    portal[1] = subMesh->vertices[subMesh->triangles[currentTriangle].vertex(otherPortalIndex)];

    xVec3 direction;
    direction.Sub(portal[1], portal[0]);

    direction.safe_normalize(g_O3);

    F32 PORTAL_EDGE_EXTRA_AWAY = 0.1f;

    portal[0].AddScale(direction, (1.0f + PORTAL_EDGE_EXTRA_AWAY) * (radius * subMesh->edgeShift[portalIndex + currentTriangle * 3]));

    for (S32 i = 0; i < 3; i++) {
        if (currentTriangle == subMesh->portal[next * 3 + i]) {
            portal[1].AddScale(direction, (1.0f + PORTAL_EDGE_EXTRA_AWAY) * (-radius * subMesh->edgeShift[i + next * 3]));
        }
    }

    xVec3 portalVec;
    portalVec.Sub(portal[1], portal[0]);
    if (portalVec.dot(direction) < 0.0f) {
        return -1;
    }

    return portalIndex;
}

void zMeshPosition::SetPoint(const xVec3& newPoint)
{
    xVec3Copy(&currentPosition, &newPoint);
}

void zMeshPosition::GetClosestPosition(const xVec3& pos, zMeshPosition& result)
{
    result.mesh = zNavigationMesh::GetActiveNavMeshAsset();
    xVec3Copy(&result.currentPosition, &pos);
    result.GetClosestPosition(result);
}

void zMeshPosition::GetClosestPosition(zMeshPosition& result) const
{
    if (Valid()) {
        result = *this;
        return;
    }

    if (!IsMeshEnabled()) {
        GetClosestPosition(GetPoint(), result);
        return;
    }

    zMeshPosition meshPosition = *this;

    F32 smallest_distance2 = HUGE;
    F32 Px = currentPosition.x;
    F32 Py = currentPosition.y;
    F32 Pz = currentPosition.z;
    for (S32 m = 0; m < mesh->numSubMeshes; m++) {
        xNavigationMeshAssetSubMesh* sub_mesh = &mesh->subMeshes[m];
        for (S32 i = 0; i < sub_mesh->numTriangles; i++) {
            const U8* portal = &sub_mesh->portal[i * 3];
            const U8* a = &sub_mesh->triangles[i].a;
            const U8* b = a + 1;
            const U8* end = a + 3;
            for (; a != end; ++b, ++a, ++portal) {
                if (b == end) {
                    b = &sub_mesh->triangles[i].a;
                }

                S32 triangle_index = *portal;

                if (triangle_index == NO_TRIANGLE) {
                    const xVec3& vertex_a = sub_mesh->vertices[*a];
                    const xVec3& vertex_b = sub_mesh->vertices[*b];
                    F32 portal_point_x, portal_point_y;
                    F32 line_t = xMath2NearestPointOnLine(portal_point_x, portal_point_y, Px, Pz, vertex_a.x, vertex_a.z, vertex_b.x, vertex_b.z);

                    F32 CPx = portal_point_x - Px;
                    F32 CPy = portal_point_y - Pz;
                    F32 line_dist2 = CPx * CPx + CPy * CPy;
                    F32 y_diff = Py - sub_mesh->getHeight(i, portal_point_x, portal_point_y);
                    F32 portal_distance2 = y_diff * y_diff + line_dist2;

                    if (smallest_distance2 > portal_distance2) {
                        smallest_distance2 = line_dist2;
                        meshPosition.currentPosition.x = portal_point_x;
                        meshPosition.currentPosition.z = portal_point_y;
                        meshPosition.currentTriangle = i;
                        meshPosition.currentSubMesh = m;
                    }
                }
            }
        }
    }

    meshPosition.CorrectHeight();

    result = meshPosition;
}

void zMeshPosition::CorrectHeight()
{
    if (Valid() == false) {
        return;
    }

    currentPosition.y = mesh->subMeshes[currentSubMesh].getHeight(currentTriangle, currentPosition.x, currentPosition.z);
}

void zMeshPosition::AdvanceThroughPortal(S32 side)
{
    if (CheckIntegrity() == false) {
        return;
    }

    currentTriangle = mesh->subMeshes[currentSubMesh].portal[currentTriangle * 3 + side];
    mesh->CheckSubMeshExits(currentSubMesh, currentTriangle);
}

void zMeshPosition::AdvanceThroughPortal(S32 side, const xVec3& newPos)
{
    currentPosition = newPos;
    AdvanceThroughPortal(side);
}

bool zMeshPosition::UpdatePositionAutoY(const xVec3& newPos, U16 entFilter)
{
    zEntTrigger* trigger = zSpecialTriggersTree::IntersectingSphere(newPos, 0.0f, eHeightVolume, entFilter);

    if (trigger) {
        F32 toleranceHigh, toleranceLow;

        zSpecialTriggersTree::GetTolerance(trigger, toleranceLow, toleranceHigh);
        return UpdatePosition(newPos, &toleranceLow, &toleranceHigh);
    }

    return UpdatePosition(newPos, NULL, NULL);
}

bool zMeshPosition::UpdatePositionAutoY(const xVec3& newPos, const xEnt& ent)
{
    if (ent.baseType != eBaseTypeNPC && ent.baseType != eBaseTypePlayer) {
        return false;
    }

    if (ent.baseType == eBaseTypePlayer) {
        return UpdatePositionAutoY(newPos, ePlayerJumpVolume);
    }

    return UpdatePositionAutoY(newPos);
}

bool zMeshPosition::SwitchNavMesh(F32 triggerSearchRadius, U16 triggerEntFilter, bool findClosestValid)
{
    if (!IsMeshEnabled() || !Valid()) {
        zEntTrigger* trigger = zSpecialTriggersTree::IntersectingSphere(currentPosition, triggerSearchRadius, eHeightVolume, triggerEntFilter);

        if (trigger) {
            F32 toleranceHigh, toleranceLow;

            zSpecialTriggersTree::GetTolerance(trigger, toleranceLow, toleranceHigh);
            return FindAnyValid(currentPosition, &toleranceLow, &toleranceHigh, findClosestValid);
        }

        return FindAnyValid(currentPosition, NULL, NULL, findClosestValid);
    }

    return true;
}

bool zMeshPosition::UpdatePosition(const xVec3& newPos, const F32* overrideYLow, const F32* overrideYHigh)
{
    if (!IsMeshEnabled() || !Valid()) {
        return FindAnyValid(newPos, overrideYLow, overrideYHigh);
    }

    if (CheckInTriangle(newPos, currentSubMesh, currentTriangle, overrideYLow, overrideYHigh) == true) {
        currentPosition = newPos;
        CorrectHeight();
        return true;
    }

    S32 testSubMesh = currentSubMesh;
    S32 testTriangle = currentTriangle;

    for (;;) {
        if (!FindNeighborOnPath(currentPosition, newPos, testSubMesh, testTriangle, testTriangle)) {
            break;
        }

        mesh->CheckSubMeshExits(testSubMesh, testTriangle);

        if (CheckInTriangle(newPos, testSubMesh, testTriangle, overrideYLow, overrideYHigh) == true) {
            currentSubMesh = testSubMesh;
            currentTriangle = testTriangle;
            currentPosition = newPos;
            CorrectHeight();
            return true;
        }
    }

    return FindAnyValid(newPos, overrideYLow, overrideYHigh);
}

bool zMeshPosition::CheckInTriangle(const xVec3& position, S32 subMesh, S32 triangle, const F32* overrideYLow, const F32* overrideYHigh)
{
    if (mesh == NULL) {
        return false;
    }
    if (subMesh < 0 || subMesh >= mesh->numSubMeshes) {
        return false;
    }
    if (triangle < 0 || triangle >= mesh->subMeshes[subMesh].numTriangles) {
        return false;
    }

    if (!mesh->subMeshes[subMesh].inTriangle(triangle, position)) {
        return false;
    }

    F32 triangleHeight = mesh->subMeshes[subMesh].getHeight(triangle, position.x, position.z);

    if (overrideYLow == NULL || overrideYHigh == NULL) {
        F32 yLow = triangleHeight - 2.0f;
        F32 yHigh = 6.0f + triangleHeight;

        if (position.y < yLow || position.y > yHigh) {
            return false;
        }
    } else {
        F32 yLow = *overrideYLow;
        F32 yHigh = *overrideYHigh;

        if (triangleHeight < yLow || triangleHeight > yHigh) {
            return false;
        }

        if (position.y < yLow || position.y > yHigh) {
            return false;
        }
    }

    return true;
}

bool zMeshPosition::FindAnyValid(const xVec3& position, const F32* yLow, const F32* yHigh, bool findClosestValid)
{
    bool found = FindAnyValid(position, yLow, yHigh);

    if (!found) {
        if (findClosestValid) {
            mesh = zNavigationMesh::GetActiveNavMeshAsset();
            currentSubMesh = 0;
            currentTriangle = NO_TRIANGLE;
            GetClosestPosition(*this);
            return true;
        }
    }

    return found;
}

bool zMeshPosition::FindAnyValidAutoY(const xVec3& position, U16 entFilter, bool findClosestValid)
{
    zEntTrigger* trigger;

    if (entFilter) {
        trigger = zSpecialTriggersTree::IntersectingSphere(position, 0.0f, eHeightVolume, entFilter);
    } else {
        trigger = NULL;
    }

    if (trigger) {
        F32 toleranceHigh, toleranceLow;

        zSpecialTriggersTree::GetTolerance(trigger, toleranceLow, toleranceHigh);
        return FindAnyValid(position, &toleranceLow, &toleranceHigh, findClosestValid);
    }

    return FindAnyValid(position, NULL, NULL, findClosestValid);
}

bool zMeshPosition::FindAnyValid(const xVec3& position, const F32* overrideYLow, const F32* overrideYHigh)
{
    S32 count = xSTAssetCountByType('NGMS');

    mesh = zNavigationMesh::GetActiveNavMeshAsset();

    for (S32 subMesh = 0; subMesh < mesh->numSubMeshes; subMesh++) {
        for (S32 i = 0; i < mesh->subMeshes[subMesh].numTriangles; i++) {
            if (CheckInTriangle(position, subMesh, i, overrideYLow, overrideYHigh) == true) {
                currentSubMesh = subMesh;
                currentTriangle = i;
                currentPosition = position;
                CorrectHeight();
                mesh->CheckSubMeshExits(currentSubMesh, currentTriangle);
                return true;
            }
        }
    }

    mesh = NULL;
    return false;
}

bool zMeshPosition::CheckCrossEdge(const xVec3* v0, const xVec3* v1, const xVec3& startPos, const xVec3& endPos)
{
    F32 Ex = v1->x - v0->x, Ez = v1->z - v0->z;

    F32 edgeLen = xsqrt(Ex * Ex + Ez * Ez);
    F32 invEdgeLen = 1.0f / edgeLen;

    Ex *= invEdgeLen;
    Ez *= invEdgeLen;

    F32 Nx = -Ez, Nz = Ex;

    F32 startDistAbove = Nx * (startPos.x - v0->x) + Nz * (startPos.z - v0->z);

    if (startDistAbove > 0.01f) {
        return false;
    }

    if (startDistAbove > -0.01f) startDistAbove = -0.01f;

    F32 endDistAbove = Nx * (endPos.x - v0->x) + Nz * (endPos.z - v0->z);

    if (endDistAbove <= 0.01f) {
        return false;
    }

    if (endDistAbove < 0.01f) endDistAbove = 0.01f;

    F32 percent = -startDistAbove / (endDistAbove - startDistAbove);

    F32 Ix = startPos.x + percent * (endPos.x - startPos.x);
    F32 Iz = startPos.z + percent * (endPos.z - startPos.z);
    F32 along = Ex * (Ix - v0->x) + Ez * (Iz - v0->z);

    return along > -0.01f && along < 0.01f + edgeLen;
}

bool zMeshPosition::FindNeighborOnPath(const xVec3& startPos, const xVec3& endPos, S32 subMeshIndex, S32 triangle, S32& neighborTriangle)
{
    if (mesh == NULL) {
        return false;
    }
    if (subMeshIndex < 0 || subMeshIndex >= mesh->numSubMeshes) {
        return false;
    }

    const xNavigationMeshAssetSubMesh& subMesh = mesh->subMeshes[subMeshIndex];

    if (triangle < 0 || triangle >= subMesh.numTriangles) {
        return false;
    }

    const xNavigationMeshAssetSubMesh::Triangle& tri = subMesh.triangles[triangle];

    xVec3* vertices[3];
    vertices[0] = &subMesh.vertices[tri.a];
    vertices[1] = &subMesh.vertices[tri.b];
    vertices[2] = &subMesh.vertices[tri.c];

    for (S32 v0 = 2, v1 = 0; v1 < 3;) {
        if (CheckCrossEdge(vertices[v0], vertices[v1], startPos, endPos) == true) {
            neighborTriangle = subMesh.GetNeighbor(triangle, v0);
            return neighborTriangle != NO_TRIANGLE;
        }

        v0 = v1;
        v1++;
    }

    return false;
}

bool zMeshPosition::QuickCanMoveToPoint(const xVec3& position)
{
    if (!Valid()) {
        return false;
    }

    if (CheckInTriangle(position, currentSubMesh, currentTriangle, NULL, NULL) == true) {
        return true;
    }

    S32 testSubMesh = currentSubMesh;
    S32 testTriangle = currentTriangle;

    for (;;) {
        if (!FindNeighborOnPath(currentPosition, position, testSubMesh, testTriangle, testTriangle)) {
            break;
        }

        mesh->CheckSubMeshExits(testSubMesh, testTriangle);

        if (CheckInTriangle(position, testSubMesh, testTriangle, NULL, NULL) == true) {
            return true;
        }
    }

    return false;
}
