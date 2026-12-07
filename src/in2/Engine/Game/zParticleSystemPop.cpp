#include "xCommon.h"
#include "zParticleSystemPop.h"

#include "containers.h"
#include "xCam.h"
#include "xColor.h"
#include "xFont.h"
#include "xGlobals.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zParticleLocator.h"

enum
{
    MAX_LOCATORS_ACTIVE = 128
};

static zParticleLocator* sLocatorPool;
static S32 sLocatorsUsed;

zParticleGenerator* zParticleSystemPop::create_generator(zParticleAsset& asset)
{
    zParticleGeneratorPop* gen = new (eMemStaticType_0, eMemMgrTag_Particle) zParticleGeneratorPop;
    gen->create(*this, asset);
    return gen;
}

void zParticleSystemPop::scene_enter()
{
    batch_group.create();
    sLocatorPool = new (eMemStaticType_0, eMemMgrTag_Particle) zParticleLocator[MAX_LOCATORS_ACTIVE];
    sLocatorsUsed = 0;
}

void zParticleSystemPop::scene_exit()
{
    sLocatorPool = NULL;
    sLocatorsUsed = 0;
}

void zParticleSystemPop::update(F32 dt)
{
    update_generators<zParticleGeneratorPop>(dt);
}

S32 zParticleSystemPop::get_asset_size() const
{
    return sizeof(asset_data);
}

S32 zParticleSystemPop::update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void* context)
{
    FPTANK_BEGIN(pos_color_size_rot_uv2, apool);
    particle_instance* p = (particle_instance*)mem, *end = p + count;

    zParticleGeneratorPop& g = *(zParticleGeneratorPop*)context;

    asset_data& a = *(asset_data*)(g.asset + 1);
    F32 size = a.size;
    F32 lifetime = a.lifetime;
    F32 maxAlpha = a.maxAlpha;

    while (p != end) {
        p->age -= dt;
        if (p->age <= 0.0f) {
            end--;
            *p = *end;
            continue;
        }

        p->loc.AddScale(p->vel, dt);

        p->rotation += p->rotSpeed * dt;
        while (p->rotation >= M_PI)
            p->rotation -= 2.0f * M_PI;
        while (p->rotation < -M_PI)
            p->rotation += 2.0f * M_PI;

        xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, size) {
            FPTANK_NEXT(pos_color_size_rot_uv2);

            *pool_pos = p->loc;
            pool_size->assign(size, size);

            F32 alpha = maxAlpha * (p->age / lifetime);

            *pool_color = g_WHITE;
            pool_color->a = alpha;

            *pool_rot = p->rotation;

            F32 u = (p->flags & 0x4) ? 0.5f : 0.0f;
            F32 v = (p->flags & 0x8) ? 0.5f : 0.0f;
            F32 uOffset = (p->flags & 0x1) ? 0.5f : 0.0f;
            F32 vOffset = (p->flags & 0x2) ? 0.5f : 0.0f;
            pool_uv[0].assign(u + uOffset, v + vOffset);
            pool_uv[1].assign(0.5f - u + uOffset, 0.5f - v + vOffset);
        }

        p++;
    }

    FPTANK_END(pos_color_size_rot_uv2);
    return p - (particle_instance*)mem;
}

void zParticleGeneratorPop::update(F32 dt)
{
    if (!numLocators) {
        return;
    }

    for (S32 i = 0; i < numLocators; i++) {
        if (i == 0 && !attach_to) {
            continue;
        }

        zParticleLocator* locator = locators[i];
        locator->update(dt);

        xVec3 center;
        locator->get_center(center);
        if (xVec3DistFast(&center, &xglobals->cam->mat.pos) > asset->emitDistance) {
            continue;
        }

        const zParticleSystemPop::asset_data& a = *(zParticleSystemPop::asset_data*)(asset + 1);
        emitted += xParticleBatchRequest(batch_id, asset->rate * dt);
        S32 emit = emitted;

        if (emit <= 0)
            continue;

        emitted -= emit;

        F32 lifetime = a.lifetime;
        F32 drift = a.drift;
        F32 rotSpeed = a.rotSpeed;
        F32 gravity = -a.gravity;
        for (; emit > 0;) {
            U8* mem;
            S32 have = xParticleBatchEmit(batch_id, emit, &mem);
            if (!have)
                break;
            zParticleSystemPop::particle_instance* p = (zParticleSystemPop::particle_instance*)mem, *endp = p + have;
            locator->make_locations(p, sizeof(zParticleSystemPop::particle_instance), have, 0);

            for (; p != endp; p++) {
                xVec3& vel = p->vel;
                vel.Sub(p->loc, center);
                vel.safe_normalize(xVec3::m_UnitAxisY);
                vel.Scale(a.outVel);

                vel.x += drift * xrand_RandomBipolarUnitFloat();
                vel.z += drift * xrand_RandomBipolarUnitFloat();
                vel.y += gravity;

                p->age = lifetime;

                p->rotSpeed = rotSpeed * xrand_RandomBipolarUnitFloatWithGap(0.5f);
                p->rotation = 0.0f;

                p->flags = xrand_RandomInt32() & 0xF;
            }

            emit -= have;
        }
    }
}

