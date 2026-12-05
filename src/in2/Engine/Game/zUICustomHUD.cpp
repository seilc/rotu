#include "xCommon.h"
#include "zUICustomHUD.h"

#include "iFile.h"
#include "xEvent.h"
#include "xIni.h"
#include "xModel.h"
#include "xSpacePartitionTree.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xutil.h"
#include "zCommonPlayer.h"
#include "zConfiguration.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zHudExperiencePointMeter.h"
#include "zScene.h"
#include "zUICustomGenericHUD.h"
#include "zUIModel.h"
#include "zUIText.h"
#include "zUIUVs.h"

#include <stdio.h>
#include <string.h>

namespace {

F32 healthBarRatioMRI = 0.25f;
F32 healthBarRatioFRO = 0.25f;
F32 healthBarRatioMRI_States[3];
F32 healthBarRatioFRO_States[3];
F32 healthBarOffset = 0.03125f;
F32 healthBarOffsetDefeated = 0.05f;
bool mriMasterCheat;
bool froMasterCheat;

} // namespace

zUICustomHUDManager* pUICustomHUDManager;

void zUICustomHUDParseINI(const char* filename)
{
    U32 size;
    xIniSection* sections = NULL;

    void* buf = iFileLoad(filename, NULL, &size);
    if (!buf) {
        return;
    }

    xIniFile* ini = xIniParse((char*)buf, size);
    if (ini) {
        healthBarRatioMRI_States[0] = xIniGetFloat(ini, "healthBarRatioMRI_State0", 0.25f);
        healthBarRatioMRI_States[1] = xIniGetFloat(ini, "healthBarRatioMRI_State1", 0.1875f);
        healthBarRatioMRI_States[2] = xIniGetFloat(ini, "healthBarRatioMRI_State2", 0.125f);
        healthBarRatioFRO_States[0] = xIniGetFloat(ini, "healthBarRatioFRO_State0", 0.25f);
        healthBarRatioFRO_States[1] = xIniGetFloat(ini, "healthBarRatioFRO_State1", 0.1875f);
        healthBarRatioFRO_States[2] = xIniGetFloat(ini, "healthBarRatioFRO_State2", 0.125f);
        healthBarOffset = xIniGetFloat(ini, "healthBarOffset", 0.03125f);
        healthBarOffsetDefeated = xIniGetFloat(ini, "healthBarOffsetDefeated", 0.0625f);

        S32 count = 0;
        sections = (xIniSection*)RwMalloc(ini->NumSections * sizeof(xIniSection), rwMEMHINTDUR_NADURATION);

        quicksort_istr(ini->Sections, ini->NumSections, sizeof(xIniSection));

        xIniSection* isec = ini->Sections;
        xIniSection* end_isec = isec + ini->NumSections;
        xIniSection* osec = sections;
        for (; isec != end_isec; isec++) {
            if (isec > ini->Sections && stricmp(isec->sec, isec[-1].sec) == 0) {
                continue;
            }

            *osec = *isec;
            osec++;
            count++;
        }

        zUIModelUVs_Init(count);

        xIniSection* sec = sections;
        for (S32 i = 0; i < ini->NumSections; i++, sec++) {
            if (sec->sec) {
                zUIModelUVs_Init(xStrHash(sec->sec), ini->Values + sec->first, sec->count);
            }
        }
    }

    if (buf) {
        RwFree(buf);
    }

    if (ini) {
        xIniDestroy(ini);
    }

    if (sections) {
        RwFree(sections);
    }
}

zUICustomHUDManager::zUICustomHUDManager(zUI* ui) : zUICustom(ui)
{
    healthPly1Text = NULL;
    healthPly2Text = NULL;
    hudOn = false;
    defeatedCount = 0;
    pUICustomHUDManager = this;
}

bool zUICustomHUDManager::GetMRIMasterCheat()
{
    return mriMasterCheat;
}

bool zUICustomHUDManager::GetFROMasterCheat()
{
    return froMasterCheat;
}

