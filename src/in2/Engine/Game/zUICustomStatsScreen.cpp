#include "xCommon.h"
#include "zUICustomStatsScreen.h"

#include "xEvent.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xTextAsset.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zPlayerContainer.h"
#include "zScene.h"
#include "zUI.h"
#include "zUIController.h"
#include "zUICustomLevelManager.h"
#include "zUIIncredibles.h"
#include "zUIText.h"

#include <stdio.h>

namespace {
S32 cheapCreditsCheat;
S32 oldCurSceneFlags;
}

void zUISetCreditsType(S32 value)
{
    cheapCreditsCheat = value;
}

zUICustomStatsScreen::zUICustomStatsScreen(zUI* ui) : zUICustom(ui)
{
    statCycleSound = XSNDMGR_INVALID_SND_HANDLE;
}

void zUICustomStatsScreen::Init()
{
    zUICustom::Init();
    totalTime = 0.0f;
    lastLine = -1;
    doneUpdating = false;
}

static const en_zStatistics PlayerStats[] = {
    eStatMeleeDamage,
    eStatAirMeleeDamage,
    eStatRangeDamage,
    eStatDodgeDamage,
    eStatIncrediMoves,
    eStatKilled,
    eStatDeaths,
    eStatCount
};

void zUICustomStatsScreen::Setup()
{
    zUICustom::Setup();

    char temp[128];

    for (S32 i = 0; i < NUM_STATS_LINES; i++) {
        sprintf(temp, "UI STATS LEFT TEXT %d", i + 1);
        stats1[i] = (zUIText*)zSceneFindObject(xStrHash(temp));

        sprintf(temp, "UI STATS RIGHT TEXT %d", i + 1);
        stats2[i] = (zUIText*)zSceneFindObject(xStrHash(temp));

        sprintf(temp, "UI STATS LEFT NUMBERS %d", i + 1);
        numbers1[i] = (zUIText*)zSceneFindObject(xStrHash(temp));

        sprintf(temp, "UI STATS RIGHT NUMBERS %d", i + 1);
        numbers2[i] = (zUIText*)zSceneFindObject(xStrHash(temp));
    }

    totalTime = 0.0f;
    doneUpdating = false;
    lastLine = -1;
}

void zUICustomStatsScreen::Reset()
{
    zUICustom::Reset();
    totalTime = 0.0f;
    doneUpdating = false;
    lastLine = -1;
}

void zUICustomStatsScreen::Exit()
{
    DeAllocateBuffers();
    zUICustom::Exit();
}

void zUICustomStatsScreen::PreUpdate(F32 dt)
{
    zUICustom::PreUpdate(dt);
    S32 CurLine = totalTime;
    totalTime += 1.5f * dt;
    if (PlayerStats[CurLine] == eStatCount) {
        doneUpdating = true;
    }

    if (!doneUpdating) {
        F32 fraction = totalTime - CurLine;

        FormatTextLines(stats1, 0, CurLine);
        FormatTextLines(stats2, 1, CurLine);

        FormatPrevNumberLines(numbers1, numBuff1, 0, CurLine);
        FormatPrevNumberLines(numbers2, numBuff2, 1, CurLine);

        bool MRICounting = FormatLastNumberLine(numbers1, numBuff1, 0, CurLine, fraction);
        bool FROCounting = FormatLastNumberLine(numbers2, numBuff2, 1, CurLine, fraction);

        if (CurLine != lastLine) {
            xSndMgrPlay(xSndMgrGetSoundGroup("STATS_STOP_SGRP"), 0, NULL);
        }

        if (xSndMgrIsPlaying(statCycleSound)) {
            if (!MRICounting && !FROCounting)
                xSndMgrStop(statCycleSound);
        }
        else if (MRICounting || FROCounting) {
            statCycleSound = xSndMgrPlay(xSndMgrGetSoundGroup("STATS_CYCLE_SGRP"), 0, NULL);
        }

        lastLine = CurLine;
    } else {
        xSndMgrStop(statCycleSound);
        zUIText* acceptText = (zUIText*)zSceneFindObject(xStrHash("UI STATS CONTINUE TEXT"));
        zEntEvent(acceptText, eEventVisible);
    }
}

