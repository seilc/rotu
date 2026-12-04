#ifndef ZNPCBASEIN2_H
#define ZNPCBASEIN2_H

#include "xEnt.h"
#include "zNPCAsset.h"
#include "zNPC.h"
#include "zAnimFx.h"

namespace zNPC {

class zNPCBase : public xEnt
{
protected:
    zNPCInstance* inst;

public:
    virtual void change_instance(zNPCInstance* new_inst);
    virtual ~zNPCBase();
    virtual void init(zNPCInstance* init_inst);
    virtual void timestep(xScene* xscn, F32 dt);
    virtual void activate();
    virtual void deactivate();
    virtual void preupdate(F32 dt);
    virtual void reset();
    virtual void update_bounds();
    virtual void scene_setup();
    virtual void render_npc();
    virtual void render_npc_freezing();
    virtual void render_extra();
    virtual void post_render_cleanup();
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    virtual U32 get_throw_anim_code();
    virtual F32 get_shadow_strength();
    virtual xSndHandle play_sound(zAnimFxSoundGroup*) { return XSNDMGR_INVALID_SND_HANDLE; }
    virtual void destroy();
    virtual void kill();

    U32 get_type() const { return inst->get_type(); }
    zNPCInstance* get_instance() const { return inst; }

    virtual void set_instance(zNPCInstance* inPtr);
    virtual bool CanBeTargeted();
    virtual void ExitingSpawnState();
    virtual void ProjectileCollisionOn();
    virtual void ProjectileCollisionOff();
    virtual void PastUpdateDistCleanup();
    virtual void VisibilityCullCleanup();
};

}

#endif