void zUICustomHUDManager::PowerUpMRIAdd(U32 level)
{
    char name[256];

    sprintf(name, "UI HUD_NUKE_ENABLED_MRI %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventVisible);
    sprintf(name, "UI HUD_NUKE_DISABLED_MRI %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventInvisible);

    F32 params[4] = { level };
    zEntEvent(ui, eEventUIHUDMRIPowerUpAdd, params);
}

void zUICustomHUDManager::PowerUpFROAdd(U32 level)
{
    char name[256];

    sprintf(name, "UI HUD_NUKE_ENABLED_FRO %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventVisible);
    sprintf(name, "UI HUD_NUKE_DISABLED_FRO %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventInvisible);

    F32 params[4] = { level };
    zEntEvent(ui, eEventUIHUDFROPowerUpAdd, params);
}

void zUICustomHUDManager::PowerUpMRIRemove(U32 level)
{
    char name[256];

    sprintf(name, "UI HUD_NUKE_DISABLED_MRI %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventVisible);
    sprintf(name, "UI HUD_NUKE_ENABLED_MRI %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventInvisible);

    F32 params[4] = { level };
    zEntEvent(ui, eEventUIHUDMRIPowerUpRemove, params);
}

void zUICustomHUDManager::PowerUpFRORemove(U32 level)
{
    char name[256];

    sprintf(name, "UI HUD_NUKE_DISABLED_FRO %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventVisible);
    sprintf(name, "UI HUD_NUKE_ENABLED_FRO %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventInvisible);

    F32 params[4] = { level };
    zEntEvent(ui, eEventUIHUDFROPowerUpRemove, params);
}

void zUICustomHUDManager::PowerUpMRIUpgrade(U32 level)
{
    char name[256];

    sprintf(name, "UI HUD_NUKE_DISABLED_MRI %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventVisible);
    sprintf(name, "UI HUD_NUKE_UNAVAILABLE_MRI %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventInvisible);

    F32 params[4] = { level };
    zEntEvent(ui, eEventUIHUDMRIPowerUpUpgrade, params);
}

void zUICustomHUDManager::PowerUpFROUpgrade(U32 level)
{
    char name[256];

    sprintf(name, "UI HUD_NUKE_DISABLED_FRO %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventVisible);
    sprintf(name, "UI HUD_NUKE_UNAVAILABLE_FRO %d", level);
    zEntEvent(zSceneFindObject(xStrHash(name)), eEventInvisible);

    F32 params[4] = { level };
    zEntEvent(ui, eEventUIHUDFROPowerUpUpgrade, params);
}

void zUICustomHUDManager::PlayerEnterDefeated()
{
    defeatedCount++;
}

void zUICustomHUDManager::PlayerExitDefeated()
{
    if (defeatedCount) {
        defeatedCount--;
    }
}

void zUICustomHUDManager::ResetUVs()
{
    zUIUVs_Reset(logoMRI->GetModel()->Data, logoMRI->GetUVs());
    zUIUVs_Reset(logoFRO->GetModel()->Data, logoFRO->GetUVs());
    zUIUVs_Reset(barMRI->GetModel()->Data, barMRI->GetUVs());
    zUIUVs_Reset(barFRO->GetModel()->Data, barFRO->GetUVs());
}

bool zUICustomHUDManager::IsPlayerHUDInState(S32 state)
{
    zUI* icon;

    switch (state) {
    case eEventUIHUDPlayerFROCloseFollow:
        icon = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_FRO_CLOSEFOLLOW"));
        break;
    case eEventUIHUDPlayerMRICloseFollow:
        icon = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_MRI_CLOSEFOLLOW"));
        break;
    case eEventUIHUDPlayerFROFollow:
        icon = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_FRO_FOLLOW"));
        break;
    case eEventUIHUDPlayerMRIFollow:
        icon = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_MRI_FOLLOW"));
        break;
    default:
        return false;
    }

    return icon->visible;
}

bool zUICustomHUDManager::HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventRoomEnd:
    {
        S32 i;
        for (i = 0; i < CURPLAYERS.size(); i++) {
            if (!CURPLAYERS[i]->Get_defeated()) {
                break;
            }
        }

        if (i < 2) {
            break;
        }
    }
    case eEventSceneBegin:
    {
        xBase* froCounter = zSceneFindObject(xStrHash("UI HUD FRO LEFT COUNTER"));
        xBase* mriCounter = zSceneFindObject(xStrHash("UI HUD MRI LEFT COUNTER"));

        if (zConfig_getPlayerEnum(globals.sceneCur->sceneID, 0) == MR_INCREDIBLE_OLD_FIT) {
            zEntEvent(mriCounter, eEventCount1);
            zEntEvent(froCounter, eEventCount0);
        } else {
            zEntEvent(mriCounter, eEventCount0);
            zEntEvent(froCounter, eEventCount1);
        }
        break;
    }
    case eEventSceneEnter:
        for (S32 i = 0; i < eHUDIcon_Count; i++) {
            zEntEvent(iconsMRI[i], eEventInvisible);
            zEntEvent(iconsFRO[i], eEventInvisible);
        }
        break;
    case eEventVisible:
        if (!globals.enableHUD || globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
            return true;
        }

        defeatedCount = 0;
        zEntEvent(ui, eEventUIHUDOn);
        ResetUVs();

        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            zPlayer* player = CURPLAYERS[i];

            if (player->Get_humanPlayer()) {
                if (CURPLAYERS.GetMrI() == player) {
                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIActive);
                    SetHealthBarMRI(((zCommonPlayer*)CURPLAYERS[i])->GetUpgradeLevel(ezCommonPlayerUpgradeType_Health) + 1);
                    ResetUVs();
                    SetHealthRatioMRI(player->GetHealthRatio(), player->Get_defeated(), false);
                } else {
                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROActive);
                    SetHealthBarFRO(((zCommonPlayer*)CURPLAYERS[i])->GetUpgradeLevel(ezCommonPlayerUpgradeType_Health) + 1);
                    ResetUVs();
                    SetHealthRatioFRO(player->GetHealthRatio(), player->Get_defeated(), false);
                }
            } else {
                if (CURPLAYERS.GetMrI() == player) {
                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIFollow);
                    SetHealthBarMRI(((zCommonPlayer*)CURPLAYERS[i])->GetUpgradeLevel(ezCommonPlayerUpgradeType_Health) + 1);
                    ResetUVs();
                    SetHealthRatioMRI(player->GetHealthRatio(), player->Get_defeated(), false);
                } else {
                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROFollow);
                    SetHealthBarFRO(((zCommonPlayer*)CURPLAYERS[i])->GetUpgradeLevel(ezCommonPlayerUpgradeType_Health) + 1);
                    ResetUVs();
                    SetHealthRatioFRO(player->GetHealthRatio(), player->Get_defeated(), false);
                }
            }

            SetPowerUps(i);
        }

        zEntEvent(zSceneFindObject(xStrHash("UI HUD FRO LEFT COND")), eEventEvaluate);

        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            CheckExpPointsPly1(i);
            CheckExpPointsPly2(i);
        }

        hudOn = true;

        if (zSceneSwitchedPlayersOnInit()) {
            zConfigSwitchPlayers(globals.sceneCur->sceneID);
        }

        zSceneRestorePlayersOnInit();

        if (!mriMasterCheat && IsMRIFullUpgraded()) {
            SetHealthBars();
            SetPowerUps(0);
            SetExpPointsRatioMRI(1.0f);
            SetMRIMasterCheat(true);
        }

        if (!froMasterCheat && IsFROFullUpgraded()) {
            SetHealthBars();
            // BUG: sets Mr. Incredible's power-ups and ratio, not Frozone's
            SetPowerUps(0);
            SetExpPointsRatioMRI(1.0f);
            SetFROMasterCheat(true);
        }
        break;
    case eEventSceneEnd:
        zUIUVs_Reset(logoMRI->GetModel()->Data, logoMRI->GetUVs());
        zUIUVs_Reset(logoFRO->GetModel()->Data, logoFRO->GetUVs());
        zUIUVs_Reset(barMRI->GetModel()->Data, barMRI->GetUVs());
        zUIUVs_Reset(barFRO->GetModel()->Data, barFRO->GetUVs());
        defeatedCount = 0;
        HideHUD();
        break;
    case eEventUIHUDSwitchPlayers:
        break;
    }

    return true;
}

bool zUICustomHUDManager::IsMRIFullUpgraded()
{
    for (S32 i = 0; i < ezCommonPlayerUpgradeType_Count; i++) {
        if (((zCommonPlayer*)CURPLAYERS.GetMrI())->GetUpgradeLevel((zCommonPlayerUpgradeType)i) < ezCommonPlayerUpgradeLevel_Level2) {
            return false;
        }
    }

    return true;
}

bool zUICustomHUDManager::IsFROFullUpgraded()
{
    for (S32 i = 0; i < ezCommonPlayerUpgradeType_Count; i++) {
        if (((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetUpgradeLevel((zCommonPlayerUpgradeType)i) < ezCommonPlayerUpgradeLevel_Level2) {
            return false;
        }
    }

    return true;
}

void zUICustomHUDManager::HideHUD()
{
    hudOn = false;
    ClearExpPointsTextPly1();
    ClearExpPointsTextPly2();
    zEntEvent(zSceneFindObject(xStrHash("UI HUD AURA GROUP ALL")), eEventInvisible);

    for (S32 i = 0; i < eHUDIcon_Count; i++) {
        zEntEvent(iconsMRI[i], eEventInvisible);
        zEntEvent(iconsFRO[i], eEventInvisible);
    }

    zEntEvent(ui, eEventUIHUDOff);
}

void zUICustomHUDManager::SetPowerUps(S32 index)
{
    U32 upgrades = ((zCommonPlayer*)CURPLAYERS[index])->GetUpgradeLevel(ezCommonPlayerUpgradeType_NukeCnt) + 1;
    U32 nukes = ((zCommonPlayer*)CURPLAYERS[index])->GetNukes();

    if (CURPLAYERS.GetMrI() == CURPLAYERS[index]) {
        for (U32 i = 0; i < upgrades; i++) {
            PowerUpMRIUpgrade(i + 1);
        }

        for (U32 i = 0; i < nukes; i++) {
            PowerUpMRIAdd(i + 1);
        }
    } else {
        for (U32 i = 0; i < upgrades; i++) {
            PowerUpFROUpgrade(i + 1);
        }

        for (U32 i = 0; i < nukes; i++) {
            PowerUpFROAdd(i + 1);
        }
    }
}

void zUICustomHUDManager::SetPowerUps()
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        SetPowerUps(i);
    }
}

void zUICustomHUDManager::SetHealthBars()
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zPlayer* player = CURPLAYERS[i];

        if (CURPLAYERS.GetMrI() == player) {
            SetHealthBarMRI(((zCommonPlayer*)CURPLAYERS[i])->GetUpgradeLevel(ezCommonPlayerUpgradeType_Health) + 1);
            SetHealthRatioMRI(player->GetHealthRatio(), player->Get_defeated(), false);
        } else {
            SetHealthBarFRO(((zCommonPlayer*)CURPLAYERS[i])->GetUpgradeLevel(ezCommonPlayerUpgradeType_Health) + 1);
            SetHealthRatioFRO(player->GetHealthRatio(), player->Get_defeated(), false);
        }
    }
}

void zUICustomHUDManager::SetMRIMasterCheat(bool enable)
{
    mriMasterCheat = enable;
    PressToUpgradeMRI(false);
}

void zUICustomHUDManager::SetFROMasterCheat(bool enable)
{
    froMasterCheat = enable;
    PressToUpgradeFRO(false);
}

void zUICustomHUDManager::CheckExpPointsPly1(S32 index)
{
    zCommonPlayer* player = (zCommonPlayer*)CURPLAYERS[index];

    if (CURPLAYERS.GetMrI() == player) {
        if (player->GetAvailableUpgradePoints() && !mriMasterCheat) {
            PressToUpgradeMRI(true);
        }

        S32 points = player->pExperiencePointMeter->GetExpPoints();
        S32 toUpgrade = player->pExperiencePointMeter->GetExpPointsToUpgrade();
        SetExpPointsRatioMRI((F32)points / (F32)(points + toUpgrade));
    }
}

void zUICustomHUDManager::CheckExpPointsPly2(S32 index)
{
    zCommonPlayer* player = (zCommonPlayer*)CURPLAYERS[index];

    if (CURPLAYERS.GetFrozone() == player) {
        if (player->GetAvailableUpgradePoints() && !froMasterCheat) {
            PressToUpgradeFRO(true);
        }

        S32 points = player->pExperiencePointMeter->GetExpPoints();
        S32 toUpgrade = player->pExperiencePointMeter->GetExpPointsToUpgrade();
        SetExpPointsRatioFRO((F32)points / (F32)(points + toUpgrade));
    }
}

void zUICustomHUDManager::ClearExpPointsTextPly1()
{
    upgradePly1Text->SetText("");
    upgradePly1Text->SetCached(false);
    zEntEvent(upgradePly1Text, eEventInvisible);
}

void zUICustomHUDManager::ClearExpPointsTextPly2()
{
    upgradePly2Text->SetText("");
    upgradePly2Text->SetCached(false);
    zEntEvent(upgradePly2Text, eEventInvisible);
}

void zUICustomHUDManager::Init()
{
    healthPly1Text = (zUIText*)zSceneFindObject(xStrHash("UI HUD HEALTH PLY1 TEXT"));
    healthPly2Text = (zUIText*)zSceneFindObject(xStrHash("UI HUD HEALTH PLY2 TEXT"));
    expPointsPly1Text = (zUIText*)zSceneFindObject(xStrHash("UI HUD EXPPOINTS PLY1 TEXT"));
    expPointsPly2Text = (zUIText*)zSceneFindObject(xStrHash("UI HUD EXPPOINTS PLY2 TEXT"));
    upgradePly1Text = (zUIText*)zSceneFindObject(xStrHash("UI HUD UPGRADE PLY1 TEXT"));
    upgradePly2Text = (zUIText*)zSceneFindObject(xStrHash("UI HUD UPGRADE PLY2 TEXT"));
    logoMRI = (zUIModel*)zSceneFindObject(xStrHash("UI HUD LOGO MRI"));
    logoFRO = (zUIModel*)zSceneFindObject(xStrHash("UI HUD LOGO FRO"));
    barMRI = (zUIModel*)zSceneFindObject(xStrHash("UI HUD BAR MRI 01"));
    barFRO = (zUIModel*)zSceneFindObject(xStrHash("UI HUD BAR FRO 01"));
    iconsMRI[eHUDIcon_CloseFollow] = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_MRI_CLOSEFOLLOW"));
    iconsMRI[eHUDIcon_Follow] = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_MRI_FOLLOW"));
    iconsMRI[eHUDIcon_Guard] = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_MRI_GUARD"));
    iconsMRI[eHUDIcon_Stunned] = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_MRI_STUNNED"));
    iconsMRI[eHUDIcon_Portrait] = (zUI*)zSceneFindObject(xStrHash("UI HUD_PORTRAIT_MRI"));
    iconsFRO[eHUDIcon_CloseFollow] = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_FRO_CLOSEFOLLOW"));
    iconsFRO[eHUDIcon_Follow] = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_FRO_FOLLOW"));
    iconsFRO[eHUDIcon_Guard] = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_FRO_GUARD"));
    iconsFRO[eHUDIcon_Stunned] = (zUI*)zSceneFindObject(xStrHash("UI HUD_AI_FRO_STUNNED"));
    iconsFRO[eHUDIcon_Portrait] = (zUI*)zSceneFindObject(xStrHash("UI HUD_PORTRAIT_FRO"));
}

void zUICustomHUDManager::PressToUpgradeMRI(bool show)
{
    upgradePly1Text->SetText(xTextFindString(xStrHash("UI TXT HUD PRESS TO UPGRADE TXT")));
    upgradePly1Text->SetCached(false);

    if (show) {
        zEntEvent(upgradePly1Text, eEventVisible);
    } else {
        zEntEvent(upgradePly1Text, eEventInvisible);
    }
}

void zUICustomHUDManager::PressToUpgradeFRO(bool show)
{
    upgradePly2Text->SetText(xTextFindString(xStrHash("UI TXT HUD PRESS TO UPGRADE TXT")));
    upgradePly2Text->SetCached(false);

    if (show) {
        zEntEvent(upgradePly2Text, eEventVisible);
    } else {
        zEntEvent(upgradePly2Text, eEventInvisible);
    }
}

void zUICustomHUDManager::SetHealthBarMRI(S32 level)
{
    char name[256];

    zUIUVs_Reset(barMRI->GetModel()->Data, barMRI->GetUVs());
    healthBarRatioMRI = healthBarRatioMRI_States[level - 1];

    if (barMRI) {
        zEntEvent(barMRI, eEventInvisible);
    }

    sprintf(name, "UI HUD BAR MRI 0%d", level);
    barMRI = (zUIModel*)zSceneFindObject(xStrHash(name));
    zEntEvent(barMRI, eEventVisible);
}

void zUICustomHUDManager::SetHealthBarFRO(S32 level)
{
    char name[256];

    zUIUVs_Reset(barFRO->GetModel()->Data, barFRO->GetUVs());
    healthBarRatioFRO = healthBarRatioFRO_States[level - 1];

    if (barFRO) {
        zEntEvent(barFRO, eEventInvisible);
    }

    sprintf(name, "UI HUD BAR FRO 0%d", level);
    barFRO = (zUIModel*)zSceneFindObject(xStrHash(name));
    zEntEvent(barFRO, eEventVisible);
}

void zUICustomHUDManager::SetExpPointsRatioMRI(F32 ratio)
{
    if (!mriMasterCheat) {
        zUIUVs_Update(logoMRI->GetModel()->Data, ratio, logoMRI->GetUVs(), false, true, 1, 0.0f);
    }
}

void zUICustomHUDManager::SetExpPointsRatioFRO(F32 ratio)
{
    if (!froMasterCheat) {
        zUIUVs_Update(logoFRO->GetModel()->Data, ratio, logoFRO->GetUVs(), false, true, 1, 0.0f);
    }
}

void zUICustomHUDManager::SetHealthRatioMRI(F32 ratio, bool defeated, bool decrease)
{
    F32 offset_u = 0.0f;

    if (ratio < healthBarRatioMRI) {
        if (defeated) {
            offset_u = healthBarOffsetDefeated;
            zUIUVs_Reset(barMRI->GetModel()->Data, barMRI->GetUVs());
        } else {
            offset_u = healthBarOffset;
        }
    }

    zUIUVs_Update(barMRI->GetModel()->Data, ratio, barMRI->GetUVs(), false, true, 1, offset_u);

    if (!decrease) {
        zEntEvent(ui, eEventUIHUDPlayerMRIHealthIncrease);
    } else {
        zEntEvent(ui, eEventUIHUDPlayerMRIHealthDecrease);
    }
}

void zUICustomHUDManager::SetHealthRatioFRO(F32 ratio, bool defeated, bool decrease)
{
    F32 offset_u = 0.0f;

    if (ratio < healthBarRatioFRO) {
        if (defeated) {
            offset_u = healthBarOffsetDefeated;
            zUIUVs_Reset(barFRO->GetModel()->Data, barFRO->GetUVs());
        } else {
            offset_u = healthBarOffset;
        }
    }

    zUIUVs_Update(barFRO->GetModel()->Data, ratio, barFRO->GetUVs(), false, true, 1, offset_u);

    if (!decrease) {
        zEntEvent(ui, eEventUIHUDPlayerFROHealthIncrease);
    } else {
        zEntEvent(ui, eEventUIHUDPlayerFROHealthDecrease);
    }
}

void zUICustomHUDManager::SetExpPointsTextPLY1(const char* text)
{
    expPointsPly1Text->SetText(text);
    expPointsPly1Text->SetCached(false);
}

void zUICustomHUDManager::SetExpPointsTextPLY2(const char* text)
{
    expPointsPly2Text->SetText(text);
    expPointsPly2Text->SetCached(false);
}