void zUICustomStatsScreen::FormatTextLines(zUIText** lines, S32 playerIndex, S32 curLine)
{
    char temp[128];
    S32 i;
    const char* playerString = (playerIndex == 0) ? "MRI" : "FRO";

    for (i = 0; i <= curLine; i++) {
        if (i != 6)
            sprintf(temp, "%s STAT STRING %d", playerString, i);
        else
            sprintf(temp, "%s STAT STRING %d", playerString, i + 1);

        const char* line = xTextFindString(xStrHash(temp));

        if (!line) {
            break;
        }

        lines[i]->SetText(line);
#if IN2_SEP15
        lines[i]->SetCached(false);
#endif
    }
}

void zUICustomStatsScreen::FormatPrevNumberLines(zUIText** lines, char (*buffers)[10], S32 playerIndex, S32 curLine)
{
    for (S32 i = 0; i < curLine; i++) {
        if (PlayerStats[i] == eStatCount) {
            break;
        }

        S32 stat = GetStat(PlayerStats[i], playerIndex);

        sprintf(buffers[i], "%d", stat);
        lines[i]->SetText(buffers[i]);
#if IN2_SEP15
        lines[i]->SetCached(false);
#endif
    }
}

bool zUICustomStatsScreen::FormatLastNumberLine(zUIText** lines, char (*buffers)[10], S32 playerIndex, S32 curLine, F32 fraction)
{
    S32 realStat, dispStat;
    bool stillCounting = true;

    if (PlayerStats[curLine] == eStatCount) {
        return false;
    }

    realStat = GetStat(PlayerStats[curLine], playerIndex);

    if (realStat < 2) {
        dispStat = 10.0f * (fraction - 0.15f);
        if (dispStat < 0)
            dispStat = 0;
    }
    else if (realStat < 10.0f) {
        dispStat = 10.0f * fraction;
    } else {
        dispStat = fraction * realStat;
    }

    if (dispStat >= realStat) {
        dispStat = realStat;
        stillCounting = false;
    }

    sprintf(buffers[curLine], "%d", dispStat);
    lines[curLine]->SetText(buffers[curLine]);
#if IN2_SEP15
    lines[curLine]->SetCached(false);
#endif
    return stillCounting;
}

S32 zUICustomStatsScreen::GetStat(en_zStatistics statIndex, S32 playerIndex)
{
    switch (statIndex) {
    case eStatMeleeDamage:
        return CURPLAYERS[playerIndex]->playStats.meleeDamage;
    case eStatAirMeleeDamage:
        return CURPLAYERS[playerIndex]->playStats.airMeleeDamage;
    case eStatRangeDamage:
        return CURPLAYERS[playerIndex]->playStats.rangeDamage;
    case eStatDodgeDamage:
        return CURPLAYERS[playerIndex]->playStats.dodgeDamage;
    case eStatIncrediMoves:
        return CURPLAYERS[playerIndex]->playStats.finishingMoves;
    case eStatKilled:
        return CURPLAYERS[playerIndex]->playStats.enemiesDefeated;
    case eStatDeaths:
        return CURPLAYERS[playerIndex]->playStats.timesDefeated;
    case eStatDamageTaken:
        return CURPLAYERS[playerIndex]->playStats.damageTaken;
    default:
        return -1;
    }
}

bool zUICustomStatsScreen::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventPadPressX:
        if (!doneUpdating) {
            return false;
        }
        break;
    case eEventVisible:
    {
        zUIText* acceptText = (zUIText*)zSceneFindObject(xStrHash("UI STATS CONTINUE TEXT"));
        zEntEvent(acceptText, eEventInvisible);
        if (!ui->visible)
            AllocateBuffers();
        break;
    }
    case eEventInvisible:
        if (ui->visible) {
            DeAllocateBuffers();
        }
        break;
    default:
        break;
    }

    return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zUICustomStatsScreen::AllocateBuffers()
{
}

void zUICustomStatsScreen::DeAllocateBuffers()
{
}

zUICustomParrBestScreen* pUICustomParrBestScreen;

zUICustomParrBestScreen::zUICustomParrBestScreen(zUI* ui) : zUICustom(ui)
{
}

