#include "xCommon.h"
#include "zDispatcher.h"

#include "iTRC.h"
#include "xCM.h"
#include "xEvent.h"
#include "xFXHighDynamicRange.h"
#include "xGroup.h"
#include "xHud.h"
#include "xIni.h"
#include "xMath.h"
#include "xNavigationMeshAsset.h"
#include "xPad.h"
#include "xRumbleEmitter.h"
#include "xRumbleManager.h"
#include "xScrFx.h"
#include "xSnd.h"
#include "xSndMgr.h"
#include "xSpacePartitionTree.h"
#include "xString.h"
#include "xTRC.h"
#include "xTextureManager.h"
#include "xstransvc.h"
#include "zBulletTime.h"
#include "zCam.h"
#include "zCommonPlayer.h"
#include "zEvent.h"
#include "zFMV.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zHud.h"
#include "zMain.h"
#include "zMenu.h"
#include "zMusic.h"
#include "zNavigationMesh.h"
#include "zOtherAsset.h"
#include "zPlayer.h"
#include "zSaveLoad.h"
#include "zScene.h"
#include "zUI.h"
#include "zUICustomHUD.h"
#include "zUICustomOptionsManager.h"
#include "zUICustomUpgrade.h"
#include "zUIIncredibles.h"
#include "zUIMgr.h"
#include "zVar.h"

#include <stdio.h>
#include <string.h>

#define MAX_WORLDS 20
#define MAX_TASKS 10

struct st_ZDISPATCH_CONTEXT
{
    en_DISPATCH_COMMAND cmd;
    void* indata;
    void* inxtra;
    void* result;
};

struct st_ZDISPATCH_DEPOT
{
    st_ZDISPATCH_DATA* raw_pool;
    S32 raw_cnt;
};

struct World
{
    char prefix[2];
    struct
    {
        char id[4];
        char startPointer[2];
    } tasks[MAX_TASKS];
};

static S32 g_zdsp_init;
static st_ZDISPATCH_DEPOT g_zdsp_depot = {};

namespace {
World worlds[MAX_WORLDS];
S16 currentWorld;
S16 currentTask;
S16 currentPointer;
} // namespace

static void ZDSP_instInit(st_ZDISPATCH_DATA* dspdata, xBaseAsset* bass);
static void ZDSP_instInitDep(st_ZDISPATCH_DATA*, zScene*);
static void ZDSP_instReset(st_ZDISPATCH_DATA* dspdata, zScene* zscn);
static void ZDSP_readAsset(st_ZDISPATCH_DATA*);
static S32 ZDSP_doCommand(st_ZDISPATCH_DATA*, st_ZDISPATCH_CONTEXT* cmdCtxt);
static void WRAP_xsnd_setMusicVolume(S32 volLevel);
static void WRAP_xsnd_setSFXVolume(S32 volLevel);

void zDispatcherParseINI(xIniFile* ini)
{
    memset(worlds, 0, sizeof(worlds));
    currentWorld = 0;
    currentTask = 0;
    currentPointer = 0;
    for (S32 i = 0; i < MAX_WORLDS; i++) {
        char itemName[16], value[256];
        sprintf(itemName, "Menu%02d", i + 1);

        const char* value_ = xIniGetString(ini, itemName, NULL);

        S32 j = 0;
        if (!value_) {
            worlds[i].prefix[0] = 'X';
            worlds[i].prefix[1] = 'X';
        } else {
            strcpy(value, value_);

            char* ltok;
            char* tok = xStrTok(value, " ", &ltok);
            worlds[i].prefix[0] = tok[0];
            worlds[i].prefix[1] = tok[1];

            tok = xStrTok(NULL, " ", &ltok);
            while (tok) {
                if (tok[2] && tok[2] != '.') {
                    worlds[i].tasks[j].id[0] = tok[0];
                    worlds[i].tasks[j].id[1] = tok[1];
                    worlds[i].tasks[j].id[2] = tok[2];
                    worlds[i].tasks[j].id[3] = tok[3];

                    tok += 4;
                } else {
                    worlds[i].tasks[j].id[0] = worlds[i].prefix[0];
                    worlds[i].tasks[j].id[1] = worlds[i].prefix[1];
                    worlds[i].tasks[j].id[2] = tok[0];
                    worlds[i].tasks[j].id[3] = tok[1];
                    tok += 2;
                }

                if (*tok == '.') {
                    worlds[i].tasks[j].startPointer[0] = '0';
                    worlds[i].tasks[j].startPointer[1] = *tok;
                } else {
                    worlds[i].tasks[j].startPointer[0] = -1;
                    worlds[i].tasks[j].startPointer[1] = -1;
                }

                tok = xStrTok(NULL, " ", &ltok);
                j++;
            }
        }
        for (; j < MAX_TASKS; j++) {
            worlds[i].tasks[j].id[0] = worlds[i].prefix[0];
            worlds[i].tasks[j].id[1] = worlds[i].prefix[1];
            worlds[i].tasks[j].id[2] = '0';
            worlds[i].tasks[j].id[3] = '0';
            worlds[i].tasks[j].startPointer[0] = -1;
            worlds[i].tasks[j].startPointer[1] = -1;
        }
    }
}

