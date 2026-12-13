#include "xCommon.h"
#include "zCineFX.h"

#include "xCutscene.h"
#include "xFX.h"
#include "xPad.h"
#include "xString.h"
#include "xstransvc.h"
#include "zCineFXShared.h"
#include "zCineFXTableSceneB111.h"
#include "zCineFXTableSceneB211.h"
#include "zCineFXTableSceneB212.h"
#include "zCineFXTableSceneB312.h"
#include "zCineFXTableSceneCC12.h"
#include "zCineFXTableSceneDD12.h"
#include "zCineFXTableSceneDD13.h"
#include "zCineFXTableSceneMM12.h"
#include "zCineFXTableSceneMT13.h"
#include "zCineFXTableSceneRF11.h"
#include "zCineFXTableSceneRF13.h"
#include "zCineFXTableSceneUT11.h"
#include "zCineFXTableSceneUT13.h"
#include "zCineFXTableSceneUT14.h"
#include "zCineFXTableSceneUT15.h"
#include "zCineFXTableSceneUW12.h"
#include "zCineFXTableSceneUW13.h"
#include "zCineFXTableTest.h"
#include "zCutsceneMgr.h"
#include "zParEmitter.h"
#include "zPlayerContainer.h"

#include <string.h>

#define MAX_CUTMAP 64 // GUESSED NAME

struct NCINBeNosey : XCSNNosey
{
    zCutsceneMgr* use_csnmgr;
    NCINEntry* use_fxtab;

    virtual void CanRenderNow();
    virtual void UpdatedAnimated(RpAtomic* model, RwMatrix* animMat, U32 animIndex, U32 dataIndex, U32& visFlags);

    void Init(const zCutsceneMgr* csnmgr, NCINEntry* fxtab, S32 flags)
    {
        use_csnmgr = (zCutsceneMgr*)csnmgr;
        use_fxtab = fxtab; flg_nosey = flags;
    }

    void Done() { use_csnmgr = NULL; use_fxtab = NULL; flg_nosey = 0; }
};

static NCINMap* g_cutmap[MAX_CUTMAP] = { NULL };

void NCINBeNosey::CanRenderNow()
{
    const zCutsceneMgr* csnmgr = use_csnmgr;

    NCINEntry* fxtab = use_fxtab;

    if (!csnmgr)
        return;

    if (!fxtab)
        return;

    NCINEntry* nextrec = fxtab;
    while (nextrec->info.fxTypeID) {
        NCINEntry* fxrec = nextrec;
        nextrec++;
        if (!fxrec->cb.fxrend)
            continue;

        if (!(fxrec->flg_stat & NCIN_FXF_ACTIVE))
            continue;

        fxrec->cb.fxrend(csnmgr, fxrec);
    }
}

void NCINBeNosey::UpdatedAnimated(RpAtomic* model, RwMatrix* animMat, U32 animIndex, U32 dataIndex, U32& visFlags)
{
    const zCutsceneMgr* csnmgr = use_csnmgr;

    NCINEntry* fxtab = use_fxtab;

    if (!csnmgr)
        return;

    if (!fxtab)
        return;

    NCINEntry* nextrec = fxtab;
    while (nextrec->info.fxTypeID) {
        NCINEntry* fxrec = nextrec;
        nextrec++;
        if (fxrec->index.idx_anim != dataIndex)
            continue;

        if (!fxrec->cb.fxanim)
            continue;

        if (!(fxrec->flg_stat & NCIN_FXF_ACTIVE))
            continue;

        fxrec->cb.fxanim(csnmgr, fxrec, model, animMat, animIndex, dataIndex, visFlags);
    }
}

static NCINBeNosey* g_noz_ncin;

static void AddTables();

void zCineFXStartup()
{
    static NCINBeNosey nozey_npc_cinematics;
    g_noz_ncin = &nozey_npc_cinematics;

    AddTables();
}

void zCineFXShutdown()
{
}

void zCineFXSceneSetup()
{
}

void zCineFXRegisterTable(NCINMap* maplist)
{
    NCINMap* maprec = maplist;
    while (maprec->cinname) {
        for (S32 i = 0; i < MAX_CUTMAP; i++) {
            if (g_cutmap[i])
                continue;

            g_cutmap[i] = maprec;

            g_cutmap[i]->cinhash = xStrHash(g_cutmap[i]->cinname);
            break;
        }

        maprec++;
    }
}

static NCINEntry* zCineFXCutscenePickTable(const zCutsceneMgr* csnmgr)
{
    NCINEntry* da_fxtab = NULL;
    for (S32 i = 0; i < MAX_CUTMAP; i++) {
        NCINMap* cutrec = g_cutmap[i];
        if (!cutrec)
            continue;

        if (cutrec->cinhash != csnmgr->csn->Info->AssetID)
            continue;

        da_fxtab = cutrec->cinfxtab;
        break;
    }

    return da_fxtab;
}

