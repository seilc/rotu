#include "xCommon.h"
#include "zUICustomControllerManager.h"

#include "xEvent.h"
#include "xFont.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xTRC.h"
#include "zConfiguration.h"
#include "zEvent.h"
#include "zFrozonePlayer.h"
#include "zGlobals.h"
#include "zMrIncrediblePlayer.h"
#include "zPad.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zUI.h"
#include "zUICustomSysMessage.h"
#include "zUIIncredibles.h"
#include "zUIImage.h"
#include "zUIText.h"

namespace {
bool mriIsOnTheLeft = true;
S32 secondPlayerPort = -1;
S32 totalPlayers = -1;
S32 sysMsgType = -1;

void zSystemEventCB(xBase*, xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventSys_Nope:
        if (totalPlayers == 2) {
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                zPad* pad = CURPLAYERS[i]->GetPad();
                S32 port = -1;
                switch (sysMsgType) {
                case 0:
                    port = pUICustomControllerManager->portPressedStart;
                    break;
                case 1:
                    port = secondPlayerPort;
                    break;
                }
                if (port == pad->GetPadPort()) {
                    pad->ReleasePad();
                    CURPLAYERS[i]->MakeAIPlayer();
                    zEntEvent(pUICustomControllerManager->GetUI(), eEventUIMainMenuSecondPlayerDrop);
                    if (!xTRCPadIsPort(port, TRC_PadMissing)) {
                        if (xTRCPadGetPadStatePort(port) == TRC_PadStateMissingDuringGameplay) {
                            xTRCPadSetStatePadPort(port, TRC_Unknown);
                            xTRCPadSetPadStatePort(port, TRC_PadStateUnknown);
                            xTRCPadRemove(port);
                        } else {
                            xTRCPadSetStatePadPort(port, TRC_PadInserted);
                        }
                    } else {
                        xTRCPadSetStatePadPort(port, TRC_Unknown);
                        xTRCPadSetPadStatePort(port, TRC_PadStateUnknown);
                        xTRCPadRemove(port);
                    }
                    xTRCPadReOrder();
                    break;
                }
            }
        } else {
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                if (!CURPLAYERS[i]->Get_humanPlayer()) {
                    if (mriIsOnTheLeft) {
                        CURPLAYERS.GetFrozone()->MakeHumanPlayerPort(secondPlayerPort, !CURPLAYERS[i]->Get_defeated());
                        zPlayerFROSetLastUsedPad(secondPlayerPort);
                    } else {
                        CURPLAYERS.GetMrI()->MakeHumanPlayerPort(secondPlayerPort, !CURPLAYERS[i]->Get_defeated());
                        zPlayerMRISetLastUsedPad(secondPlayerPort);
                    }
                    xTRCPadSetStatePadPort(secondPlayerPort, TRC_PadActive);
                    xTRCPadReOrder();
                    zEntEvent(pUICustomControllerManager->GetUI(), eEventUIMainMenuSecondPlayerJoin);
                    if (globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
                        for (S32 j = 0; j < k_MAX_TRC_PADS; j++) {
                            if ((xTRCPadIsPort(j, TRC_PadActive) ||
                                 xTRCPadGetPadStatePort(j) == TRC_PadStateMissingDuringGameplay) &&
                                j != secondPlayerPort) {
                                if (!mriIsOnTheLeft) {
                                    CURPLAYERS.GetFrozone()->MakeHumanPlayerPort(j, !CURPLAYERS[i]->Get_defeated());
                                    zPlayerFROSetLastUsedPad(j);
                                } else {
                                    CURPLAYERS.GetMrI()->MakeHumanPlayerPort(j, !CURPLAYERS[i]->Get_defeated());
                                    zPlayerMRISetLastUsedPad(j);
                                }
                            }
                        }
                    }
                    break;
                }
            }
        }
        break;
    }
}
} // namespace

zUICustomControllerManager* pUICustomControllerManager;

zUICustomControllerManager::zUICustomControllerManager(zUI* ui) : zUICustom(ui)
{
    acceptText = NULL;
    characterSelectText = NULL;
    backText = NULL;
}

void zUICustomControllerManager::Init()
{
    portPressedStart = -1;
    acceptText = (zUIText*)zSceneFindObject(xStrHash("UIS SELECT ACCEPT TEXT"));
    backText = (zUIText*)zSceneFindObject(xStrHash("UIS SELECT BACK TEXT"));
    secondPlayerText = (zUIText*)zSceneFindObject(xStrHash("UIS SELECT ACCEPT PLYR2 TEXT"));
    characterSelectText = (zUIText*)zSceneFindObject(xStrHash("UIS SELECT CHARACTER TEXT"));
    infoText = (zUIText*)zSceneFindObject(xStrHash("UIS SELECT INFO TEXT"));
    infoImage = (zUIImage*)zSceneFindObject(xStrHash("UIS SELECT PAD IMG"));
}

void zUICustomControllerManager::ResetMriOnLeft()
{
    if (!mriIsOnTheLeft) {
        zConfigSwitchPlayers(IDTAG('U','T','0','1'));
        mriIsOnTheLeft = true;
    }
}

void zUICustomControllerManager::SwapPlayerPadPorts()
{
    if (xTRCPadCountWereActiveTotal() == 2) {
        zPad* mriPad = CURPLAYERS.GetMrI()->GetPad();
        zPad* froPad = CURPLAYERS.GetFrozone()->GetPad();
        S32 froPort = froPad->GetPadPort();
        S32 mriPort = mriPad->GetPadPort();
        mriPad->SetPadPort(froPort);
        froPad->SetPadPort(mriPort);
        zPlayerMRISetLastUsedPad(froPort);
        zPlayerFROSetLastUsedPad(mriPort);
    }
}

