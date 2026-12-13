#include "xCommon.h"
#include "zCheat.h"

#include "xCam.h"
#include "xEntMotion.h"
#include "xFXHighDynamicRange.h"
#include "xHud.h"
#include "xRand.h"
#include "xScrFx.h"
#include "xSpacePartitionTree.h"
#include "xutil.h"
#include "zBomb.h"
#include "zCheckpoint.h"
#include "zCommonPlayer.h"
#include "zEvent.h"
#include "zFMV.h"
#include "zGlobals.h"
#include "zNPCBossUnderminerDrill.h"
#include "zScene.h"
#include "zUICustomArtworkManager.h"
#include "zUICustomHUD.h"
#include "zUICustomStatsScreen.h"
#include "zUIImage.h"
#include "zUIIncredibles.h"

#include <string.h>

zCheats gCheats;
bool gCheatBouncyHenchmen;
bool gCheatExtraShrapnel;

namespace {

F32 cheatTimer;
F32 headScale = 1.0f;
F32 targetHead = 1.0f;
F32 discoTimer;
const char* cheatName;

void zCheatRemoveTimed()
{
    gCheats.halfDamage = false;
    gCheats.incredipower = false;
    gCheats.chronos = false;
    gCheats.noFriction = false;
    cheatTimer = 0.0f;
}

bool MrsI(); // UNUSED
bool MrI(); // UNUSED

bool IncrediBall()
{
    return false;
}

// UNUSED: needed to match (code from Incredibles GC)
zCheatStatus Cheat_Smartbomb()
{
    if (MrI() || MrsI()) {
        if (globals.sceneCur->sceneID != IDTAG('O','M','0','4') &&
            globals.sceneCur->sceneID != IDTAG('N','J','0','3') &&
            globals.sceneCur->sceneID != IDTAG('N','I','0','3') &&
            globals.sceneCur->sceneID != IDTAG('H','S','0','1')) {
            sphere_damage(
                CURPLAYERS[0], CURPLAYERS[0]->frame->mat.pos, 25.0f, 0, 1000, 5.0f, 1.0f, zHS_EXPLOSION,
                zHT_GENERAL);
        } else {
            sphere_damage(
                CURPLAYERS[0], CURPLAYERS[0]->frame->mat.pos, 25.0f, 0, 1, 5.0f, 1.0f, zHS_EXPLOSION,
                zHT_GENERAL);
        }
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

// UNUSED: needed to match (speculative code)
bool Dash()
{
    return false;
}

zCheatStatus Cheat_DoneA()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    zUISetCreditsType(2);
    zNPCBossUnderminerDrill_KillMe();
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_DoneB()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    zUISetCreditsType(1);
    zNPCBossUnderminerDrill_KillMe();
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_ShowMe()
{
    pUICustomArtworkManager->UnlockAll();
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_LevelLocksmith()
{
    zUIIncrediblesUnlock(Unlock_Scenes);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_LevelLocksmithLL()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    zUIIncrediblesUnlock(Unlock_Scenes);
    return zCheatStatus_Ok;
}

// UNUSED: needed to match (speculative code)
bool Violet()
{
    return false;
}

// UNUSED: needed to match (code from Incredibles GC)
zCheatStatus Cheat_KonamiCode()
{
    if (!Violet() && !Dash()) {
        if (CURPLAYERS[0]->GetCombat()->currentHitPoints > 0) {
            CURPLAYERS[0]->GetCombat()->currentHitPoints = MIN(
                CURPLAYERS[0]->GetCombat()->currentHitPoints + 30,
                CURPLAYERS[0]->GetCombat()->maximumHitPoints);
        }
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

// UNUSED: needed to match (code from Incredibles GC)
zCheatStatus Cheat_SlowMo()
{
    if (globals.timeMultiplierTarget == 0.5f) {
        globals.timeMultiplierTarget = 1.0f;
    } else {
        globals.timeMultiplierTarget = 0.5f;
    }
    return zCheatStatus_Ok;
}

void newDiscoColor()
{
    F32 val = xrand_RandomFloatRange(1.0f, 2.0f);

    switch (xrand_RandomChoice(4)) {
    case 0:
        xFXHighDynamicRangeSetColorize(val, 0.0f, 0.0f);
        break;
    case 1:
        xFXHighDynamicRangeSetColorize(0.0f, 0.0f, val);
        break;
    case 2:
        xFXHighDynamicRangeSetColorize(0.0f, val, 0.0f);
        break;
    case 3:
        xFXHighDynamicRangeSetColorize(val, val, 0.0f);
        break;
    }
    discoTimer = xrand_RandomFloatRange(0.5f, 3.0f);
}

zCheatStatus Cheat_MakeHarder()
{
    gCheats.makeEasier = false;
    gCheats.makeHarder = !gCheats.makeHarder;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_MakeEasier()
{
    gCheats.makeHarder = false;
    gCheats.makeEasier = !gCheats.makeEasier;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_HeadRescale(F32 scale)
{
    if (!IncrediBall()) {
        gCheats.scaleHead = true;
        if (targetHead != scale) {
            targetHead = scale;
        } else {
            targetHead = 1.0f;
        }
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_BigHeadMode()
{
    return Cheat_HeadRescale(3.0f);
}

zCheatStatus Cheat_SmallHeadMode()
{
    return Cheat_HeadRescale(0.5f);
}

zCheatStatus Cheat_BigMouth()
{
    gCheats.bigMouth = !gCheats.bigMouth;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_HUD()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    globals.enableHUD = !globals.enableHUD;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_FastMo()
{
    if (globals.timeMultiplierTarget == 2.0f) {
        globals.timeMultiplierTarget = 1.0f;
    } else {
        globals.timeMultiplierTarget = 2.0f;
    }
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_HILogo()
{
    return zCheatStatus_HILogo;
}

zCheatStatus Cheat_CreditCode()
{
    return zCheatStatus_CreditCode;
}

zCheatStatus Cheat_Nukes2()
{
    globals.UnlimitedNukes = !globals.UnlimitedNukes;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_Nukes()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    globals.UnlimitedNukes = !globals.UnlimitedNukes;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_Invincible()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    globals.settings.TakeDamage = !globals.settings.TakeDamage;
    return zCheatStatus_Ok;
}

void Cheat_GiveXP(S32 points)
{
    ((zCommonPlayer*)CURPLAYERS.GetMrI())->GiveExperiencePoints(points);
    ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GiveExperiencePoints(points);
}

zCheatStatus Cheat_GiveXP1()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    Cheat_GiveXP(1);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_GiveXP10()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    Cheat_GiveXP(10);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_GiveXP100()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    Cheat_GiveXP(100);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_GiveXP1000()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    Cheat_GiveXP(1000);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_GiveXP10000()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    Cheat_GiveXP(10000);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_MrIXP()
{
    ((zCommonPlayer*)CURPLAYERS.GetMrI())->GiveExperiencePoints(1000);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_FrozoneXP()
{
    ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GiveExperiencePoints(1000);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_MrIGiveNuke()
{
    U32 nukes = ((zCommonPlayer*)CURPLAYERS.GetMrI())->GetNukes();
    if (nukes < ((zCommonPlayer*)CURPLAYERS.GetMrI())->GetNukeCapacity()) {
        ((zCommonPlayer*)CURPLAYERS.GetMrI())->GiveNuke(1);
        pUICustomHUDManager->PowerUpMRIAdd(nukes + 1);
    }
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_FrozoneGiveNuke()
{
    U32 nukes = ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetNukes();
    if (nukes < ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetNukeCapacity()) {
        ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GiveNuke(1);
        pUICustomHUDManager->PowerUpFROAdd(nukes + 1);
    }
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_Checkpoint()
{
    U32 checkpointNumber = cheatName[1] - 'A' + 1;
    if (!globals.bAllowMasterCheats || checkpointNumber > zCheckpoint::lastCheckpointNumber) {
        return zCheatStatus_Bad;
    }

    zCheckpoint::currentActive = checkpointNumber;
    zEntEvent(CURPLAYERS[0], eEventKill);
    zEntEvent(CURPLAYERS[1], eEventKill);
    return zCheatStatus_Ok;
}

void UpgradePlayer(zCommonPlayer* player)
{
    for (S32 i = 0; i < ezCommonPlayerUpgradeType_Count; i++) {
        player->SetUpgrade((zCommonPlayerUpgradeType)i, ezCommonPlayerUpgradeLevel_Level2);
    }
    player->LoadUpgrades();
}

zCheatStatus Cheat_MrIUpgrades()
{
    UpgradePlayer((zCommonPlayer*)CURPLAYERS.GetMrI());
    pUICustomHUDManager->SetHealthBars();
    pUICustomHUDManager->SetPowerUps(0);
    pUICustomHUDManager->SetExpPointsRatioMRI(1.0f);
    pUICustomHUDManager->SetMRIMasterCheat(true);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_FroUpgrades()
{
    UpgradePlayer((zCommonPlayer*)CURPLAYERS.GetFrozone());
    pUICustomHUDManager->SetHealthBars();
    pUICustomHUDManager->SetPowerUps(1);
    pUICustomHUDManager->SetExpPointsRatioFRO(1.0f);
    pUICustomHUDManager->SetFROMasterCheat(true);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_DoubleXP()
{
    if (globals.XPMultiplier != 2.0f)
        globals.XPMultiplier = 2.0f;
    else
        globals.XPMultiplier = 1.0f;

    return zCheatStatus_Ok;
}

struct Cheat
{
    const char* name;
    zCheatStatus (*callback)();
};

Cheat cheats[] = {
    { "CA", Cheat_Checkpoint },
    { "CB", Cheat_Checkpoint },
    { "CC", Cheat_Checkpoint },
    { "CD", Cheat_Checkpoint },
    { "CE", Cheat_Checkpoint },
    { "CF", Cheat_Checkpoint },
    { "CG", Cheat_Checkpoint },
    { "CH", Cheat_Checkpoint },
    { "CI", Cheat_Checkpoint },
    { "CJ", Cheat_Checkpoint },
    { "CK", Cheat_Checkpoint },
    { "CL", Cheat_Checkpoint },
    { "CM", Cheat_Checkpoint },
    { "CN", Cheat_Checkpoint },
    { "CO", Cheat_Checkpoint },
    { "DoneA", Cheat_DoneA },
    { "DoneB", Cheat_DoneB },
    { "EgoProblem", Cheat_BigHeadMode },
    { "FrozBoom", Cheat_FrozoneGiveNuke },
    { "FrozMaster", Cheat_FroUpgrades },
    { "FrozProf", Cheat_FrozoneXP },
    { "Headroom", Cheat_SmallHeadMode },
    { "HUDBeGone", Cheat_HUD },
    { "ICantHearYou", Cheat_BigMouth },
    { "InAHurry", Cheat_FastMo },
    { "LevelLocksmith", Cheat_LevelLocksmith },
    { "LL", Cheat_LevelLocksmithLL },
    { "Maximillion", Cheat_DoubleXP },
    { "MrIBoom", Cheat_MrIGiveNuke },
    { "MrIMaster", Cheat_MrIUpgrades },
    { "MrIProf", Cheat_MrIXP },
    { "Nuke", Cheat_Nukes },
    { "RollCall", Cheat_CreditCode },
    { "Shameless", Cheat_HILogo },
    { "ShowMe", Cheat_ShowMe },
    { "ThisIsTooEasy", Cheat_MakeHarder },
    { "ThisIsTooHard", Cheat_MakeEasier },
    { "Unstoppable", Cheat_Invincible },
    { "whymustwefight", Cheat_Nukes2 },
    { "X", Cheat_GiveXP1 },
    { "XX", Cheat_GiveXP10 },
    { "XXX", Cheat_GiveXP100 },
    { "XXXX", Cheat_GiveXP1000 },
    { "XXXXX", Cheat_GiveXP10000 },
};

#define NUM_CHEATS (sizeof(cheats) / sizeof(cheats[0])) // GUESSED NAME

} // namespace

void zCheatInit()
{
    U32 UNLOCK_INDEX = 0;
    while (UNLOCK_INDEX < NUM_CHEATS) {
        UNLOCK_INDEX++;
    }

    if (UNLOCK_INDEX < NUM_CHEATS) {
        static char unlock_clear[32] = "";
        char* uncrypt = unlock_clear;
        const char* crypt = "x\024\024\035\031\025\031\037\tf";

        char last = 0;
        do {
            *uncrypt = *crypt ^ (last ^ 0x11);
            last = *uncrypt;
            crypt++;
            uncrypt++;
            *uncrypt = '\0';
        } while (last);

        cheats[UNLOCK_INDEX].name = unlock_clear;
    }

    zCheatRemoveAll();
}

void zCheatRemoveAll()
{
    cheatTimer = 0.0f;
    memset(&gCheats, 0, sizeof(gCheats));
    headScale = 1.0f;
    targetHead = 1.0f;
    gCheatExtraShrapnel = false;
    gCheatBouncyHenchmen = false;
    globals.timeMultiplier = 1.0f;
    globals.timeMultiplierTarget = 1.0f;
}

void zCheatReset()
{
    if (globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
        zCheatRemoveAll();
    } else {
        zCheatRemoveTimed();
        if (globals.sceneCur->sceneID == IDTAG('C','I','0','3') ||
            globals.sceneCur->sceneID == IDTAG('F','T','0','1') ||
            globals.sceneCur->sceneID == IDTAG('L','D','0','4')) {
            gCheats.flamingFeet = false;
        }
    }
}

void zCheatUpdate(F32 dt)
{
    if (cheatTimer > 0.5f && cheatTimer - dt <= 0.5f) {
        xColor color = { 0xFF, 0xFF, 0xFF, 0x80 };
        xScrFxFade(&color, &color, 0.5f, 0);
    }

    if (gCheats.scaleHead && targetHead != headScale) {
        if (headScale > targetHead) {
            headScale -= dt;
            if (headScale <= targetHead) {
                headScale = targetHead;
            }
        } else {
            headScale += dt;
            if (headScale >= targetHead) {
                headScale = targetHead;
            }
        }

        if (headScale == 1.0f && targetHead == 1.0f) {
            gCheats.scaleHead = false;
        }
    }

    if (gCheats.discoMode) {
        discoTimer -= dt;
        if (discoTimer <= 0.0f) {
            newDiscoColor();
        }
    }

    cheatTimer -= dt;
    if (cheatTimer < 0.0f) {
        zCheatRemoveTimed();
    }
}

F32 zCheatGetHeadScale()
{
    return headScale;
}

zCheatStatus zCheatProcess(const char* name)
{
    cheatName = name;

    S32 low = 0, high = NUM_CHEATS;
    while (low < high) {
        S32 mid = (low + high) / 2;
        S32 compare = stricmp(name, cheats[mid].name);
        if (compare == 0)
            return cheats[mid].callback();
        else if (compare < 0)
            high = mid;
        else
            low = mid + 1;
    }

    return zCheatStatus_Bad;
}