void zDispatcher_Startup()
{
}

void zDispatcher_Shutdown()
{
}

void zDispatcher_scenePrepare()
{
    st_ZDISPATCH_DEPOT* depot = &g_zdsp_depot;

    if (g_zdsp_init++ == 0) {
        memset(depot, 0, sizeof(st_ZDISPATCH_DEPOT));
    }
}

void zDispatcher_sceneFinish()
{
    st_ZDISPATCH_DEPOT* depot = &g_zdsp_depot;

    if (--g_zdsp_init == 0) {
        memset(depot, 0, sizeof(st_ZDISPATCH_DEPOT));
    }
}

st_ZDISPATCH_DATA* zDispatcher_memPool(S32 cnt)
{
    st_ZDISPATCH_DATA* pool = NULL;
    st_ZDISPATCH_DEPOT* depot = &g_zdsp_depot;

    if (cnt < 1) return pool;

    pool = (st_ZDISPATCH_DATA*)xMEMALLOC(cnt * (S32)sizeof(st_ZDISPATCH_DATA), 0);
    memset(pool, 0, cnt * sizeof(st_ZDISPATCH_DATA));

    depot->raw_pool = pool;
    depot->raw_cnt = cnt;

    return pool;
}

st_ZDISPATCH_DATA* zDispatcher_getInst(st_ZDISPATCH_DATA* pool, S32 idx)
{
    return &pool[idx];
}

void zDispatcher_Init(st_ZDISPATCH_DATA* dspdata, xBaseAsset* bass)
{
    ZDSP_instInit(dspdata, bass);
    dspdata->last_checkpoint_hit = NULL;
}

void zDispatcher_InitDep(st_ZDISPATCH_DATA* dspdata, zScene* zscn)
{
    ZDSP_instInitDep(dspdata, zscn);
}

void zDispatcher_Save(st_ZDISPATCH_DATA* dspdata, xSerial* s)
{
    xBaseSave(dspdata, s);
}

void zDispatcher_Load(st_ZDISPATCH_DATA* dspdata, xSerial* s)
{
    xBaseLoad(dspdata, s);
}

static void ZDSP_instInit(st_ZDISPATCH_DATA* dspdata, xBaseAsset* bass)
{
    xBaseInit(dspdata, bass);

    dspdata->rawass = bass;
    dspdata->eventFunc = ZDSP_elcb_event;

    if (dspdata->linkCount) {
        dspdata->link = (const xLinkAsset*)(dspdata->rawass + 1);
    } else {
        dspdata->link = NULL;
    }

    ZDSP_readAsset(dspdata);
}

static void ZDSP_instInitDep(st_ZDISPATCH_DATA*, zScene*)
{
}

static void ZDSP_instReset(st_ZDISPATCH_DATA* dspdata, zScene* zscn)
{
    xBaseAsset* hold_rawass = NULL;

    hold_rawass = (xBaseAsset*)dspdata->rawass;

    xBaseReset(dspdata, hold_rawass);

    dspdata->placeholder = 0;

    ZDSP_instInit(dspdata, hold_rawass);
    ZDSP_instInitDep(dspdata, zscn);
}

