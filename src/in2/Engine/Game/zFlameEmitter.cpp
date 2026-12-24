#include "xCommon.h"
#include "zFlameEmitter.h"

#include "containers.h"
#include "xDebugTweak.h"
#include "xDynAsset.h"
#include "xEnt.h"
#include "xFont.h"
#include "xMath.h"
#include "xPad.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "zBase.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zScene.h"

#include <string.h>

struct zFlameEmitter::asset_type : xDynAsset
{
    // flags
    enum
    {
        FLAG_GROUND = 0x1,
        FLAG_VISIBLE = 0x2,
        FLAG_DRAW_GROUND = 0x4,
        FLAG_DRAW_SHORT = 0x8
    };

    U32 flags;
    xVec3 loc;
    xVec3 dir;
    xVec3 scale;
    F32 heat_random;
    F32 damage;
    F32 damageBoxHeightRatio;
    F32 knockback;
    U32 soundID;
    U32 driverID;
};

namespace {
    namespace tweak {
        xTWEAKABLE F32 rand_offset = 0.0f;
        xTWEAKABLE F32 oscil_rate = 0.5f;
    }
}

void zFlameEmitter::load(const asset_type& a)
{
    memset(this, 0, sizeof(*this));
    xBaseInit(this, &a);
    baseType = eBaseTypeFlameEmitter;
    asset = &a;
    eventFunc = cb_dispatch;
    if (linkCount > 0) link = (xLinkAsset*)(&a + 1);

    refresh_mat();
    refresh_properties();

    flames_size = 0;
    flags = 0;
    sound_group = xSndMgrGetSoundGroup(asset->soundID);
    sound_playing = XSNDMGR_INVALID_SND_HANDLE;

    debug_init();
}

void zFlameEmitter::reset()
{
    if (asset->flags & asset_type::FLAG_VISIBLE)
        show();
    else
        hide();
}

void zFlameEmitter::hide()
{
    if (flags & FLAG_ON) {
        destroy_flames();
        flags &= ~FLAG_ON;
    }
}

void zFlameEmitter::show()
{
    if (!(flags & FLAG_ON)) {
        create_flames(0);
        flags |= FLAG_ON;
    }
}

void zFlameEmitter::spawn()
{
    if (!(flags & FLAG_ON)) {
        create_flames(k_ZFIRE_SPAWN_BLAST);
        flags |= FLAG_ON;
    }
}

void zFlameEmitter::kill(F32)
{
    if (flags & FLAG_ON) {
        destroy_flames();
        flags &= ~FLAG_ON;
    }
}

void zFlameEmitter::update(F32 dt)
{
    oscil += xrmod(dt * (2.0f * M_PI * tweak::oscil_rate));

    if (props.driver)
        xMat4x3ToWorld(&mat.pos, &props.driver->frame->mat, &driverOffset);
}

void zFlameEmitter::render()
{
    debug_render();
}

void zFlameEmitter::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((zFlameEmitter&)data).load((asset_type&)asset);
}

void zFlameEmitter::get_bounding_box(xBox& box) const
{
    xBox obb;
    obb.lower = obb.upper = asset->scale;
    obb.lower *= -0.5f;
    obb.upper *= 0.5f;
    xBoxInitBoundOBB(&box, &obb, &mat);
}

void zFlameEmitter::scene_enter()
{
}

void zFlameEmitter::scene_exit()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->destroy();

    xTWEAK_REMOVE("Widgets|Flame Emitter");
}

void zFlameEmitter::setup_all()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->setup();
}

void zFlameEmitter::update_all(F32 dt)
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->update(dt);
}

void zFlameEmitter::render_all()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->render();
}

void zFlameEmitter::fire_reset()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->dump_flames();
}

void zFlameEmitter::refresh_mat()
{
    xMat3x3Euler(&mat, &asset->dir);
    mat.pos = asset->loc;
    mat.pos.AddScale(mat.up, 0.5f * asset->scale.y);
}

void zFlameEmitter::refresh_properties()
{
    props.damage = asset->damage;
    props.knockback = asset->knockback;
    props.heat_magnify = 1.0f;
    props.height = asset->scale.y;

    xBox box;
    box.lower = box.upper = asset->scale;
    box.lower *= -0.5f;
    box.upper *= 0.5f;
    box.upper.y -= (1.0f - asset->damageBoxHeightRatio) * asset->scale.y;
    xBoundFromOBB(props.damageBound, box, &mat);
}

void zFlameEmitter::setup()
{
    flames = NULL;
    flames_size = 0;
    flames_allocated = -1;
    reset();
}

void zFlameEmitter::destroy()
{
    hide();
}

