#include "xCommon.h"
#include "zMenu.h"

#include "i2dQuadBuffer.h"
#include "iCamera.h"
#include "iFile.h"
#include "iPad.h"
#include "isavegame.h"
#include "iTime.h"
#include "iTRC.h"
#include "xAnim.h"
#include "xColor.h"
#include "xDraw.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xHud.h"
#include "xPad.h"
#include "xRand.h"
#include "xRenderState.h"
#include "xRumbleManager.h"
#include "xsavegame.h"
#include "xScrFx.h"
#include "xSkyDome.h"
#include "xSndMgr.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "xTRC.h"
#include "xUpdateCull.h"
#include "xutil.h"
#include "zCam.h"
#include "zCommonPlayer.h"
#include "zEnt.h"
#include "zEvent.h"
#include "zFMV.h"
#include "zGame.h"
#include "zGameExtras.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zMusic.h"
#include "zPad.h"
#include "zPlayerContainer.h"
#include "zSaveLoad.h"
#include "zScene.h"
#include "zUITextAsset.h"

#include <rwcore.h>
#include <string.h>

#define ZMENU_PRINT // GUESSED NAME

#define ATTRACTMODE_WAITTIME 45.0f // GUESSED NAME

S32 sFirstBoot = TRUE;
static F32 time_elapsed = 0.01f;
static F32 time_last;
static F32 time_current;
static F32 sAttractMode_timer;
static F32 sOneLiner_timer;
static xSndHandle frozone_speaks = XSNDMGR_INVALID_SND_HANDLE;
static S32 card;
static S32 sInMenu;
static S32 corruptFileCount;
static char corruptFiles[3][64];
static F32 ONELINER_WAITTIME = 10.0f;
static F32 holdTmr = 10.0f;
static bool sAllowAttract;
eFMVFile attractMovies[] = {
    eFMVFile_AttractMode1, eFMVFile_AttractMode1, eFMVFile_AttractMode1, eFMVFile_AttractMode1, eFMVFile_AttractMode1
};

static S32 zMenuLoopContinue();
static U32 zMenuUpdateMode();

static void zMenuDecrementIdleTimer()
{
    sAttractMode_timer -= time_elapsed;
    sOneLiner_timer -= time_elapsed;
}

static void zMenuResetIdleTimer()
{
    sAttractMode_timer = ATTRACTMODE_WAITTIME;
    sOneLiner_timer = ONELINER_WAITTIME;
}

S32 zMenuRunning()
{
    return sInMenu;
}

void zMenuInitLoad(U32 theSceneID)
{
    sInMenu = TRUE;
    ZMENU_PRINT(iTimeGet());
    ZMENU_PRINT(xrand_RandomInt32());

    zSceneInit(theSceneID, 0);
}

void zMenuInitSetMode(U32)
{
    zCamSceneEnter(*globals.sceneCur);
    zMusicInit();

    if (sFirstBoot) {
        zGameModeSwitch(eGameMode_Intro);
        zGameStateSwitch(eIntroState_Sony);
    } else {
        zGameModeSwitch(eGameMode_Title);
        zGameStateSwitch(eTitleState_Start);
    }
}

void zMenuExit()
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zEntEvent(CURPLAYERS[i], eEventVisible, 0.0f);
    }

    zMusicKill();
    xSndMgrStopSounds(xSndCat_ALL, false);

    zCamSceneExit();

    zSceneExit(0);
    sInMenu = FALSE;
}

void zMenuSetup()
{
    S32 i;

    zMenuResetIdleTimer();

    sAllowAttract = false;

    zGameInitPlayer();
    zSceneSetup();
    zGameSetupPlayer();

    for (i = 0; i < CURPLAYERS.size(); i++) {
        xAnimPlaySetState(CURPLAYERS[i]->model->Anim->Single,
                          xAnimTableGetState(CURPLAYERS[i]->model->Anim->Table, "Menu01"));
        zEntEvent(CURPLAYERS[i], eEventInvisible, 0.0f);
    }

    zEnvStartingCamera(gCurEnv);

    xSkyDome_Setup();

    zEntEventAll(NULL, 0, eEventSceneBegin);

    zEntEventAll(NULL, 0, eEventRoomBegin);

    if (globals.updateMgr) {
        xUpdateCull_Update(globals.updateMgr);
    }

    for (i = 0; i < CURPLAYERS.size(); i++) {
        zEntEvent(CURPLAYERS[i], eEventControlOff);
        ((zCommonPlayer*)CURPLAYERS[i])->DisableGravity(true);
    }

#if !IN2_SEP15
    if (xSTGetLocalizationEnum() == eRegionKR) {
        zUITextAsset* asset = (zUITextAsset*)xSTFindAsset(xStrHash("UI CREATESAVE TEXT"));
        if (asset && asset->fontSizeW == 16) {
            asset->fontSizeW = 21;
            asset->fontSizeH = 21;
            asset->fontSpacingX = 21;
            asset->fontSpacingY = 21;
        }
    }
#endif
}