static void ZDSP_readAsset(st_ZDISPATCH_DATA*)
{
}

void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd)
{
    ZDSP_injectCmd(dspdata, cmd, NULL, NULL, NULL);
}

void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, S32 indata)
{
    ZDSP_injectCmd(dspdata, cmd, &indata, NULL, NULL);
}

void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, void* indata, void* inxtra, void* result)
{
    st_ZDISPATCH_CONTEXT cmdctxt = { ZDSP_CMD_INITDFLT, NULL, NULL, NULL };

    cmdctxt.cmd = cmd;
    cmdctxt.indata = indata;
    cmdctxt.inxtra = inxtra;
    cmdctxt.result = result;

    ZDSP_doCommand(dspdata, &cmdctxt);
}

static S32 ZDSP_doCommand(st_ZDISPATCH_DATA*, st_ZDISPATCH_CONTEXT* cmdCtxt)
{
    S32 isok = 1;
    S32 iv = 0;
    en_DISPATCH_COMMAND cmd = cmdCtxt->cmd;
    void* indata = cmdCtxt->indata;
    void* result = cmdCtxt->result;
    static S32 warned = 0;
    if (!warned) {
        warned = 1;
    }

    switch (cmd) {
    case ZDSP_CMD_CTRL_CFGGET:
        *(S32*)result = 0;
        break;
    case ZDSP_CMD_CTRL_CFGSET:
        if (result) *(S32*)result = 0;
        break;
    case ZDSP_CMD_CTRL_VIBE_P1_GET:
        *(S32*)result = zVarEntryCB_VibrationOnP1(NULL);
        break;
    case ZDSP_CMD_CTRL_VIBE_P2_GET:
        *(S32*)result = zVarEntryCB_VibrationOnP2(NULL);
        break;
    case ZDSP_CMD_CTRL_VIBE_P1_SET:
    {
        iv = *(S32*)indata;
        bool changed = globals.option_vibration_p1_menu != iv;
        if (!zUICustomOptionsScreenIsInSystemMessage())
            changed = true;
        globals.option_vibration_p1 = iv;

        S32 padPort = xTRCPadGetPort_Player1();
        if (padPort != -1) {
        } else {
            xTRCPadGetPadPort(padPort, TRC_PadActive);
        }
        xPadRumbleEnable(padPort, iv);

        if (iv && changed) {
            static xRumble::effectAsset effectAsset;

            memset(&effectAsset, 0, sizeof(effectAsset));
            effectAsset.version = xRumble::effectAsset::VERSION;
            if (globals.sceneCur->sceneID == IDTAG('M','N','U','S'))
                effectAsset.time = 0.5f;
            else
                effectAsset.time = 0.25f;
            effectAsset.intensity = 1.0f;
            effectAsset.id = xStrHash("VibrationSet");
            effectAsset.type = 0;
            effectAsset.rumbleInPause = 1;
            static xRumble::effect effect(&effectAsset);
            xRumble::Manager::Get().Add(&mPad[padPort], &effect);
        }
        break;
    }
    case ZDSP_CMD_CTRL_VIBE_P2_SET: {
        iv = *(S32*)indata;
        bool changed = globals.option_vibration_p2_menu != iv;
        if (!zUICustomOptionsScreenIsInSystemMessage())
            changed = true;
        globals.option_vibration_p2 = iv;

        S32 padPort = xTRCPadGetPort_Player2();
        if (padPort != -1) {
        } else {
            xTRCPadGetPadPort(padPort, TRC_PadActive);
        }
        xPadRumbleEnable(padPort, iv);

        if (iv && changed) {
            static xRumble::effectAsset effectAsset;

            memset(&effectAsset, 0, sizeof(effectAsset));
            effectAsset.version = xRumble::effectAsset::VERSION;
            if (globals.sceneCur->sceneID == IDTAG('M','N','U','S'))
                effectAsset.time = 0.5f;
            else
                effectAsset.time = 0.25f;
            effectAsset.intensity = 1.0f;
            effectAsset.id = xStrHash("VibrationSet");
            effectAsset.type = 0;
            effectAsset.rumbleInPause = 1;
            static xRumble::effect effect(&effectAsset);
            xRumble::Manager::Get().Add(&mPad[padPort], &effect);
        }
        break;
    }
    case ZDSP_CMD_CTRL_SUBTSET:
        globals.option_subtitles = iv = *(S32*)indata;
        break;
    case ZDSP_CMD_SNDMOD_GET:
        *(S32*)result = zVarEntryCB_SndMode(NULL);
        break;
    case ZDSP_CMD_SNDMOD_SET:
        iv = *(S32*)indata;
        if (iv == 0) xSndSetMode(xSndMode_Mono);
        else if (iv == 1) xSndSetMode(xSndMode_Dolby);

        if (result) *(S32*)result = zVarEntryCB_SndMode(NULL);
        break;
    case ZDSP_CMD_MUSVOL_GET:
        *(S32*)result = zVarEntryCB_SndMusicVol(NULL);
        break;
    case ZDSP_CMD_MUSVOL_SET:
        WRAP_xsnd_setMusicVolume(*(S32*)indata);
        if (result) *(S32*)result = zVarEntryCB_SndMusicVol(NULL);
        break;
    case ZDSP_CMD_MUSVOL_INCR:
        iv = zVarEntryCB_SndMusicVol(NULL);
        if (indata) iv += *(S32*)indata;
        else iv++;

        WRAP_xsnd_setMusicVolume(iv);

        if (result) *(S32*)result = zVarEntryCB_SndMusicVol(NULL);
        break;
    case ZDSP_CMD_MUSVOL_DECR:
        iv = zVarEntryCB_SndMusicVol(NULL);
        if (indata) iv -= *(S32*)indata;
        else iv--;

        WRAP_xsnd_setMusicVolume(iv);

        if (result) *(S32*)result = zVarEntryCB_SndMusicVol(NULL);
        break;
    case ZDSP_CMD_SFXVOL_GET:
        *(S32*)result = zVarEntryCB_SndFXVol(NULL);
        break;
    case ZDSP_CMD_SFXVOL_SET:
        WRAP_xsnd_setSFXVolume(*(S32*)indata);
        if (result) *(S32*)result = zVarEntryCB_SndFXVol(NULL);
        break;
    case ZDSP_CMD_SFXVOL_INCR:
        iv = zVarEntryCB_SndFXVol(NULL);
        if (indata) iv += *(S32*)indata;
        else iv++;

        WRAP_xsnd_setSFXVolume(iv);

        if (result) *(S32*)result = zVarEntryCB_SndFXVol(NULL);
        break;
    case ZDSP_CMD_SFXVOL_DECR:
        iv = zVarEntryCB_SndFXVol(NULL);
        if (indata) iv -= *(S32*)indata;
        else iv--;

        WRAP_xsnd_setSFXVolume(iv);

        if (result) *(S32*)result = zVarEntryCB_SndFXVol(NULL);
        break;
    case ZDSP_CMD_GSTATE_GET:
        *(S32*)result = zGameStateGet();
        break;
    case ZDSP_CMD_GSTATE_SET:
        iv = *(S32*)indata;
        zGameStateSwitch(iv);
        if (result) *(S32*)result = zGameStateGet();
        break;
    case ZDSP_CMD_GMODE_GET:
        *(S32*)result = zGameModeGet();
        break;
    case ZDSP_CMD_GMODE_SET:
    {
        iv = *(S32*)indata;
        eGameMode want = (eGameMode)iv;
        zGameModeSwitch(want);
        if (result) *(S32*)result = zGameModeGet();
        break;
    }
    case ZDSP_CHECKPNT_SET:
        break;
    default:
        break;
    }

    return isok;
}