void zUICustomParrBestScreen::Init()
{
    zUICustom::Init();
    totalTime = 0.0f;
    doneUpdating = false;
}

void zUICustomParrBestScreen::Exit()
{
    DeAllocateBuffers();
    zUICustom::Exit();
}

void zUICustomParrBestScreen::Setup()
{
    zUICustom::Setup();

    char temp[128];

    for (S32 i = 0; i < NUM_PARRBEST_LINES; i++) {
        sprintf(temp, "UI PARRBEST POINTS TEXT %d", i + 1);
        scoreText[i] = (zUIText*)zSceneFindObject(xStrHash(temp));

        sprintf(temp, "UI PARRBEST POINTS NUM %d", i + 1);
        scoreNum[i] = (zUIText*)zSceneFindObject(xStrHash(temp));

        sprintf(temp, "UI PARRBEST GOAL TEXT %d", i + 1);
        goalText[i] = (zUIText*)zSceneFindObject(xStrHash(temp));

        sprintf(temp, "UI PARRBEST GOAL NUM %d", i + 1);
        goalNum[i] = (zUIText*)zSceneFindObject(xStrHash(temp));

        sprintf(temp, "UI PARRBEST STATUS %d", i + 1);
        statusText[i] = (zUIText*)zSceneFindObject(xStrHash(temp));
    }

    totalTime = 0.0f;
    doneUpdating = false;
}

void zUICustomParrBestScreen::Reset()
{
    zUICustom::Reset();
    totalTime = 0.0f;
    doneUpdating = false;
}

void zUICustomParrBestScreen::PreUpdate(F32 dt)
{
    zUICustom::PreUpdate(dt);
}

bool zUICustomParrBestScreen::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventPadPressX:
        if (globals.sceneCur->sceneID != IDTAG('B','3','0','1')) {
            if (!doneUpdating) {
                return false;
            }
        } else {
            zUIController* ref = (zUIController*)zSceneFindObject(xStrHash("UI CREDITS FINAL HELPER"));

            bool cheapCredits = true;
            if (cheapCreditsCheat == 0) {
                if (zUIIncrediblesAllCompleted())
                    cheapCredits = false;
            }
            else if (cheapCreditsCheat == 1) {
                cheapCredits = false;
            }

            if (cheapCredits)
                zEntEvent(ref, eEventTalkBox_OnSignal1);
            else
                zEntEvent(ref, eEventTalkBox_OnSignal2);
            return false;
        }
    case eEventVisible:
        if (!ui->visible)
            AllocateBuffers();
        break;
    case eEventUISignalDeactivatedScreen:
        doneUpdating = false;
        break;
    case eEventUISignalActivatedScreen:
        SetupText();
        doneUpdating = true;
        break;
    case eEventInvisible:
        if (ui->visible) {
            DeAllocateBuffers();
        }
        break;
    }

    return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

bool zUICustomParrBestScreen::IsSignalAllowed(U32 toEvent)
{
    switch (toEvent) {
    case eEventPadPressX:
        if (!doneUpdating) {
            return false;
        }
        break;
    }

    return true;
}

void zUICustomParrBestScreen::SetCompletedGoalsFlags()
{
    S32 points, goal;
    bool passed;
    Scene* sceneCur;
    S32 sceneFlags, i;

    sceneCur = zUIIncrediblesFindCurrentScene();
    S32* goals[4] = {
        &sceneCur->goalOffenseMrI,
        &sceneCur->goalDefenseMrI,
        &sceneCur->goalOffenseFrozone,
        &sceneCur->goalDefenseFrozone
    };

    sceneCur = zUIIncrediblesFindCurrentScene();
    sceneFlags = sceneCur->flags;
    oldCurSceneFlags = sceneFlags;

    for (i = 0; i <= 2; i += 2) {
        points = ComputeScore(i / 2, 0);
        goal = *goals[i];
        passed = points >= goal;
        if (sceneFlags & SCENEFLAGS_WAS_COMPLETED) {
            if (sceneFlags & (SCENEFLAGS_GOAL1 << i)) {
                passed = true;
            }
        }
        if (passed) {
            sceneCur = zUIIncrediblesFindCurrentScene();
            sceneCur->flags |= SCENEFLAGS_GOAL1 << i;
        }
    }

    for (i = 1; i < 4; i += 2) {
        points = ComputeScore(i / 2, 1);
        passed = points <= 0;
        if (sceneFlags & SCENEFLAGS_WAS_COMPLETED) {
            if (sceneFlags & (SCENEFLAGS_GOAL1 << i)) {
                passed = true;
            }
        }
        if (passed) {
            sceneCur = zUIIncrediblesFindCurrentScene();
            sceneCur->flags |= SCENEFLAGS_GOAL1 << i;
        }
    }
}