void zParticleGeneratorPop::create(zParticleSystemPop& system, zParticleAsset& asset)
{
    zParticleGenerator::create(system, asset);
    this->system = &system;
    for (S32 i = 1; i < MAX_LOCATORS; i++)
        locators[i] = NULL;

    locators[0] = allocLocator();
    locators[0]->create();
    numLocators = 1;

    attach_to = get_attach_entity(asset);

    xParticleBatchSystem batch;
    batch.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
    batch.rs.texture = !asset.texture ? NULL : (RwTexture*)xSTFindAsset(asset.texture);
    batch.rs.src_blend = rwBLENDSRCALPHA;
    batch.rs.dst_blend = rwBLENDINVSRCALPHA;
    batch.rs.flags = ptank_pool::FLAG_ORDERED;
    batch.order_group = 'HOBO';
    batch.order_index = 1;
    batch.stride = sizeof(zParticleSystemPop::particle_instance);
    batch.update = zParticleSystemPop::update_particles;
    batch.context = this;

    batch_id = xPARTICLEBATCHGROUP_CREATE_SYSTEM_NAMED(system.batch_group, batch);

    const zParticleSystemPop::asset_data& a = *(zParticleSystemPop::asset_data*)(&asset + 1);

    reset();
}

void zParticleGeneratorPop::reset()
{
    emitted = 0.0f;

    locators[0]->restart();

    deactivate(NULL);
    zParticleGenerator::reset();
    if (flags & FLAG_ON) {
        locators[0]->activate(*asset, attach_to);
        resume();
    }
}

zParticleLocator* allocLocator()
{
    zParticleLocator* locator = sLocatorPool + sLocatorsUsed;

    sLocatorsUsed++;
    return locator;
}

void freeLocator(zParticleLocator* locator)
{
    sLocatorsUsed--;
    zParticleLocator* tailLocator = sLocatorPool + sLocatorsUsed;
    if (locator != tailLocator) {
        // BUG: pointers to the moved tail go stale
        *locator = *tailLocator;
    }
}

void zParticleGeneratorPop::activate(xEnt* ent)
{
    zParticleGenerator::activate();
    if (ent) {
        activateEnt(ent);
    }
    else if (locators[0]) {
        if (!locators[0]->activate(*asset, attach_to))
            deactivate(ent);
    }
}

void zParticleGeneratorPop::activateEnt(xEnt* ent)
{
    zParticleLocator* locator = allocLocator();
    locators[numLocators++] = locator;
    locator->create();

    if (!locator->activate(*asset, ent))
        deactivateEnt(ent);
}

void zParticleGeneratorPop::deactivate(xEnt* ent)
{
    if (ent) {
        deactivateEnt(ent);
    } else {
        locators[0]->deactivate();
        for (S32 i = 1; i < numLocators; i++) {
            zParticleLocator* locator = locators[i];
            locator->deactivate();
            freeLocator(locator);
            locators[i] = NULL;
        }
        numLocators = 1;
        zParticleGenerator::deactivate();
    }
}

void zParticleGeneratorPop::deactivateEnt(xEnt* ent)
{
    S32 i;
    for (i = 1; i < numLocators; i++) {
        if (locators[i]->ent == ent)
            break;
    }

    if (i == numLocators) {
        return;
    }

    zParticleLocator* locator = locators[i];
    locator->deactivate();
    freeLocator(locator);
    if (i != numLocators)
        locators[i] = locators[numLocators - 1];
    locators[numLocators - 1] = NULL;
    numLocators--;

    zParticleLocator* tailLocator = sLocatorPool + sLocatorsUsed;
    if (locator != tailLocator) {
        *locator = *tailLocator;
    }
}
