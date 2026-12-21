#include "xCommon.h"
#include "zCineFXShared.h"

#include "xMath.h"
#include "xParEmitterType.h"
#include "xParGroup.h"
#include "xParSys.h"
#include "zGlobals.h"
#include "zParEmitter.h"

void zCinFX_EntityBonePar_AR(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic* model, RwMatrix* animMat,
                             U32 animIndex, U32, U32&)
{
    if (animIndex != fxrec->index.idx_anim)
        return;

    zCinFX_clamp_bone_index(&fxrec->index.idx_bone, model);

    F32 dt = globals.update_dt;
    xParEmitter* pe = fxrec->fxdata.pardata.emitter;
    if (!pe)
        return;
    xParEmitterAsset* a = pe->tasset;
    xParEmitterPropsAsset* prop = pe->prop;
    xParSys* ps = pe->parSys;
    if (!ps)
        return;
    xParGroup* g = ps->group;
    if (!g)
        return;
    if (a->emit_type != eParRegionEntBone)
        return;

    pe->rate_time += dt;
    S32 rate_has_elapsed = pe->rate_time > prop->rate.freq;

    if (prop->rate.freq == 0.0f)
        pe->rate_time = 0.0f;
    while (pe->rate_time > prop->rate.freq)
        pe->rate_time -= prop->rate.freq;

    F32 rate = xParInterpCompute(pe->rate_mode, &prop->rate, pe->rate_time, rate_has_elapsed,
                                 pe->rate);

    pe->rate = rate;

    pe->rate_fraction += rate * dt;
    pe->rate_fraction_cull += rate * dt;

    S32 count = std::floorf(pe->rate_fraction);
    if (count <= 0)
        return;
    pe->rate_fraction -= count;

    if (ps->tasset->maxPar) {
        if (g->m_num_of_particles >= ps->tasset->maxPar)
            return;
        if (ps->group->m_num_of_particles + count >= ps->tasset->maxPar)
            count = ps->tasset->maxPar - ps->group->m_num_of_particles;
    }

    F32 life = prop->life.val[0];
    F32 size_birth = prop->size_birth.val[0];
    F32 size_death = prop->size_death.val[0];
    xMat4x3 bone_mat;
    zCinFX_get_bone_matrix(bone_mat, animMat, fxrec->index.idx_bone);
    xVec3 oldloc = fxrec->basic.pos_B[0], loc, vel;
    xParEmitterTransformEntBone(loc, vel, *a, bone_mat);
    fxrec->basic.pos_B[0] = loc;
    vel *= dt;
    xVec3 add_vel;
    if (pe->emit_flags & k_XPAREMITTER_ATTACH_VELOCITY) {
        add_vel.Sub(loc, oldloc);

        if (add_vel.length2() > xsqr(5.0f)) add_vel = 0.0f;
    } else {
        add_vel = 0.0f;
    }

    for (S32 i = 0; i < count; i++) {
        xPar* p = xParGroupAddPar(ps->group);
        if (!p)
            return;

        life = xParInterpCompute(prop->life.interp, &prop->life, pe->rate_time);

        size_birth = xParInterpCompute(prop->size_birth.interp, &prop->size_birth, pe->rate_time);

        size_death = xParInterpCompute(prop->size_death.interp, &prop->size_death, pe->rate_time);

        p->m_lifetime = life;
        p->totalLifespan = life;
        p->m_size = size_birth;
        p->m_sizeVel = (size_death - size_birth) / life;

        p->m_flag = 0;

        p->m_rotdeg[0] = pe->rot[0];
        p->m_rotdeg[1] = pe->rot[1];
        p->m_rotdeg[2] = pe->rot[2];

        for (S32 c = 0; c < 4; c++) {
            F32 fc1 = xParInterpCompute(prop->color_birth[c].interp, &prop->color_birth[c],
                                        pe->rate_time);

            F32 fc2 = xParInterpCompute(prop->color_death[c].interp, &prop->color_death[c],
                                        pe->rate_time);

            p->m_cfl[c] = fc1;
            p->m_c[c] = fc1;
            p->m_cvel[c] = (fc2 - fc1) / life;
        }

        p->m_pos = loc;

        xParEmitterEmitSetTexIdxs(p, ps);

        p->m_vel = vel;
        xParEmitterEmitEntBone(p, a, dt, bone_mat);
        p->m_vel += add_vel;
    }
}
