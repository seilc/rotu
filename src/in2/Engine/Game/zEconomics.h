#ifndef ZECONOMICS_H
#define ZECONOMICS_H

#include "xIni.h"
#include "zNPCTypes.h"

struct xEnt;

struct Threshold
{
    S32 low;
    S32 high;
};

struct AwardXP
{
    S32 normal;
    S32 below;
    S32 above;
    S32 healthReward; // GUESSED NAME
};

class zEconomics
{
public:
    enum { MAX_LEVELS = 15, MAX_COMBOS = 10, MAX_UPGRADES = 12 }; // GUESSED NAMES: MAX_LEVELS, MAX_COMBOS

    static void Init(xIniFile* ini);
    zEconomics();
    void ParseINI(xIniFile* ini);
    void CalcLastUpgradeValue();
    S32 GetPointsToUpgrade(S32 curPoints);
    S32 GetUpgradesEarned(S32 expPoints);
    void GivePlayerXPFromNPC(S32 NPCtype, xEnt* owner, xEnt* killer);
    void GivePlayersHealthFromNPC(S32 NPCtype, xEnt* owner);
    S32 GetLevelCompletionBonus();
    void GiveLevelCompletionBonus();
    const char* GetLevelName(S32 level);
    const char* GetNPCName(S32 npc);
    S32 GetLevelNumber();

    static S32 instanceCount;
    static S32 lastUpgradeValue;

private:
    Threshold thresholdPointsRange[MAX_LEVELS];
    AwardXP NPCAwardXP[eNPCTypeCount][MAX_LEVELS];
    S32 missionCompleteBonus[MAX_LEVELS];
    AwardXP NPCCombo[MAX_COMBOS];
    S32 upgrades[MAX_UPGRADES];
};

#endif