void ZDSP_elcb_event(xBase* from, xBase* xb, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    st_ZDISPATCH_DATA* dspdata = (st_ZDISPATCH_DATA*)xb;

    switch (toEvent) {
    case eEventReset:
    case eEventDebugReset:
        ZDSP_instReset(dspdata, globals.sceneCur);
        break;
    case eEventMusicNewSong:
        zMusicNewSongEvent(toParam, toParamWidgetID);
        break;
    case eEventMusicTempSong:
        zMusicTempSongEvent(toParam, toParamWidgetID);
        break;
    case eEventMusicTempSongStop:
        zMusicTempSongStopEvent();
        break;
    case eEventDispatcher_DisableAutoSave:
        globals.autoSaveFeature = false;
        break;
    case eEventDispatcher_PadCfg_PresetA:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_CFGSET, 0);
        break;
    case eEventDispatcher_PadCfg_PresetB:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_CFGSET, 1);
        break;
    case eEventDispatcher_PadCfg_PresetC:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_CFGSET, 2);
        break;
    case eEventDispatcher_PadCfg_PresetD:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_CFGSET, 3);
        break;
    case eEventDispatcher_PadVibrateOn_P1:
    {
        S32 old_vibration = globals.option_vibration_p1;
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_VIBE_P1_SET, 1);
        if (toParamWidget && !old_vibration) {
            S32 padPort = xTRCPadGetPort_Player1();
            zEntEvent(toParamWidget, eEventStartRumbleEffect, (S8)padPort);
        }
        break;
    }
    case eEventDispatcher_PadVibrateOn_P2:
    {
        S32 old_vibration = globals.option_vibration_p2;
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_VIBE_P2_SET, 1);
        if (toParamWidget && !old_vibration) {
            S32 padPort = xTRCPadGetPort_Player2();
            zEntEvent(toParamWidget, eEventStartRumbleEffect, (S8)padPort);
        }
        break;
    }
    case eEventDispatcher_PadVibrateOff_P1:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_VIBE_P1_SET, 0);
        break;
    case eEventDispatcher_PadVibrateOff_P2:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_VIBE_P2_SET, 0);
        break;
    case eEventDispatcher_SubtitlesOn:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_SUBTSET, 1);
        break;
    case eEventDispatcher_SubtitlesOff:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_SUBTSET, 0);
        break;
    case eEventDispatcher_SoundMono:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SNDMOD_SET, 0);
        break;
    case eEventDispatcher_SoundStereo:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SNDMOD_SET, 1);
        break;
    case eEventDispatcher_SoundMasterIncrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SNDVOL_INCR);
        break;
    case eEventDispatcher_SoundMasterDecrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SNDVOL_DECR);
        break;
    case eEventDispatcher_SoundMusicIncrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_MUSVOL_INCR);
        break;
    case eEventDispatcher_SoundMusicDecrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_MUSVOL_DECR);
        break;
    case eEventDispatcher_SoundSFXIncrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SFXVOL_INCR);
        break;
    case eEventDispatcher_SoundSFXDecrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SFXVOL_DECR);
        break;
    case eEventDispatcher_SetSoundEffect:
    {
        xSndEffect seffect = (xSndEffect)(S32)toParam[0];
        xSndMgrSetEffect(seffect);
        break;
    }
    case eEventAllowAttractMode:
        zMenuAllowAtract(true);
        break;
    case eEventDisallowAttractMode:
        zMenuAllowAtract(false);
        break;
    case eEventDispatcher_SetIntroState_Sony:
    case eEventDispatcher_SetIntroState_Publisher:
    case eEventDispatcher_SetIntroState_Developer:
    case eEventDispatcher_SetIntroState_License:
    case eEventDispatcher_SetIntroState_Count:
    case eEventDispatcher_SetTitleState_Start:
    case eEventDispatcher_SetTitleState_Attract:
    case eEventDispatcher_SetTitleState_Count:
    case eEventDispatcher_SetLoadState_SelectMemCard:
    case eEventDispatcher_SetLoadState_SelectSlot:
    case eEventDispatcher_SetLoadState_Loading:
    case eEventDispatcher_SetLoadState_Count:
    case eEventDispatcher_SetOptionsState_Options:
    case eEventDispatcher_SetOptionsState_Count:
    case eEventDispatcher_SetSaveState_SelectMemCard:
    case eEventDispatcher_SetSaveState_SelectSlot:
    case eEventDispatcher_SetSaveState_Saving:
    case eEventDispatcher_SetSaveState_Count:
    case eEventDispatcher_SetPauseState_Pause:
    case eEventDispatcher_SetPauseState_Options:
    case eEventDispatcher_SetPauseState_Count:
    case eEventDispatcher_SetGameState_LoseChance:
    case eEventDispatcher_SetGameState_GameOver:
    case eEventDispatcher_SetGameState_SceneSwitch:
    case eEventDispatcher_SetGameState_Dead:
    case eEventDispatcher_GameState_Exit:
    case eEventDispatcher_SetGameState_Exit:
        zGameStateSwitchEvent(toEvent);
        break;
    case eEventDispatcher_SetGameState_Play:
    {
        ePauseType pauseType = zUIIncrediblesGetPauseType();
        if (pauseType == PAUSE_NORMAL || pauseType == PAUSE_UPGRADE || pauseType == PAUSE_JOIN) {
            if (globals.enableHUD) {
                zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDResumeGame);
                if (pauseType == PAUSE_UPGRADE) {
                    pUICustomHUDManager->ClearExpPointsTextPly1();
                    pUICustomHUDManager->ClearExpPointsTextPly2();
                    pUICustomHUDManager->CheckExpPointsPly1(0);
                    pUICustomHUDManager->CheckExpPointsPly2(1);
                    pUICustomHUDManager->SetHealthBars();
                    pUICustomHUDManager->SetPowerUps();
                }
            }
        }
        zGameStateSwitchEvent(toEvent);
        zUICustomUpgradeScreenSwapEventsSetHack(false);
        break;
    }
    case eEventDispatcher_SetPauseType:
        zUIIncrediblesSetPauseType((ePauseType)(U32)toParam[0]);
        break;
    case eEventSetActiveNavigationMesh:
    {
        zNavigationMesh* navMesh = (zNavigationMesh*)toParamWidget;
        navMesh->SetNavigationMeshActive();
        break;
    }
    case eEventDispatcher_PauseGame_Safe:
        if (zGameOkToPause())
            zGamePause();
        break;
    case eEventDispatcher_PauseGame:
        zGamePause();
        break;
    case eEventDispatcher_SetGameState_FirstTime:
        globals.autoSaveFeature = false;
        zGameStateSwitchEvent(toEvent);
        break;
    case eEventDispatcher_SLBack:
    case eEventDispatcher_SLCancel:
    case eEventDispatcher_SLRetry:
    case eEventDispatcher_SLSelectCard:
    case eEventDispatcher_SLSelectSlot:
    case eEventDispatcher_SLOkay:
    case eEventDispatcher_UserSelectYes:
    case eEventDispatcher_UserSelectNo:
    case eEventDispatcher_UserSelectBack:
    case eEventDispatcher_UserSelectionReset:
    case eEventDispatcher_LoadSavePromptDead:
    case eEventDispatcher_PromptExiting:
    case eEventDispatcher_PromptForceExit:
        zSaveLoad_DispatchCB(toEvent, toParam);
        break;
    case eEventDispatcher_StoreCheckPoint:
    {
        zPlayerCheckPoint checkPoints[2];
        if (CURPLAYERS.size() > 1) {
            xGroup* pointerGroup = (xGroup*)toParamWidget;
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                pointer_asset* pointerAsset = (pointer_asset*)pointerGroup->item[i];
                xVec3Copy(&checkPoints[i].position, &pointerAsset->loc);
                checkPoints[i].rotation = DEG2RAD(pointerAsset->yaw);
            }
        } else {
            pointer_asset* pointerAsset = (pointer_asset*)toParamWidget;
            xVec3Copy(&checkPoints[0].position, &pointerAsset->loc);
            checkPoints[0].rotation = DEG2RAD(pointerAsset->yaw);
        }

        if (dspdata->last_checkpoint_hit != toParamWidget) {
            zUIIncrediblesHitCheckPoint();
            dspdata->last_checkpoint_hit = toParamWidget;
        }

        zSceneStoreCheckPoint(checkPoints, 0);
        break;
    }
    case eEventDispatcher_ShowHud:
        zHud::hud_system::instance().show();
        break;
    case eEventDispatcher_HideHud:
        zHud::hud_system::instance().hide();
        break;
    case eEventDispatcher_FadeOut:
        xScrFxFade(&g_CLEAR, &g_BLACK, toParam[0], 1);
        break;
    case eEventDispatcherAssert:
        break;
    case eEventHDRFade:
    {
        S32 glow = toParam[1] == 0.0f ? -1 : (S32)(0.5f + toParam[1]);
        S32 darken = toParam[2] == 0.0f ? -1 : (S32)(0.5f + toParam[2]);
        xFXHighDynamicRangeSetBackground(glow, darken, toParam[0]);
        break;
    }
    case eEventPlayMovie:
    {
        xTextureManager::Get().FreeMemory();
        eFMVFile fmv = (eFMVFile)(U32)toParam[0];

        zUIIncrediblesPlayedMovie(fmv);
        const zFMVFile* file = zFMVFileGetFile(fmv);
        if (file) {
            U32 buttons = k_XPAD_A | k_XPAD_START;
            xRegion region = xSTGetLocalizationEnum();
            if (region == eRegionJP || region == eRegionKR)
                buttons |= k_XPAD_B;
            else
                buttons |= k_XPAD_C;

            const char* pMovieFileName = file->fileName; buttons |= k_XPAD_D;

            zFMVPlay(pMovieFileName, buttons, 0.1f, file->subtitleID, true, true, false);
        }
        break;
    }
    case eEventDispatcherScreenAdjustON:
        zSceneEnableScreenAdj(1);
        zSceneSetOldScreenAdj();
        break;
    case eEventDispatcherScreenAdjustOFF:
        zSceneEnableScreenAdj(0);
        break;
    case eEventForceSceneReset:
        if (globals.sceneCur->sceneID == IDTAG('U','W','0','1') || globals.sceneCur->sceneID == IDTAG('C','C','0','1')) {
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                if (!CURPLAYERS[i]->IsDead())
                    CURPLAYERS[i]->playStats.timesDefeated++;
            }
        }
        zSceneReset();
        break;
    case eEventCameraFXShake:
        xCameraFXShake(toParam[0], toParam[1], toParam[2], toParam[3], 0.0f, NULL, NULL, false);
        break;
    case eEventBulletTime:
        if (!zBulletTime_IsActive()) {
            zBulletTime_Activate(toParam[1] ? true : false, true);
            zBulletTime_SetTimer(toParam[0]);
        }
        break;
    case eEventWarpSetTask:
        currentTask = toParam[0] - 1.0f;
        if (toParam[0] != (S32)toParam[0]) {
            F32 pointer = toParam[0] - (S32)toParam[0];
            pointer *= 10.0f;
            currentPointer = pointer - 1.0f;
        } else {
            currentPointer = 0;
        }

        if (currentTask < 0 || currentTask >= MAX_TASKS) {
            currentTask = 0;
        }
        break;
    case eEventWarpSetWorld:
        currentWorld = toParam[0] - 1.0f;
        if (currentWorld < 0 || currentWorld >= MAX_WORLDS) {
            currentWorld = 0;
        }
        break;
    case eEventWarpGo:
        if (toParam[0] == 101.0f)
            zUIIncrediblesWarp(IDTAG('U','T','0','1'));
        else if (toParam[1] != 0.0f)
            zUIIncrediblesWarp(*(U32*)toParam);
        else if (toParamWidget && toParamWidget->baseType == eBaseTypeCounter)
            zUIIncrediblesWarp((xCounter*)toParamWidget);
        else if (toParam[0] != 0.0f)
            zUIIncrediblesWarpDirect(toParam[0]);
        else {
            xRumble::Manager::Get().Reset();
            zUIIncrediblesWarp(SCENE_ID_MNU_START);
        }
        break;
    case eEventSceneEnableDraw:
        if (!globals.sceneCur->pendingPortal || globals.sceneCur->pendingPortal->passet->sceneID == globals.sceneCur->sceneID) {
            zSceneEnableDrawing(globals.sceneCur, true);
        }
        break;
    case eEventSceneDisableDraw:
        zSceneEnableDrawing(globals.sceneCur, false);
        break;
    case eEventSetCameraStartOrientation:
        zCamSetStartOrientation(toParamWidgetID);
        break;
    case eEventCreditsStart:
        xCMstart((xCreditsData*)toParamWidget, toParam[0], xb);
        break;
    case eEventCreditsStop:
        xCMstop();
        break;
    case eEventCreditsSetDest:
        xCMsetDest(toParam[0], toParam[1], toParam[2], toParam[3]);
        break;
    case eEventUIEnableHDR:
        zUIMgrEnableHDR(true);
        break;
    case eEventUIDisableHDR:
        zUIMgrEnableHDR(false);
        break;
    case eEventAutoSave:
        if (globals.autoSaveFeature)
            zSaveLoad_TriggerAutoSave();
        break;
    case eEventUIXboxDemoExitToLauncher:
        if (GCN_DEMO_PARAM) {
            ResetButton::ResetSystem();
        }
        break;
    case eEventOpenBonus:
        if (toParam[0] < 0.0f)
            zUIIncrediblesPlayedMovie(-toParam[0]);
        else
            zUIIncrediblesOpenBonus(toParam[0]);
        break;
    case UNUSED_eEventFlagLevel:
        break;
    case eEventUIResetUnlockables:
        zUIIncrediblesResetGame();
        break;
    case UNUSED_eEventUIGetBattleScenes:
        break;
    case UNUSED_eEventUIIsBattleScene:
        break;
    case eEventUIUnlock:
        ((zUI*)toParamWidget)->locked = false;
        break;
    case eEventUILock:
        ((zUI*)toParamWidget)->locked = true;
        break;
    case eEventCameraFocusOnAI:
        globals.cameraAIFocus = TRUE;
        break;
    case eEventCameraFocusOnAIReset:
        globals.cameraAIFocus = FALSE;
        break;
    case eEventCameraYTrackingOn:
    case eEventCameraYTrackingReset:
        zCamSetYTracking(toEvent == eEventCameraYTrackingOn);
        break;
    case eEventPlayerWalkOnDisable:
        zCommonPlayer::WalkOnEnable(false);
        break;
    case eEventPlayerWalkOnEnable:
        zCommonPlayer::WalkOnEnable(true);
        break;
    case eEventEnable:
    case eEventDisable:
    case eEventSceneBegin:
    case eEventSceneEnd:
    case eEventRoomBegin:
    case eEventRoomEnd:
        break;
    default:
        break;
    }
}