bool zUICustomControllerManager::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                             U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventPadPressRight:
        if (mriIsOnTheLeft) {
            zConfigSwitchPlayers(IDTAG('U','T','0','1'));
            mriIsOnTheLeft = false;
            SwapPlayerPadPorts();
        }
        break;
    case eEventPadPressLeft:
        if (!mriIsOnTheLeft) {
            zConfigSwitchPlayers(IDTAG('U','T','0','1'));
            mriIsOnTheLeft = true;
            SwapPlayerPadPorts();
        }
        break;
    case eEventPadPressX:
        if (xTRCPadCountWereActiveTotal() == 2) {
            zUIAutoScreenManagerFocusOnSelect();
            zEntEvent(ui, eEventSuccess);
        }
        break;
    case eEventPadPressStart:
        totalPlayers = xTRCPadCountWereActiveTotal();
        sysMsgType = 0;
        if (totalPlayers == 2)
            ShowSystemMessage(from, xStrHash("UI TXT JOIN DROP MSG"));
        else {
            S32 startidx = 0;
            if (!xTRCPadFindFirstPadState(startidx, TRC_PadStateMissingDuringGameplay))
                acceptText->visible = true;
            characterSelectText->visible = true;
            ShowSystemMessage(from, xStrHash("UI TXT JOIN GAME MSG"));
        }
        break;
    case eEventUISignalActivatedScreen:
        zUIAutoScreenManagerFocusOffUnselect();
        if (xTRCPadCountWereActiveTotal() == 2) {
            acceptText->visible = true;
            characterSelectText->visible = true;
            secondPlayerText->current.color.r = 220;
            secondPlayerText->current.color.g = 140;
            secondPlayerText->current.color.b = 40;
            zEntEvent(infoImage, eEventVisible);
        }
        if (!mriIsOnTheLeft) {
            zEntEvent(secondPlayerText, eEventUISelect);
        }
        break;
    case eEventUISignalActivateScreen:
        zUIIncrediblesSetPauseType(PAUSE_MAINMENU);
        if (xTRCPadCountWereActiveTotal() == 1) {
            secondPlayerPort = -1;
            infoText->SetText(xTextFindString(xStrHash("UIS TXT SELECT PLYR 2")));
        }
        break;
    case eEventUISignalDeactivatedScreen:
        zEntEvent(ui, eEventUIFocusOff_Unselect);
        break;
    case eEventUISignalDeactivateScreen:
        characterSelectText->visible = false;
        zUIIncrediblesSetPauseType(PAUSE_NORMAL);
        break;
    case eEventUISysMessageActionDeclined:
    case eEventUISysMessageActionCanceled:
        switch (sysMsgType) {
        case 0:
            if (totalPlayers == 1) {
                acceptText->visible = false;
                characterSelectText->visible = false;
                xTRCPadSetStatePadPort(pUICustomControllerManager->portPressedStart, TRC_PadInserted);
                xTRCPadReOrder();
            }
            zUIAutoScreenManagerFocusOffUnselect();
            break;
        case 1:
            break;
        }
        break;
    case eEventUISysMessageActionConfirmed:
        switch (sysMsgType) {
        case 0:
            if (totalPlayers == 1) {
                acceptText->visible = true;
                characterSelectText->visible = true;
                secondPlayerText->current.color.r = 220;
                secondPlayerText->current.color.g = 140;
                secondPlayerText->current.color.b = 40;
                infoText->SetText(xTextFindString(xStrHash("UIS TXT PRESS START TO DROP")));
                zEntEvent(infoImage, eEventVisible);
                secondPlayerPort = pUICustomControllerManager->portPressedStart;
            } else {
                acceptText->visible = false;
                characterSelectText->visible = false;
                secondPlayerText->current.color.r = 0;
                secondPlayerText->current.color.g = 0;
                secondPlayerText->current.color.b = 0;
                infoText->SetText(xTextFindString(xStrHash("UIS TXT SELECT PLYR 2")));
                zEntEvent(infoImage, eEventInvisible);
            }
            zUIAutoScreenManagerFocusOffUnselect();
            break;
        case 1:
            totalPlayers = 2;
            zSystemEventCB(NULL, NULL, eEventSys_Nope, NULL, NULL, 1);
            ResetMriOnLeft();
            zUIAutoScreenManagerFocusOnSelect();
            zSendUIEvent("UI PREV SCREEN HANDLER", eEventPadPressTriangle);
            break;
        }
        break;
    case eEventPadPressTriangle:
        if (xTRCPadCountWereActiveTotal() == 2) {
            sysMsgType = 1;
            pSysMessageManager->Signal(ui, eEventUISysMessageWaitResponse);
            ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->ShowSystemMessage(NULL, eEventUISysMessageWaitResponse, 0, NULL, from, NULL, 0, xTextFindString(xStrHash("UIS TXT RETURN TO MAIN MENU TXT")));
        } else {
            ResetMriOnLeft();
            zUIAutoScreenManagerFocusOnSelect();
            zSendUIEvent("UI PREV SCREEN HANDLER", eEventPadPressTriangle);
        }
        break;
    default:
        break;
    }

    return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zUICustomControllerManager::ShowSystemMessage(xBase* from, U32 strHash)
{
    pSysMessageManager->Signal(ui, eEventUISysMessageWaitResponse);
    F32 toParams[4] = { 0.0f, 1.0f, 0.0f, 0.0f };
    ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->SetPortInititatedSystemMessage(portPressedStart);
    ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->ShowSystemMessage(zSystemEventCB,
                                                                                eEventUISysMessageWaitResponse, eEventSys_Nope, toParams, from, NULL, 0, xTextFindString(strHash));
}