U32 zMenuLoop(S32 force_draw_black)
{
    if (IsPS2Demo()) {
        xglobals->PS2demo->inactive_timer = xglobals->PS2demo->inactive_timeout;
        xglobals->PS2demo->gameplay_timer = xglobals->PS2demo->gameplay_timeout;
    }

    time_last = (1.0f / OS_TIMER_CLOCK) * iTimeGet() - SECS_PER_VBLANK;

    zGameExtras_NewGameReset();

    xScrFxFade(&g_BLACK, &g_CLEAR, 0.0f, 1);

    S32 ostrich_delay = 10;
    U32 nextSceneID = 0;

    U32 attractsPlayed = 0, FMVreturn;

    do {
        zPad::CheckPadTriggers();

        S32 draw_black = FALSE;
        if (force_draw_black) {
            force_draw_black = FALSE;
            draw_black = TRUE;
        }

        if (zGameModeGet() == eGameMode_Intro) {
            S32 ss = zGameStateGet();
            switch (ss) {
            case eIntroState_Sony:
                draw_black = TRUE;
                zGameStateSwitch(eIntroState_License);
                xScrFxFade(&g_CLEAR, &g_BLACK, 0.0f, 1);
                break;
            case eIntroState_License:
                if (IsPS2Demo()) {
                    draw_black = TRUE;
                    zFMVPlay(zFMVFileGetName(eFMVFile_PixarLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_DisneyLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_THQLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_HeavyIronLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_Title), k_XPAD_A | k_XPAD_START, 0.1f);
                    xglobals->PS2demo->inactive_timer = xglobals->PS2demo->inactive_timeout;
                    xglobals->PS2demo->gameplay_timer = xglobals->PS2demo->gameplay_timeout;
                } else {
                    draw_black = TRUE;
                    zFMVPlay(zFMVFileGetName(eFMVFile_PixarLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_DisneyLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
                    if (xSTGetLocalizationEnum() == eRegionJP)
                        zFMVPlay(zFMVFileGetName(eFMVFile_D3), k_XPAD_A | k_XPAD_START, 0.0f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_THQLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_HeavyIronLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_Title), k_XPAD_A | k_XPAD_START, 0.0f);
                }
                holdTmr = 10.0f;
                zGameModeSwitch(eGameMode_Title);
                zGameStateSwitch(eTitleState_Attract);
                xScrFxFade(&g_BLACK, &g_CLEAR, 0.1f, 1);
                break;
            }
        }

        time_current = (1.0f / OS_TIMER_CLOCK) * iTimeGet();
        time_elapsed = time_current - time_last;

        if (time_elapsed < 0.0f) {
            time_elapsed = SECS_PER_VBLANK;
        }

        if (zGameModeGet() == eGameMode_Title) {
            zMenuDecrementIdleTimer();
            if (sAllowAttract && !globals.noMovies && sAttractMode_timer < 0.0f) {
                xSndMgrStop(frozone_speaks);
                zGameStateSwitch(eTitleState_Attract);
                zMenuResetIdleTimer();
            }

            if (sOneLiner_timer < 0.0f) {
                frozone_speaks = xSndMgrPlay(
                    xSndMgrGetSoundGroup("FROZONE_START_MENU_IDLE_GRP"), 0, NULL);
                sOneLiner_timer = ONELINER_WAITTIME;
                ONELINER_WAITTIME = xrand_RandomFloatRange(ATTRACTMODE_WAITTIME * 0.5f, ATTRACTMODE_WAITTIME - 12.0f);
                ONELINER_WAITTIME = CLAMP(ONELINER_WAITTIME, 10.0f, ATTRACTMODE_WAITTIME);
            }

            if (zGameStateGet() == eTitleState_Attract && !globals.firstStartPressed) {
                if (sFirstBoot) {
                    zMenuFirstBootSet(FALSE);
                } else {
                    const char* fname = zFMVFileGetName(attractMovies[attractsPlayed]);
                    FMVreturn = zMenuFMVPlay(fname, k_XPAD_ANY, 0.1f, 0, true, globals.firstStartPressed, true);
                    attractsPlayed++;
                }

                if (attractsPlayed >= ARRAY_LENGTH(attractMovies)) {
                    attractsPlayed = 0;
                    zGameStateSwitch(eTitleState_Start);
                } else {
                    zGameStateSwitch(eTitleState_Start);
                }

                sAttractMode_timer = ATTRACTMODE_WAITTIME;
            } else {
                zMusicUpdate(time_elapsed);
                for (U32 i = 0; i < 4; i++) {
                }
            }

            S32 startidx = 0;
            while (xTRCPadFindFirst(startidx, TRC_PadActive)) {
                S32 port = xTRCPadGetPadPort(startidx);
                if (mPad[port].pressed) {
                    zMenuResetIdleTimer();
                    break;
                }
                startidx++;
            }
        }

        time_last = time_current;

        xPadUpdateAllPads(time_elapsed);
        xTRCUpdate(0);

        xDrawBegin();

        S32 isPaused = zGameIsPaused();
        zSceneUpdate(time_elapsed);

        xSndMgrUpdate(0.0f);
        for (U32 i = 0; i < 4; i++) {
            for (S32 i = 0; i < k_XPAD_MAX; i++) {
                if (xTRCPadIsPort(i, TRC_PadActive))
                    xRumble::Manager::Get().Update(&mPad[i], CURPLAYERS[0]->frame->mat.pos, time_elapsed, false);
            }
        }

        iTRC_CHECK();

        if (!isPaused) {
            zCamUpdate(time_elapsed);
        }

        zCamPrepareRender();
        zCamBeginRender();

        zSceneRender();

        xDebugUpdate();

        if (draw_black) {
            xRenderStateBlendAndZModesSet(rwBLENDZERO, rwBLENDZERO, FALSE, FALSE);
            xScrFxDrawScreenSizeRectangle();
        }

        xDrawEnd();

        if (IsPS2Demo() && xglobals->PS2demo->quit) {
            zMusicKill();
            xSndMgrStopSounds(xSndCat_ALL, false);
            xSndMgrUpdate(0.0f);
            for (S32 j = 0; j < k_XPAD_MAX; j++) {
                if (xTRCPadIsPort(j, TRC_PadActive))
                    iPadStopRumble(&mPad[j]);
            }
        }

        zCamEndRender();

        iCameraShowRaster(globals.screen->icam);

        nextSceneID = zMenuUpdateMode();

        if (globals.sceneCur->pendingPortal) {
            if (gGameMode != eGameMode_Game)
                zGameModeSwitch(eGameMode_Game);
            zGameStateSwitch(eGameState_FirstTime);
            nextSceneID = globals.sceneCur->pendingPortal->passet->sceneID;
        }

        gFrameCount++;

        if (ostrich_delay > 0)
            ostrich_delay--;
        else
            zGameSetOstrich(eGameOstrich_InScene);

        iFileAsyncService();
    } while (zMenuLoopContinue());

    zGameExtras_NewGameReset();

    if (nextSceneID == IDTAG('U','T','0','1')) {
        F32 fmvTime = 0.0f;
        if (IsPS2Demo()) {
            fmvTime = 0.1f;
        }

        U32 retval = zFMVPlay(zFMVFileGetName(eFMVFile_IntroText), k_XPAD_A | k_XPAD_START, fmvTime);
        if (!retval) {
            zFMVPlay(zFMVFileGetName(eFMVFile_Intro), k_XPAD_A | k_XPAD_START, fmvTime);
        }
    }

    return nextSceneID;
}

static S32 zMenuLoopContinue()
{
    if (IsPS2Demo() && xglobals->PS2demo->quit)
        return FALSE;
    return gGameMode != eGameMode_Game;
}

static U32 zMenuUpdateMode()
{
    U32 retVal = 0;

    if (gGameMode == eGameMode_Load) {
        F32 elapsed1 = iTimeGet() - time_last;
        sTimeLast = iTimeGet();

        if (gGameMode == eGameMode_Load) {
            retVal = zSaveLoad_LoadLoop();
            if (retVal == IDTAG('0','0','0','0')) {
                retVal = 0;
            }
            else if (retVal == SCENE_ID_MNU_START) {
                retVal = IDTAG(
                    globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2], globals.sceneStart[3]);
            }
        }

        time_last = elapsed1 + iTimeGet();
    }
    else if (gGameMode == eGameMode_Save) {
        sTimeLast = iTimeGet();
        retVal = zSaveLoad_SaveLoop();
        if (retVal) {
            globals.autoSaveFeature = true;
            retVal = IDTAG(
                globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2], globals.sceneStart[3]);
        }
    } else {
        retVal = IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2], globals.sceneStart[3]);
    }

    return retVal;
}