static void WRAP_xsnd_setMusicVolume(S32 volLevel)
{
    F32 flt_snd = 0.1f * volLevel;
    flt_snd = CLAMP(flt_snd, 0.0f, 1.0f);
    xSndMixerSetVolume(xSndMixerFader_MUSIC_GROUP, flt_snd);
}

static void WRAP_xsnd_setSFXVolume(S32 volLevel)
{
    F32 flt_snd = 0.1f * volLevel;
    flt_snd = CLAMP(flt_snd, 0.0f, 1.0f);
    xSndMixerSetVolume(xSndMixerFader_SFX_GROUP, flt_snd);
}

void zDispatcher_FindWorldTask(U32 sceneID, S32& world, S32& task)
{
    char sceneName[4];
    sceneName[0] = sceneID >> 24;
    sceneName[1] = (sceneID >> 16) & 0xFF;
    sceneName[2] = (sceneID >> 8) & 0xFF;
    sceneName[3] = sceneID & 0xFF;

    world = 0;
    task = 0;

    for (S32 i = 0; i < MAX_WORLDS; i++) {
        for (S32 j = 0; j < MAX_TASKS; j++) {
            if (*(U32*)sceneName == *(U32*)worlds[i].tasks[j].id) {
                world = i + 1;
                task = j + 1;
                return;
            }
        }
    }
}
