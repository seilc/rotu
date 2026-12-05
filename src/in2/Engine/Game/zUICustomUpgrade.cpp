#include "xCommon.h"
#include "zUICustomUpgrade.h"

#include "xEntMotion.h"
#include "xEvent.h"
#include "xHud.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xTRC.h"
#include "zCommonPlayer.h"
#include "zDispatcher.h"
#include "zEvent.h"
#include "zGame.h"
#include "zGlobals.h"
#include "zPortal.h"
#include "zScene.h"
#include "zUICustomHUD.h"
#include "zUICustomMissionCompleteManager.h"
#include "zUICustomSysMessage.h"
#include "zUIIncredibles.h"
#include "zUIMgr.h"
#include "zUIText.h"

#include <stdio.h>

namespace {
zUICustomUpgrade* pCustomUpgradesColumns[2];
S32 playerCount;
const char* mriUpgradesDescription[ezCommonPlayerUpgradeType_Count] = {
    "movedescript_mri_health", "movedescript_mri_punch", "movedescript_mri_smash", "movedescript_mri_throw",
    "movedescript_mri_nuke"
};
const char* froUpgradesDescription[ezCommonPlayerUpgradeType_Count] = {
    "movedescript_fro_health", "movedescript_fro_punch", "movedescript_fro_iceglide", "movedescript_fro_freezeray",
    "movedescript_fro_nuke"
};
bool doUpdate = true;
bool doSwapEvents;
}

zCommonPlayerUpgradeType Upgrades[ezCommonPlayerUpgradeType_Count] = {
    ezCommonPlayerUpgradeType_Health, ezCommonPlayerUpgradeType_Melee, ezCommonPlayerUpgradeType_AirMelee,
    ezCommonPlayerUpgradeType_Distance, ezCommonPlayerUpgradeType_NukeCnt
};

zUICustomUpgrade* pUICustomUpgradeManager;

bool zUICustomUpgradeScreenSwapEventsHack()
{
    return doSwapEvents;
}

void zUICustomUpgradeScreenSwapEventsSetHack(bool value)
{
    doSwapEvents = value;
}

void zUICustomUpgrade::StaticSetup()
{
    playerCount = zUIGetActivePlayersAtInitiatedPause();
    S32 port[2], startidx = 0, counter = 0;

    pCustomUpgradesColumns[0]->SetLockAll(false);
    pCustomUpgradesColumns[1]->SetLockAll(false);

    if (playerCount == 1) {
        S32 active, inactive;
        port[0] = xTRCPadGetPadPort(startidx);
        if (CURPLAYERS.GetMrI() && CURPLAYERS.GetMrI()->GetPad() &&
            port[0] == CURPLAYERS.GetMrI()->GetPad()->GetPadPort()) {
            active = 0;
            inactive = 1;
        } else {
            active = 1;
            inactive = 0;
        }
        pCustomUpgradesColumns[active]->ui->padport = port[0];
        pCustomUpgradesColumns[inactive]->ui->padport = -2;
        pCustomUpgradesColumns[active]->activeItem = 0;
        pCustomUpgradesColumns[inactive]->activeItem = -1;
    } else {
        while (xTRCPadFindFirst(startidx, TRC_PadActive)) {
            port[counter++] = xTRCPadGetPadPort(startidx);
            startidx++;
        }

        bool mriPad = CURPLAYERS.GetMrI() && CURPLAYERS.GetMrI()->GetPad();
        bool froPad = CURPLAYERS.GetFrozone() && CURPLAYERS.GetFrozone()->GetPad();

        if (mriPad && froPad) {
            pCustomUpgradesColumns[0]->ui->padport = CURPLAYERS.GetMrI()->GetPad()->GetPadPort();
            pCustomUpgradesColumns[1]->ui->padport = CURPLAYERS.GetFrozone()->GetPad()->GetPadPort();
        } else if (!mriPad && !froPad) {
            pCustomUpgradesColumns[0]->ui->padport = port[0];
            pCustomUpgradesColumns[1]->ui->padport = port[1];
        } else if (mriPad && !froPad) {
            pCustomUpgradesColumns[0]->ui->padport = CURPLAYERS.GetMrI()->GetPad()->GetPadPort();
            pCustomUpgradesColumns[1]->ui->padport =
                port[0] == CURPLAYERS.GetMrI()->GetPad()->GetPadPort() ? port[1] : port[0];
        } else {
            pCustomUpgradesColumns[1]->ui->padport = CURPLAYERS.GetFrozone()->GetPad()->GetPadPort();
            pCustomUpgradesColumns[0]->ui->padport =
                port[0] == CURPLAYERS.GetFrozone()->GetPad()->GetPadPort() ? port[1] : port[0];
        }

        pCustomUpgradesColumns[0]->activeItem = 0;
        pCustomUpgradesColumns[1]->activeItem = 0;
    }

    pCustomUpgradesColumns[0]->RefreshAll();
    pCustomUpgradesColumns[1]->RefreshAll();

    if (playerCount == 2 && zUIIncrediblesGetPauseType() != PAUSE_STATS) {
        S32 pauseport = zUIGetPadPortInitiatedPause();
        if (pauseport != -1) {
            if (pauseport == CURPLAYERS.GetMrI()->GetPad()->GetPadPort()) {
                pCustomUpgradesColumns[1]->DeselectActive();
                pCustomUpgradesColumns[1]->SetLockAll(true);
            } else {
                pCustomUpgradesColumns[0]->DeselectActive();
                pCustomUpgradesColumns[0]->SetLockAll(true);
            }
        }
    }
}

