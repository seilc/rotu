#ifndef ZNPCNAVIGATION_H
#define ZNPCNAVIGATION_H

#include "zMeshCircle.h"

class zMeshPosition;

namespace zNPC {
class zNPCCommon;
}

class zNPCNavigate
{
    F32 stuck_timer;
    bool dpos_apply;
    bool reported_stuck;
    bool stuck;
    bool arrived;
    bool destination_off_mesh;
    zMeshPosition* meshPosition;
    zNPC::zNPCCommon* npc;
    zMeshCircle my_circle;
    zMeshCircle* currentThreatCircle;
    const xVec3* last_destination;
    bool move_away;

public:
    zNPCNavigate(zNPC::zNPCCommon* npc);

    void reset();
    bool PickRandomPos(const xVec3& centerPos, F32 innerRadius, F32 outerRadius, xVec3& pointOnMesh) const;
    bool GetClosestPosition(const xVec3& anyPosition, xVec3& pointOnMesh);
    bool findChangedNavMesh();
    void collide(F32 dt);
    bool IsStuck() const;
    bool HasNavmesh() const;
    void apply_dpos(F32 dt);
    void remove();
    bool add();
    void GetDirection(const xVec3& destination, F32, xVec3& direction);
    void update_stuck(F32 dt);
    void InvalidateMeshPosition();

    bool have_arrived() const { return arrived; }

    void set_arrived(bool we_have_arrived)
    {
        arrived = we_have_arrived;
    }

    zMeshCircle* get_circle() { return &my_circle; }
    zMeshCircle* get_current_threat() const { return currentThreatCircle; }

    void dont_apply_dpos() { dpos_apply = false; }

    void reset_stuck()
    {
        stuck = reported_stuck = false;
        stuck_timer = 0.0f;
    }

    void set_destination(const xVec3& destination)
    {
        last_destination = &destination;
    }

    // UNUSED: needed to match (speculative code)
    const xVec3& get_destination() { return *last_destination; }

    void set_move_away(bool should_move_away)
    {
        move_away = should_move_away;
    }

    // UNUSED: needed to match (speculative code)
    bool get_move_away() { return move_away; }

    zMeshPosition& GetMeshPosition() { return *meshPosition; }
};

#endif