void zFlameEmitter::create_flames(S32 flags)
{
    if (!zFire::enabled()) return;

    F32 radius, width;
    S32 ux, uz;

    if (asset->scale.x < asset->scale.z) {
        width = range_limit(asset->scale.x, 1.0f, 5.0f);
        radius = 0.5f * width;
        ux = 1;
        uz = (S32)(asset->scale.z / width);
        if (uz < 1) uz = 1;
    } else {
        width = range_limit(asset->scale.z, 1.0f, 5.0f);
        radius = 0.5f * width;
        ux = (S32)(asset->scale.x / width);
        uz = 1;
        if (ux < 1) ux = 1;
    }

    flames_size = ux * uz;

    if (flames_allocated >= 0) {
        if (flames_size > flames_allocated)
            flames_size = flames_allocated;
    } else {
        flames_allocated = flames_size;
        flames = new (eMemStaticType_0, eMemMgrTag_Flame) zFire::handle[flames_allocated];
    }

    if (flames_size <= 0)
        return;

    zFire::spawn_data sd = { k_ZFIRE_PERSISTENT | k_ZFIRE_INFINITE_FUEL | k_ZFIRE_CHECK_DESTRUCTIBLES | flags, { 0.0f, 0.0f, 0.0f }, mat.up, radius, 0.0f, 0.0f, 0.0f, &props };
    sd.flags |= k_ZFIRE_NO_WARP;

    if (asset->flags & asset_type::FLAG_GROUND)
        sd.flags |= k_ZFIRE_GROUND;
    if (~asset->flags & asset_type::FLAG_DRAW_GROUND)
        sd.flags |= k_ZFIRE_NO_DRAW_GROUND;
    if (~asset->flags & asset_type::FLAG_DRAW_SHORT)
        sd.flags |= k_ZFIRE_NO_DRAW_SHORT;

    if (asset->driverID) {
        props.driver = (xEnt*)zSceneFindObject(asset->driverID);
        if (props.driver) {
            sd.flags |= k_ZFIRE_DRIVEN;
            xMat4x3ToLocal(&driverOffset, &props.driver->frame->mat, &mat.pos);
        }
    }
    const xVec3& center = asset->loc;
    xVec3 dx = { mat.right.x * width, mat.right.y * width, mat.right.z * width };
    xVec3 dz = { mat.at.x * width, mat.at.y * width, mat.at.z * width };
    F32 hx = 0.5f * (ux - 1), hz = 0.5f * (uz - 1);
    const F32 rr = width * tweak::rand_offset;
    xVec3 corner = { center.x - dx.x * hx - dz.x * hz, center.y - dx.y * hx - dz.y * hz, center.z - dx.z * hx - dz.z * hz };
    zFire::handle* flame = flames;
    zFire::handle* const end_flame = flames + flames_allocated;

    for (U32 ix = 0; ix < ux; ix++) {
        xVec3 v = corner;
        for (U32 iz = 0; iz < uz; iz++) {
            sd.loc = v;
            sd.loc.AddScale(mat.right, rr * (xurand() - 0.5f));
            sd.loc.AddScale(mat.at, rr * (xurand() - 0.5f));
            *flame = zFire::emit(sd);
            if (flame->valid()) {
                flame++;
                if (flame == end_flame)
                    goto done;
            }
            v += dz;
        }
        corner += dx;
    }
done:
    flames_size = flame - flames;
    start_flames_sound();
}

void zFlameEmitter::destroy_flames()
{
    if (!zFire::enabled())
        return;
    if (flames) {
        zFire::handle* flame = flames;
        zFire::handle* end_flame = flame + flames_size;
        for (; flame != end_flame; flame++)
            zFire::destroy(*flame);
    }
    flames_size = 0;
    end_flames_sound();
}

void zFlameEmitter::dump_flames()
{
    if (flags & FLAG_ON) {
        flags &= ~FLAG_ON;
        flames_size = 0;
        end_flames_sound();
    }
}

void zFlameEmitter::start_flames_sound()
{
    if (!(flags & FLAG_ON)) {
        if (sound_group != ISND_INVALID_SND_GROUP_HANDLE)
            sound_playing = xSndMgrPlay(sound_group, 0, &mat.pos);
    }
}

void zFlameEmitter::end_flames_sound()
{
    if (flags & FLAG_ON) {
        if (sound_group != ISND_INVALID_SND_GROUP_HANDLE) {
            if (xSndMgrIsPlaying(sound_playing))
                xSndMgrStop(sound_playing);
        }
    }
}

void zFlameEmitter::cb_dispatch(xBase*, xBase* to, U32 event, const F32* argf, xBase*, U32)
{
    zFlameEmitter& e = *(zFlameEmitter*)to;

    switch (event) {
    case eEventEnable:
        xBaseEnable(to);
        break;
    case eEventDisable:
        xBaseDisable(to);
        break;
    case eEventReset:
        e.reset();
        break;
    case eEventInvisible:
    case eEventFastInvisible:
        e.hide();
        break;
    case eEventVisible:
    case eEventFastVisible:
        e.show();
        break;
    case eEventOn:
        e.spawn();
        break;
    case eEventOff:
        e.kill(argf[0]);
        break;
    }
}