zUICustomUpgrade::zUICustomUpgrade(zUI* ui) : zUICustom(ui)
{
}

void zUICustomUpgrade::Init()
{
    columnNum = ui->asset->customWidget;
    numItems = 0;
    firstTime = true;
    numItems = ezCommonPlayerUpgradeType_Count;
    upgrades = (zUIText**)zUIAllocStaticMemory(numItems * sizeof(zUIText*));
    counts = (zUIText**)zUIAllocStaticMemory(numItems * sizeof(zUIText*));
    pCustomUpgradesColumns[columnNum] = this;
    leftDescText = (zUIText*)zSceneFindObject(xStrHash("UI UPGRADE LEFT DESCRIPTION "));
    rightDescText = (zUIText*)zSceneFindObject(xStrHash("UI UPGRADE RIGHT DESCRIPTION "));
    continueText = (zUIText*)zSceneFindObject(xStrHash("UI UPGRADE CONTINUE TEXT"));
}

void zUICustomUpgrade::Reset()
{
    zUICustom::Reset();
}

void zUICustomUpgrade::Setup()
{
    zUIText* menuitem;
    S32 i;
    const char* leftOrRight;

    zUICustom::Setup();

    leftOrRight = columnNum == 0 ? "LEFT" : "RIGHT";
    for (i = 0; i < numItems; i++) {
        char buffer[128];
        sprintf(buffer, "UI UPGRADE %s STAT %d", leftOrRight, i + 1);
        menuitem = (zUIText*)zSceneFindObject(xStrHash(buffer));
        upgrades[i] = menuitem;
        sprintf(buffer, "UI UPGRADE %s COUNT %d", leftOrRight, i + 1);
        menuitem = (zUIText*)zSceneFindObject(xStrHash(buffer));
        counts[i] = menuitem;
    }

    soundFXDeny = zSceneFindObject(xStrHash("SFX_ERROR"));
    soundFXConfirm = zSceneFindObject(xStrHash("SFX_CONFIRM"));
    soundFXLeft = zSceneFindObject(xStrHash("SFX_LEFT"));
    soundFXRight = zSceneFindObject(xStrHash("SFX_RIGHT"));
    soundFXUp = zSceneFindObject(xStrHash("SFX_UP"));
    soundFXDown = zSceneFindObject(xStrHash("SFX_DOWN"));
}

void zUICustomUpgrade::Exit()
{
    zUICustom::Exit();
}