S32 zCineFXCutscenePrep(const xScene*, F32, const zCutsceneMgr* csnmgr)
{
    NCINEntry* fxtab = NULL;
    fxtab = zCineFXCutscenePickTable(csnmgr);
    if (!fxtab)
        return FALSE;

    if (csnmgr && csnmgr->csn)
        csnmgr->csn->NoseyClear();

    g_noz_ncin->Init(csnmgr, fxtab, 0x3);

    NCINEntry* nextrec = fxtab;
    while (nextrec->info.fxTypeID) {
        NCINEntry* fxrec = nextrec;
        nextrec++;

        fxrec->flg_stat = 0;
        fxrec->flg_stat = NCIN_FXF_START | 0x8;

        memset(&fxrec->fxdata, 0, sizeof(NCINData));
    }

    return TRUE;
}

void zCineFXCutsceneDone(const xScene*, F32, const zCutsceneMgr* csnmgr)
{
    NCINEntry* fxtab = NULL;
    fxtab = zCineFXCutscenePickTable(csnmgr);
    if (!fxtab)
        return;

    if (csnmgr && csnmgr->csn)
        csnmgr->csn->NoseyClear();

    g_noz_ncin->Done();

    NCINEntry* nextrec = fxtab;
    while (nextrec->info.fxTypeID) {
        NCINEntry* fxrec = nextrec;
        nextrec++;
        if (fxrec->flg_stat & NCIN_FXF_DONE)
            continue;

        if (!(fxrec->flg_stat & NCIN_FXF_ACTIVE))
            continue;

        fxrec->cb.fxupd(csnmgr, fxrec, 1);
        fxrec->flg_stat &= ~NCIN_FXF_ACTIVE;
    }
}

void zCineFXCutscene(const xScene*, F32, const zCutsceneMgr* csnmgr)
{
    xCutscene* csn = csnmgr->csn;

    NCINEntry* fxtab = zCineFXCutscenePickTable(csnmgr);
    if (!fxtab)
        return;

    S32 need_animated = 0, need_render = 0;
    NCINEntry* nextrec = fxtab;
    while (nextrec->info.fxTypeID) {
        NCINEntry* fxrec = nextrec;
        nextrec++;

        if (csn->Time < fxrec->info.tym_beg)
            continue;

        if (fxrec->flg_stat & NCIN_FXF_DONE)
            continue;

        if (csn->Time > fxrec->info.tym_end && (fxrec->flg_stat & NCIN_FXF_ACTIVE)) {
            fxrec->cb.fxupd(csnmgr, fxrec, 1);
            fxrec->flg_stat &= ~NCIN_FXF_ACTIVE;
            continue;
        } else if (csn->Time > fxrec->info.tym_end && !(fxrec->flg_stat & NCIN_FXF_DONE)) {
            fxrec->flg_stat |= NCIN_FXF_DONE;
            continue;
        }

        fxrec->flg_stat |= NCIN_FXF_ACTIVE;

        fxrec->cb.fxupd(csnmgr, fxrec, 0);

        if (!(fxrec->flg_stat & NCIN_FXF_START))
            fxrec->flg_stat &= ~0x8;
        fxrec->flg_stat &= ~NCIN_FXF_START;

        if (fxrec->flg_stat & NCIN_FXF_DONE)
            fxrec->flg_stat &= ~NCIN_FXF_ACTIVE;

        if (!(fxrec->flg_stat & NCIN_FXF_ACTIVE))
            continue;

        if (fxrec->cb.fxanim)
            need_animated++;
        if (fxrec->cb.fxrend)
            need_render++;
    }

    S32 flags = 0;
    if (need_animated)
        flags |= 0x2;
    if (need_render)
        flags |= 0x1;

    if (flags) {
        g_noz_ncin->flg_nosey = flags;
        csn->NoseySet(g_noz_ncin);
    } else {
        csn->NoseyClear();
    }
}

static void AddTables()
{
    zCineFX_Register_TestTable();
    zCineFX_Register_SceneB111();
    zCineFX_Register_SceneB211();
    zCineFX_Register_SceneB212();
    zCineFX_Register_SceneB312();
    zCineFX_Register_SceneCC12();
    zCineFX_Register_SceneDD12();
    zCineFX_Register_SceneDD13();
    zCineFX_Register_SceneMM12();
    zCineFX_Register_SceneMT13();
    zCineFX_Register_SceneRF11();
    zCineFX_Register_SceneRF13();
    zCineFX_Register_SceneUT11();
    zCineFX_Register_SceneUT13();
    zCineFX_Register_SceneUT14();
    zCineFX_Register_SceneUT15();
    zCineFX_Register_SceneUW12();
    zCineFX_Register_SceneUW13();
}
