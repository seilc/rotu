#include "xCommon.h"
#include "zPlayerBase.h"

#include "xCutscene.h"
#include "xGlobals.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "zConfiguration.h"
#include "zCutsceneMgr.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zScene.h"

static S32 sMemDepthJustHIPStartPlayer = -1;

void zPlayerUpdate(xEnt* ent, xScene* sc, F32 dt)
{
    zPlayer* player = (zPlayer*)ent;
    if (globals.cmgr && globals.cmgr->csn->Ready) {
        if (player->Get_cutsceneReady()) {
            return;
        }

        player->Set_cutsceneReady();
    } else {
        player->Clear_cutsceneReady();
    }

    player->sc = sc;
    player->BeginUpdate(dt);
    player->Update(dt);
    player->EndUpdate(dt);
}

void zPlayerRender(zEnt* ent)
{
    zPlayer* player = (zPlayer*)ent;
    if (!player->Get_cutsceneReady())
        player->Render();
}

void zPlayerReset(zEnt* ent)
{
    zPlayer* player = (zPlayer*)ent;
    player->Reset();
}

void zPlayerMove(xEnt* ent, xScene* s, F32 dt, xEntFrame* frame)
{
    zPlayer* player = (zPlayer*)ent;
    player->Move(s, dt, frame);
}

void zPlayerLoadHIP()
{
    globals.checkPoint.jsp_active = NULL;
    globals.firstPlayerBrainID = NPC_TYPE_UNKNOWN;
    sMemDepthJustHIPStartPlayer = xMemPushBase();

    zSceneLoadPackFile(IDTAG('P','L','Y','R'), XST_OPTS_HIP, false);
    globals.playerLoaded = true;
}

void zPlayer_StoreCheckPoint(const zPlayerCheckPoint* checkPoints, U32 initialCameraID)
{
    globals.checkPoint.initCamID = initialCameraID;
    if (!globals.checkPoint.jsp_active) {
        globals.checkPoint.jsp_active = (bool*)xMEMALLOC(globals.sceneCur->env->geom->jsp_count, 0);
    }

    globals.checkPoint.currentEffect = xSndMgrGetEffect();

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->StoreCheckPoint(checkPoints[i]);
    }
}

void zPlayerSceneInit(U32 sceneID)
{
    if (zConfig_getPlayerEnum(sceneID, 0) == MR_INCREDIBLE_OLD_FIT) {
        globals.firstPlayerBrainID = PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT;
    } else {
        globals.firstPlayerBrainID = PLAYER_TYPE_FROZONE;
    }

    globals.playerTag[0] = zConfig_getPlayerTagFromEnum(MR_INCREDIBLE_OLD_FIT);
    globals.playerTag[1] = zConfig_getPlayerTagFromEnum(FROZONE);
}

void zPlayerSceneExit()
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++)
        CURPLAYERS[i]->Exit();
}