void zUICustomUpgrade::SwapSides(S16 active, S16 inactive)
{
    pCustomUpgradesColumns[active]->ui->padport = ui->padport;
    pCustomUpgradesColumns[inactive]->ui->padport = -2;
    pCustomUpgradesColumns[inactive]->DeselectActive();
    pCustomUpgradesColumns[active]->activeItem = activeItem;
    pCustomUpgradesColumns[inactive]->activeItem = -1;
    pCustomUpgradesColumns[active]->SelectActive();
}

void zUICustomUpgrade::SelectActive()
{
    if (activeItem >= 0) {
        SetUpgradeDescriptionText();
        upgrades[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
        upgrades[activeItem]->Signal(eEventUIFocusOn_Select);
        counts[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
        counts[activeItem]->Signal(eEventUIFocusOn_Select);
    }
}

void zUICustomUpgrade::DeselectActive()
{
    if (activeItem >= 0) {
        upgrades[activeItem]->HandleEvent(ui, eEventUIFocusOff_Unselect);
        counts[activeItem]->HandleEvent(ui, eEventUIFocusOff_Unselect);
        upgrades[activeItem]->Signal(eEventUIFocusOff_Unselect);
        counts[activeItem]->Signal(eEventUIFocusOff_Unselect);
    }
}

void zUICustomUpgrade::RefreshAll()
{
    for (S32 i = 0; i < numItems; i++) {
        en_xEventTags event = i == activeItem ? eEventUIFocusOn_Select : eEventUIFocusOff_Unselect;
        upgrades[i]->HandleEvent(ui, event);
        counts[i]->HandleEvent(ui, event);
        upgrades[i]->Signal(event);
        counts[i]->Signal(event);
    }
}

void zUICustomUpgrade::SetLockAll(bool lock)
{
    for (S32 i = 0; i < numItems; i++) {
        upgrades[i]->locked = lock;
        counts[i]->locked = lock;
        if (lock) {
            upgrades[i]->current.color.a = 75;
            counts[i]->current.color.a = 75;
        } else {
            upgrades[i]->current.color.a = 255;
            counts[i]->current.color.a = 255;
        }
    }
}

void zUICustomUpgrade::PreUpdate(F32 dt)
{
    zUICustom::PreUpdate(dt);

    for (S32 i = 0; i < numItems; i++) {
        zCommonPlayerUpgradeLevel meleeUpgrade = ((zCommonPlayer*)pPlayer)->GetUpgradeLevel(Upgrades[i]);
        char buffer[128];
        sprintf(buffer, "%s UPGRADE ICON %d", brainID == PLAYER_TYPE_FROZONE ? "FRO" : "MRI", meleeUpgrade);
        counts[i]->SetText(xTextFindString(xStrHash(buffer)));
    }

    if (playerCount == 2) {
        if (zUIIncrediblesGetPauseType() != PAUSE_STATS) {
            S32 pauseport = zUIGetPadPortInitiatedPause();
            if (pauseport != -1) {
                if (pauseport == CURPLAYERS.GetMrI()->GetPad()->GetPadPort()) {
                    SetContinueTextVisibility(
                        pUICustomHUDManager->IsMRIFullUpgraded() ||
                        ((zCommonPlayer*)CURPLAYERS.GetMrI())->GetAvailableUpgradePoints() == 0);
                } else {
                    SetContinueTextVisibility(
                        pUICustomHUDManager->IsFROFullUpgraded() ||
                        ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetAvailableUpgradePoints() == 0);
                }
            }
        } else {
            SetContinueTextVisibility(
                (pUICustomHUDManager->IsMRIFullUpgraded() && pUICustomHUDManager->IsFROFullUpgraded()) ||
                (((zCommonPlayer*)CURPLAYERS.GetMrI())->GetAvailableUpgradePoints() == 0 &&
                 ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetAvailableUpgradePoints() == 0));
        }
    } else {
        SetContinueTextVisibility(
            pCustomUpgradesColumns[1]->ui->padport < 0
                ? pUICustomHUDManager->IsMRIFullUpgraded() ||
                      ((zCommonPlayer*)CURPLAYERS.GetMrI())->GetAvailableUpgradePoints() == 0
                : pUICustomHUDManager->IsFROFullUpgraded() ||
                      ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetAvailableUpgradePoints() == 0);
    }

    if (!zUIGetTimer()) {
        doUpdate = true;
    }
}

void zUICustomUpgrade::SetContinueTextVisibility(bool visible)
{
    if (visible) {
        continueText->visible = false;
    } else {
        continueText->visible = true;
    }
}

void zSystemMessageUpgradeCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    zUI* ui = (zUI*)to;
    zUICustom* zuicust;

    switch (toEvent) {
    case eEventUpgradePowerUp:
        ui->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        if (pCustomUpgradesColumns[0]->IsActive()) {
            pCustomUpgradesColumns[0]->SetUpgradeDescriptionText();
        } else if (pCustomUpgradesColumns[1]->IsActive()) {
            pCustomUpgradesColumns[1]->SetUpgradeDescriptionText();
        }
        if (((zCommonPlayer*)CURPLAYERS.GetMrI())->GetAvailableUpgradePoints() == 0) {
            zEntEvent(zSceneFindObject(xStrHash("UI HUD MRI UPGRADE AURA ON COUNTER")), eEventCount0);
        }
        if (((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetAvailableUpgradePoints() == 0) {
            zEntEvent(zSceneFindObject(xStrHash("UI HUD FRO UPGRADE AURA ON COUNTER")), eEventCount0);
        }
        break;
    }

    zuicust = ui->custom;
    ((zUICustomUpgrade*)zuicust)->RefreshAll();
}

bool zUICustomUpgrade::IsSignalAllowed(U32 toEvent)
{
    switch (toEvent) {
    case eEventPadPressTriangle:
    case eEventPadPressSelect:
        if (!doUpdate) {
            zUISetTimer(0.7f);
            return false;
        }
        break;
    }

    return true;
}

bool zUICustomUpgrade::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    static S32 lameCount = 0;
    zUIText* ui_text = (zUIText*)ui;
    S32 currentval = 0;
    U32 toUpgrade;

    switch (toEvent) {
    case eEventUISetMotion:
        if (zGameIsPaused()) {
            doUpdate = false;
            doSwapEvents = true;
            if (firstTime) {
                zUISetTimer(0.7f);
                lameCount = 2;
                firstTime = false;
                StaticSetup();
            }
            if (lameCount == 2) {
                zUI::bAllowSelectInput = false;
            }
            if (columnNum == 0) {
                pPlayer = CURPLAYERS.GetMrI();
            } else {
                pPlayer = CURPLAYERS.GetFrozone();
            }
            brainID = pPlayer->brain_id;
        }
        break;

    case eEventUIMotionFinishedIn:
        doUpdate = true;
        zUI::bAllowSelectInput = true;
        break;

    case eEventVisible:
    {
        char buffer[256];
        sprintf(buffer, "%s_%dc", mriUpgradesDescription[0],
                ((zCommonPlayer*)CURPLAYERS.GetMrI())->GetUpgradeLevel(Upgrades[0]));
        leftDescText->SetText(xTextFindString(xStrHash(buffer)));
        sprintf(buffer, "%s_%dc", froUpgradesDescription[0],
                ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetUpgradeLevel(Upgrades[0]));
        rightDescText->SetText(xTextFindString(xStrHash(buffer)));
        break;
    }

    case eEventUpgradePowerUp:
        toUpgrade = *toParam;
        currentval = ((zCommonPlayer*)pPlayer)->GetUpgradeLevel((zCommonPlayerUpgradeType)toUpgrade);
        ((zCommonPlayer*)pPlayer)->SetUpgrade((zCommonPlayerUpgradeType)toUpgrade, (zCommonPlayerUpgradeLevel)(currentval + 1));
        break;

    case eEventPadPressX:
        if (((zCommonPlayer*)pPlayer)->GetUpgradeLevel(Upgrades[activeItem]) != ezCommonPlayerUpgradeLevel_Level2 &&
            ((zCommonPlayer*)pPlayer)->GetAvailableUpgradePoints() > 0) {
            zEntEvent(soundFXConfirm, eEventPlay);
            F32 toParams[4] = { Upgrades[activeItem] };
            S32 level = ((zCommonPlayer*)pPlayer)->GetUpgradeLevel(Upgrades[activeItem]);
            char buffer[256];
            if (pPlayer == CURPLAYERS.GetMrI()) {
                sprintf(buffer, "%s_%du", mriUpgradesDescription[activeItem], level + 1);
            } else {
                sprintf(buffer, "%s_%du", froUpgradesDescription[activeItem], level + 1);
            }
            pSysMessageManager->Signal(ui, eEventUISysMessageWaitResponse);
            ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->ShowSystemMessage(
                zSystemMessageUpgradeCB, eEventUISysMessageWaitResponse, eEventUpgradePowerUp, toParams, ui, NULL, 0,
                xTextFindString(xStrHash(buffer)));
            RefreshAll();
        } else {
            zEntEvent(soundFXDeny, eEventPlay);
        }
        break;

    case eEventPadPressSelect:
        doUpdate = false;
        zUISetTimer(0.7f);
        break;

    case eEventPadPressTriangle:
        doUpdate = false;
        pCustomUpgradesColumns[0]->SetLockAll(false);
        pCustomUpgradesColumns[1]->SetLockAll(false);
        if (globals.sceneCur->pendingPortal && globals.sceneCur->pendingPortal->passet)
            ZDSP_elcb_event(from, from, eEventDispatcher_SetGameState_SceneSwitch, toParam, toParamWidget, toParamWidgetID);
        else {
            zUI* controller = (zUI*)zSceneFindObject(xStrHash("UI UPGRADE SCREEN"));
            controller->Signal(eEventPadPressTriangle);
        }
        break;

    case eEventPadPressRight:
        if (playerCount == 1) {
            SwapSides(1, 0);
            zEntEvent(soundFXRight, eEventPlay);
        }
        break;

    case eEventPadPressLeft:
        if (playerCount == 1) {
            SwapSides(0, 1);
            zEntEvent(soundFXLeft, eEventPlay);
        }
        break;

    case eEventPadPressUp:
        if (activeItem > 0) {
            DeselectActive();
            activeItem--;
            SelectActive();
            upgrades[activeItem]->Signal(eEventSuccess);
            zEntEvent(soundFXUp, eEventPlay);
        } else {
            upgrades[activeItem]->Signal(eEventFailure);
            zEntEvent(soundFXDeny, eEventPlay);
        }
        break;

    case eEventPadPressDown:
        if (activeItem < numItems - 1) {
            DeselectActive();
            activeItem++;
            SelectActive();
            upgrades[activeItem]->Signal(eEventSuccess);
            zEntEvent(soundFXDown, eEventPlay);
        } else {
            upgrades[activeItem]->Signal(eEventFailure);
            zEntEvent(soundFXDeny, eEventPlay);
        }
        break;

    case eEventInvisible:
        if (--lameCount == 0) {
            zUICustomMissionComplete_SetAllowPaused(false);
            zUI::bAllowSelectInput = true;
            doUpdate = true;
            firstTime = true;
            doSwapEvents = false;
            zUISetTimer(0.7f);
        }
        break;
    }

    return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zUICustomUpgrade::SetUpgradeDescriptionText()
{
    S32 level = ((zCommonPlayer*)pPlayer)->GetUpgradeLevel(Upgrades[activeItem]);
    char buffer[256];

    if (pPlayer == CURPLAYERS.GetMrI()) {
        sprintf(buffer, "%s_%dc", mriUpgradesDescription[activeItem], level);
        leftDescText->SetText(xTextFindString(xStrHash(buffer)));
    } else {
        sprintf(buffer, "%s_%dc", froUpgradesDescription[activeItem], level);
        rightDescText->SetText(xTextFindString(xStrHash(buffer)));
    }
}
