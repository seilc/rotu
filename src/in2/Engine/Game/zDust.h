#ifndef ZDUST_H
#define ZDUST_H

#include "types.h"

class zDustRingEmitter
{
public:
    enum { MAX_ACTIVE = 8 };

    static void scene_enter();
    static void reset_all();
    static void update_all(F32 dt);

private:
    struct activity_data;

    static activity_data* activities;
    static S32 activities_used;
};

void zDustSceneEnter();
void zDustReset();
void zDustUpdate(F32 dt);
void zDustRender();

#endif
