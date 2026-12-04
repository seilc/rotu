#ifndef ZPARTICLEFXCOMMON_H
#define ZPARTICLEFXCOMMON_H

#include "xMath.h"
#include "xMath2.h"
#include "xMath3.h"
#include "xPtankPool.h"

class zParticleBase
{
public:
    xVec3 position;
    F32 radius;

    void update_position(F32) {}
    void update_radius(F32) {}
};

template <class PoolT, class Base>
class zParticlePoolType : public Base
{
public:
    typedef PoolT pool_type;

    void update_render(pool_type* pool)
    {
        *pool->pos = position;
        pool->size->assign(radius);
    }

    void update_uv(F32, pool_type*) {}
};

template <class Base>
class zParticleRadiusConst : public Base
{
};

template <class Base>
class zParticleRadiusPercent : public Base
{
public:
    F32 radius_start;
    F32 radius_delta;

    void update_radius(F32 percent)
    {
        radius = radius_delta * percent + radius_start;
    }
};

template <class Base>
class zParticleColorWhiteFadeOut : public Base
{
public:
    void update_render(typename Base::pool_type* pool)
    {
        pool->color->r = 0xFF;
        pool->color->g = 0xFF;
        pool->color->b = 0xFF;
        pool->color->a = (U8)(255.0f * (1.0f - time_elapsed / lifetime));
        Base::update_render(pool);
    }
};

template <class Base>
class zParticleColorWhiteOpaque : public Base
{
public:
    void update_render(typename Base::pool_type* pool)
    {
        pool->color->r = 0xFF;
        pool->color->g = 0xFF;
        pool->color->b = 0xFF;
        pool->color->a = 0xFF;
        Base::update_render(pool);
    }
};

template <class Base>
class zParticleColorToBlackFadeOut : public Base
{
public:
    F32 initial_color;
    F32 initial_alpha;

    void update_render(typename Base::pool_type* pool)
    {
        F32 percent = 1.0f - time_elapsed / lifetime;

        pool->color->r = (U8)(initial_color * percent);
        pool->color->g = pool->color->r;
        pool->color->b = pool->color->r;
        pool->color->a = (U8)(initial_alpha * percent);
        Base::update_render(pool);
    }
};

template <class Base>
class zParticleMoverLinearDecel : public Base
{
public:
    xVec3 start;
    xVec3 dir;
    F32 time_elapsed;
    F32 lifetime;
    F32 A;
    F32 B;

    bool update_position(F32 dt)
    {
        time_elapsed += dt;

        if (time_elapsed > lifetime) {
            return true;
        }

        position.AddScale(start, dir, time_elapsed * (B * xsqr(time_elapsed) + A));

        update_radius(time_elapsed / lifetime);

        Base::update_position(dt);

        return false;
    }
};

template <class Base>
class zParticleMoverLinearVel : public Base
{
public:
    xVec3 start;
    xVec3 velocity;
    F32 time_elapsed;
    F32 lifetime;

    bool update_position(F32 dt)
    {
        time_elapsed += dt;

        if (time_elapsed > lifetime) {
            return true;
        }

        position.AddScale(start, velocity, time_elapsed);

        update_radius(time_elapsed / lifetime);

        Base::update_position(dt);

        return false;
    }
};

template <class Base>
class zParticleMoverGravity : public Base
{
public:
    xVec3 start;
    xVec3 vel0;
    F32 time_elapsed;
    F32 lifetime;
    F32 A;

    bool update_position(F32 dt)
    {
        time_elapsed += dt;

        if (time_elapsed > lifetime) {
            return true;
        }

        position.x = vel0.x * time_elapsed + start.x;
        position.z = vel0.z * time_elapsed + start.z;
        position.y = time_elapsed * (A * time_elapsed + vel0.y) + start.y;

        update_radius(time_elapsed / lifetime);

        Base::update_position(dt);

        return false;
    }
};

template <class Base>
class zParticleEmitterConeSurface : public Base
{
};

template <class Base>
class zParticleEmitterConeVolume : public Base
{
};

template <S32 TILES_U, S32 TILES_V, class Base>
class zParticleUVStaticTile : public Base
{
public:
    F32 u;
    F32 v;

    void update_uv(F32, typename Base::pool_type* pool)
    {
        pool->uv[0].assign(u, v);
        pool->uv[1].assign(u + 1.0f / TILES_U, v + 1.0f / TILES_V);
    }
};

void zParticleFXCommon_SceneInit();

#endif
