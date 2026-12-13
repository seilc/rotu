#include "xCommon.h"
#include "zDust.h"

#include "xCam.h"
#include "xDebugTweak.h"
#include "xEnt.h"
#include "xFont.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zPlayer.h"

#define RING_CHAINS 2 // GUESSED NAME

struct zDustRingEmitter::activity_data
{
    zDustRingEmitter* owner;
    F32 emitted[RING_CHAINS];
    F32 intensity_min;
    F32 intensity_delta;
    U8 alpha;
    U8 pad1;
    U8 pad2;
    U8 pad3;
};

namespace
{
    S32 update_dust_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*);
    S32 update_dust_particles_uv2(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*);

    namespace tweak
    {
        namespace ring
        {
            xTWEAKABLE F32 vel_decay = 3.0f;
            xTWEAKABLE F32 base_alpha = 1.0f;
            xTWEAKABLE F32 alpha_coeff1 = 17.77778f;
            xTWEAKABLE F32 alpha_coeff2 = -30.66667f;
            xTWEAKABLE F32 alpha_coeff3 = 12.88889f;
        } // namespace ring

        namespace dirt
        {
            xTWEAKABLE U32 texture = HASH_fx_bot_dust;
            S32 texture_rows = 2;
            S32 texture_columns = 2;
        } // namespace dirt

        void add_tweaks() {}
    } // namespace tweak

    struct dust_particle
    {
        xVec3 loc;
        F32 size;
        xVec3 vel;
        F32 rot;
        F32 age;
        F32 age_rate;
        F32 dsize;
        xColor color;
        F32 rot_vel;
        const xVec2* uv;
        F32 pad1;
        F32 pad2;
    };

    S32 dirt_system_id;
    F32 ring_vel_decay;
    xVec2* dirt_uvs;
    bool refreshed_ring_chains;
    F32 ring_chain_ang[RING_CHAINS];

    void set_uv_frames(xVec2* uv, S32 rows, S32 columns)
    {
        F32 du = 1.0f / columns, dv = 1.0f / rows, v = 0.0f;

        for (S32 row = 0; row < rows; row++, v += dv) {
            F32 u = 0.0f;

            for (S32 col = 0; col < columns; col++, u += du) {
                uv->assign(u, v);
                uv++;
                uv->assign(u + du, v + dv);
                uv++;
            }
        }
    }

    void create_dirt_system()
    {
        S32 uvpairs = tweak::dirt::texture_rows * tweak::dirt::texture_columns;

        dirt_uvs = (xVec2*)xMEMALLOC(uvpairs * sizeof(xVec2) * 2, 0);
        set_uv_frames(dirt_uvs, tweak::dirt::texture_rows, tweak::dirt::texture_columns);

        RwTexture* dirt_texture = !tweak::dirt::texture ? NULL : (RwTexture*)xSTFindAsset(tweak::dirt::texture);

        xParticleBatchSystem system;
        system.pool_type = uvpairs == 1 ? PGT_POS_COLOR_SIZE_ROT : PGT_POS_COLOR_SIZE_ROT_UV2;
        system.rs.texture = dirt_texture;
        system.rs.src_blend = rwBLENDSRCALPHA;
        system.rs.dst_blend = rwBLENDINVSRCALPHA;
        system.rs.flags = 0;
        system.order_group = 0;
        system.order_index = 0;
        system.stride = sizeof(dust_particle);
        system.update = uvpairs == 1 ? update_dust_particles : update_dust_particles_uv2;
        system.context = NULL;
        dirt_system_id = xPARTICLEBATCHADDSYSTEM(system);
    }

    S32 update_dust_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)apool;
        F32 vel_decay = ring_vel_decay;

        F32 max_alpha = 255.0f * tweak::ring::base_alpha;
        F32 a1 = tweak::ring::alpha_coeff1;
        F32 a2 = tweak::ring::alpha_coeff2;
        F32 a3 = tweak::ring::alpha_coeff3;

        dust_particle* p = (dust_particle*)mem, *end = p + count;

        while (p != end) {
            p->age += p->age_rate * dt;

            if (p->age >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->size += p->dsize * dt;
            F32 hsize = 0.5f * p->size;

            p->vel *= vel_decay;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt + hsize;
            p->loc.z += p->vel.z * dt;
            p->rot += p->rot_vel * (1.0f - p->age) * dt;
            if (p->rot > M_PI)
                p->rot -= 2.0f * M_PI;
            else if (p->rot < -M_PI)
                p->rot += 2.0f * M_PI;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                F32 t1 = p->age, t2 = t1 * t1, t3 = t1 * t2;

                *(U32*)pool.color = *(U32*)&p->color;
                F32 alpha = a1 * t1 + a2 * t2 + a3 * t3;
                if (alpha < 0.0f)
                    pool.color->a = 0;
                else if (alpha < 1.0f)
                    pool.color->a = alpha * p->color.a + 0.5f;

                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
                pool.SetRot(p->rot);
            }

            p->loc.y -= hsize;
            p++;
        }

        return end - (dust_particle*)mem;
    }

    S32 update_dust_particles_uv2(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)apool;
        F32 vel_decay = ring_vel_decay;

        F32 max_alpha = 255.0f * tweak::ring::base_alpha;
        F32 a1 = tweak::ring::alpha_coeff1;
        F32 a2 = tweak::ring::alpha_coeff2;
        F32 a3 = tweak::ring::alpha_coeff3;

        dust_particle* p = (dust_particle*)mem, *end = p + count;

        while (p != end) {
            p->age += p->age_rate * dt;

            if (p->age >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->size += p->dsize * dt;
            F32 hsize = 0.5f * p->size;

            p->vel *= vel_decay;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt + hsize;
            p->loc.z += p->vel.z * dt;
            p->rot += p->rot_vel * (1.0f - p->age) * dt;
            if (p->rot > M_PI)
                p->rot -= 2.0f * M_PI;
            else if (p->rot < -M_PI)
                p->rot += 2.0f * M_PI;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                F32 t1 = p->age, t2 = t1 * t1, t3 = t1 * t2;

                *(U32*)pool.color = *(U32*)&p->color;
                F32 alpha = a1 * t1 + a2 * t2 + a3 * t3;
                if (alpha < 0.0f)
                    pool.color->a = 0;
                else if (alpha < 1.0f)
                    pool.color->a = alpha * p->color.a + 0.5f;

                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
                *pool.rot = p->rot;

                pool.uv[0] = p->uv[0];
                pool.uv[1] = p->uv[1];
            }

            p->loc.y -= hsize;
            p++;
        }

        return end - (dust_particle*)mem;
    }

    void reset_ring_chains()
    {
        for (S32 i = 0; i < RING_CHAINS; i++)
            ring_chain_ang[i] = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();

        refreshed_ring_chains = false;
    }
} // namespace

void zDustSceneEnter()
{
    create_dirt_system();

    zDustRingEmitter::scene_enter();

    zDustReset();

    tweak::add_tweaks();
}

void zDustReset()
{
    reset_ring_chains();

    zDustRingEmitter::reset_all();
}

void zDustUpdate(F32 dt)
{
    zDustRingEmitter::update_all(dt);
}

void zDustRender()
{
    refreshed_ring_chains = false;
}

S32 zDustRingEmitter::activities_used;
zDustRingEmitter::activity_data* zDustRingEmitter::activities;

void zDustRingEmitter::scene_enter()
{
    activities = new (eMemStaticType_0, eMemMgrTag_Particle, 0) activity_data[MAX_ACTIVE];
    activities_used = 0;
}

void zDustRingEmitter::reset_all()
{
    // BUG: clears activities_used before the loop
    activities_used = 0;
    activity_data* act = activities, * const end_act = act + activities_used;

    for (; act != end_act; act++)
        act->owner = NULL;
}

void zDustRingEmitter::update_all(F32 dt)
{
    ring_vel_decay = xexp(-tweak::ring::vel_decay * dt);
}