S32 zMenuGetCorruptFile(char (*fileName)[64])
{
    for (S32 i = 0; i < corruptFileCount; i++) {
        strcpy(fileName[i], corruptFiles[i]);
    }

    return corruptFileCount;
}

S32 zMenuCardCheckStartup(S32* bytesNeeded, S32* availOnDisk, S32* neededFiles)
{
    st_XSAVEGAME_DATA* ldinst = xSGInit(XSG_MODE_SAVE);
    S32 tgtcnt, tgtmax, rc, tgtslot, cardWithSpace = FALSE;

    tgtcnt = xSGTgtCount(ldinst, &tgtmax);

    switch (tgtcnt) {
    case 2:
        card = -1;
        tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        xSGTgtSelect(ldinst, 0);
        rc = xSGTgtIsFormat(ldinst, 0);
        if (rc == 0) {
            *bytesNeeded = -1;
            *availOnDisk = -1;
            *neededFiles = -1;
            card = xSGTgtPhysSlotIdx(ldinst, 0);
            cardWithSpace = TRUE;
        } else if (rc < 0) {
            *bytesNeeded = -5;
            *availOnDisk = -5;
            *neededFiles = -5;
            card = xSGTgtPhysSlotIdx(ldinst, 0);
            cardWithSpace = TRUE;
        } else {
            corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFiles);
            if (corruptFileCount) {
                *bytesNeeded = -4;
                *availOnDisk = -4;
                *neededFiles = -4;
                card = xSGTgtPhysSlotIdx(ldinst, 0);
                cardWithSpace = TRUE;
            } else {
                cardWithSpace = xSGTgtHaveRoomStartup(ldinst, 0, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
                if (!cardWithSpace) {
                    card = xSGTgtPhysSlotIdx(ldinst, 0);
                    cardWithSpace = FALSE;
                }
            }
        }
        break;
    case 1:
        tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot == 1) {
            card = iSGCheckForWrongDevice();
            if (card >= 0) {
                cardWithSpace = TRUE;
                *bytesNeeded = -2;
                *availOnDisk = -2;
                *neededFiles = -2;
                break;
            }
        }

        xSGTgtSelect(ldinst, 0);
        rc = xSGTgtIsFormat(ldinst, 0);
        if (rc == 0) {
            *bytesNeeded = -1;
            *availOnDisk = -1;
            *neededFiles = -1;
            card = xSGTgtPhysSlotIdx(ldinst, 0);
            cardWithSpace = TRUE;
        } else if (rc < 0) {
            *bytesNeeded = -5;
            *availOnDisk = -5;
            *neededFiles = -5;
            card = xSGTgtPhysSlotIdx(ldinst, 0);
            cardWithSpace = TRUE;
        } else {
            corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFiles);
            if (corruptFileCount) {
                *bytesNeeded = -4;
                *availOnDisk = -4;
                *neededFiles = -4;
                card = xSGTgtPhysSlotIdx(ldinst, 0);
                cardWithSpace = TRUE;
            } else {
                cardWithSpace = xSGTgtHaveRoomStartup(ldinst, 1, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
                if (!cardWithSpace) {
                    card = xSGTgtPhysSlotIdx(ldinst, 0);
                }
            }
        }
        break;
    case 0:
        cardWithSpace = TRUE;
        card = iSGCheckForWrongDevice();
        if (card >= 0) {
            *bytesNeeded = -2;
            *availOnDisk = -2;
            *neededFiles = -2;
        } else {
            *bytesNeeded = -3;
            *availOnDisk = -3;
            *neededFiles = -3;
        }
        break;
    }

    xSGDone(ldinst);
    return cardWithSpace ? FALSE : TRUE;
}

U32 zMenuGetBadCard()
{
    return card + 1;
}

U32 zMenuFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable,
                 bool lockController, bool displayDemoBlink)
{
    if (!filename) {
        return 1;
    }

    U32 rval = zFMVPlay(filename, buttons, time, uSubtitlesAID, skippable, lockController, displayDemoBlink);
    time_last = iTimeGet();
    time_current = time_last;
    sAttractMode_timer = ATTRACTMODE_WAITTIME;

    return rval;
}

S32 zMenuIsFirstBoot()
{
    return sFirstBoot;
}

void zMenuFirstBootSet(S32 val)
{
    sFirstBoot = val;
}

void zMenuPause(bool bPause)
{
    if (!bPause) {
        time_last = (1.0f / OS_TIMER_CLOCK) * iTimeGet() - SECS_PER_VBLANK;
        sTimeLast = iTimeGet();
    }
}

void zMenuAllowAtract(bool allowAttract)
{
    sAllowAttract = allowAttract;
}
