#ifndef ZDUST_H
#define ZDUST_H

#include "types.h"

class zDustRingEmitter
{
public:
    enum { MAX_ACTIVE = 8 };

    struct config_type
    {
        F32 radius_inner;
        F32 radius_outer;
        F32 intensity;
        F32 alpha;
        F32 rate_scale;
    };

    static void scene_enter();
    static void reset_all();
    static void update_all(F32 dt);

private:
    struct activity_data;

    static activity_data* activities;
    static S32 activities_used;

    const config_type* cfg;
    activity_data* data;
};

void zDustSceneEnter();
void zDustReset();
void zDustUpdate(F32 dt);
void zDustRender();

#endif
