#ifndef ZMESHPOSITION_H
#define ZMESHPOSITION_H

#include "xMath2.h"
#include "xVec3.h"

class xNavigationMeshAsset;

class zMeshPosition
{
    xNavigationMeshAsset* mesh;
    S32 currentSubMesh;
    S32 currentTriangle;
    xVec3 currentPosition;

public:
    zMeshPosition();

    bool Valid() const;
    S32 GetPortal(const zMeshPosition& destination, xVec2* portal, F32 radius) const;
    S32 GetPortal(const zMeshPosition& destination, xVec3* portal, F32 radius) const;
    static void GetClosestPosition(const xVec3& pos, zMeshPosition& result);
    void GetClosestPosition(zMeshPosition& result) const;
    void AdvanceThroughPortal(S32 side);
    void AdvanceThroughPortal(S32 side, const xVec3& newPos);
    bool UpdatePositionAutoY(const xVec3& newPos, U16 entFilter = 0x400);
    bool FindAnyValidAutoY(const xVec3& position, U16 entFilter, bool findClosestValid);
    bool QuickCanMoveToPoint(const xVec3& position);

    xNavigationMeshAsset* GetMesh() const { return mesh; }

    const xVec3& GetPoint() const { return currentPosition; }

    void GetPoint2D(xVec2& position) const
    {
        position.x = currentPosition.x;
        position.y = currentPosition.z;
    }
};

#endif