void zUICustomParrBestScreen::SetupText()
{
    U32 wasCompleted;
    S32 points, goal;
    bool passed;
    Scene* sceneCur;
    S32 sceneFlags, i;

    sceneCur = zUIIncrediblesFindCurrentScene();
    S32* goals[4] = {
        &sceneCur->goalOffenseMrI,
        &sceneCur->goalDefenseMrI,
        &sceneCur->goalOffenseFrozone,
        &sceneCur->goalDefenseFrozone
    };

    sceneFlags = oldCurSceneFlags;
    wasCompleted = sceneFlags & SCENEFLAGS_WAS_COMPLETED;

    for (i = 0; i <= 2; i += 2) {
        points = ComputeScore(i / 2, 0);
        goal = *goals[i];
        passed = points >= goal;
        if (!wasCompleted) {
            sprintf(numBuff1[i], "%d", points);
            sprintf(numBuff2[i], "%d", goal);
            scoreNum[i]->SetText(numBuff1[i]);
#if IN2_SEP15
            scoreNum[i]->SetCached(false);
#endif
            goalNum[i]->SetText(numBuff2[i]);
#if IN2_SEP15
            goalNum[i]->SetCached(false);
#endif
        } else {
            if (sceneFlags & (SCENEFLAGS_GOAL1 << i)) {
                goalNum[i]->SetText(xTextFindString(xStrHash("UI TXT PARRBEST N/A")));
#if IN2_SEP15
                goalNum[i]->SetCached(false);
#endif
                passed = true;
            } else {
                sprintf(numBuff2[i], "%d", goal);
                goalNum[i]->SetText(numBuff2[i]);
#if IN2_SEP15
                goalNum[i]->SetCached(false);
#endif
            }
            sprintf(numBuff1[i], "%d", points);
            scoreNum[i]->SetText(numBuff1[i]);
#if IN2_SEP15
            scoreNum[i]->SetCached(false);
#endif
        }
        zEntEvent(statusText[i], passed ? eEventSuccess : eEventFailure);
    }

    for (i = 1; i < 4; i += 2) {
        points = ComputeScore(i / 2, 1);
        passed = points <= 0;
        if (wasCompleted) {
            if (sceneFlags & (SCENEFLAGS_GOAL1 << i)) {
                passed = true;
            }
        }
        zEntEvent(statusText[i], passed ? eEventSuccess : eEventFailure);
        zEntEvent(goalNum[i], passed ? eEventSuccess : eEventFailure);
        if (wasCompleted) {
            if (sceneFlags & (SCENEFLAGS_GOAL1 << i)) {
                zEntEvent(goalNum[i], eEventUIResetMotion);
                goalNum[i]->SetText(xTextFindString(xStrHash("UI TXT PARRBEST N/A")));
#if IN2_SEP15
                goalNum[i]->SetCached(false);
#endif
            }
        }
    }
}

S32 zUICustomParrBestScreen::ComputeScore(S32 playerNum, S32 scoreType)
{
    zPlayer* play;
    S32 sum;

    if (playerNum == 0) {
        play = CURPLAYERS.GetMrI();
    } else {
        play = CURPLAYERS.GetFrozone();
    }

    if (scoreType == 0) {
        sum = play->playStats.airMeleeDamage;
        sum += play->playStats.dodgeDamage;
        sum += play->playStats.meleeDamage;
        sum += play->playStats.rangeDamage;
        sum += play->playStats.finishingMoves;
        return sum;
    }

    return play->playStats.timesDefeated;
}

void zUICustomParrBestScreen::AllocateBuffers()
{
}

void zUICustomParrBestScreen::DeAllocateBuffers()
{
}
