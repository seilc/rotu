#ifndef ZPARTICLESYSTEMPOP_H
#define ZPARTICLESYSTEMPOP_H

#include "xParticleBatch.h"
#include "zParticleGenerator.h"

class zParticleLocator;
struct zParticleGeneratorPop;

class zParticleSystemPop : public zParticleSystem
{
    xParticleBatchGroup batch_group;

public:
    struct particle_instance
    {
        xVec3 loc;
        F32 age;
        xVec3 vel;
        U32 flags;
        F32 rotation;
        F32 rotSpeed;
        F32 pad[2];
    };

    struct asset_data
    {
        F32 gravity;
        F32 drift;
        F32 outVel;
        F32 size;
        F32 rotSpeed;
        F32 lifetime;
        F32 maxAlpha;
    };

    zParticleSystemPop() : zPARTICLESYSTEM(zParticleAsset::SYSTEM_POP, NEED_SCENE_ENTER | NEED_RESET | NEED_UPDATE) {}

    virtual zParticleGenerator* create_generator(zParticleAsset& asset);
    virtual void scene_enter();
    virtual void scene_exit();
    virtual void update(F32 dt);
    virtual S32 get_asset_size() const;
    static S32 update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void* context);

    friend struct zParticleGeneratorPop;
};

struct zParticleGeneratorPop : zParticleGenerator
{
    static const S32 MAX_LOCATORS = 40;

    void update(F32 dt);
    void create(zParticleSystemPop& system, zParticleAsset& asset);
    virtual void reset();
    virtual void activate(xEnt* ent);
    void activateEnt(xEnt* ent);
    virtual void deactivate(xEnt* ent);
    void deactivateEnt(xEnt* ent);

protected:
    zParticleSystemPop* system;
    xEnt* attach_to;
    F32 emitted;
    zParticleLocator* locators[MAX_LOCATORS];
    S32 numLocators;
    S32 batch_id;

    friend class zParticleSystemPop;
};

zParticleLocator* allocLocator();
void freeLocator(zParticleLocator* locator);

#endif
