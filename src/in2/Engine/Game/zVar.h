#ifndef ZVAR_H
#define ZVAR_H

#include "types.h"

struct substr;

// zVarEntry::entry
// GUESSED NAMES
enum
{
    eVarEntrySndMode,
    eVarEntrySndMusicVol,
    eVarEntrySndFXVol,
    eVarEntryMCAvailable,
    eVarEntryVibrationOnP1,
    eVarEntrySubtitlesOn,
    eVarEntryCurrentSceneLetter,
    eVarEntryCurrentRoom,
    eVarEntryDate,
    eVarEntryHour,
    eVarEntryMinute,
    eVarEntryCounterValue,
    eVarEntryIsEnabled,
    eVarEntryIsVisible,
    eVarEntryTimerSecondsLeftValue,
    eVarEntryTimerMilliSecondsLeftValue,
    eVarEntryIsMNUS,
    eVarEntryDemoType,
    eVarEntryIsReferenceNULL,
    eVarEntryHitCheckpoints,
    eVarEntryTotalCheckpoints,
    eVarEntryPauseType,
    eVarEntryUserSelectsYes,
    eVarEntryUserSelectsNo,
    eVarEntryUserSelectsBack,
    eVarEntryPlayerType,
    eVarEntryIsSignedIn,
    eVarEntryPendingFriendRequest,
    eVarEntryPendingGameInvite,
    eVarEntryStriaghtToMainMenuOnXbox,
    eVarEntryShowEnglishVideos,
    eVarEntryIsSceneUnlocked,
    eVarEntryIsSceneCompleted,
    eVarEntryShowHints,
    eVarEntryUpgradeMrIHealth,
    eVarEntryUpgradeMrINuke,
    eVarEntryUpgradeMrIMelee,
    eVarEntryUpgradeMrIThrow,
    eVarEntryUpgradeMrISlam,
    eVarEntryUpgradeFroHealth,
    eVarEntryUpgradeFroNuke,
    eVarEntryUpgradeFroMelee,
    eVarEntryUpgradeFroFreeze,
    eVarEntryUpgradeFroGlide,
    eVarEntryIsOnePlayer,
    eVarEntryIsMrIAI,
    eVarEntryIsFrozoneAI,
    eVarEntryIsHelperLooseFollow,
    eVarEntryIsHelperCloseFollow,
    eVarEntryIsHelperGuard,
    eVarEntryIsPAL,
    eVarEntryVibrationOnP2,
    eVarEntryShouldShowBonus,
    eVarEntryIsLanguageUS,
    eVarEntryIsLanguageUK,
    eVarEntryIsLanguageDE,
    eVarEntryIsLanguageJP,
    eVarEntryIsLanguageKR,
    eVarEntryIsLanguageRU,
    eVarEntryIsLanguageES,
    eVarEntryIsLanguageIT,
    eVarEntryIsLanguageFR,
    eVarEntryCount
};

struct zVarEntry
{
    U32 entry;
    U32 varNameID;
    char* varName;
    U32 (*varCB)(void*);
};

extern zVarEntry zVarEntryTable[];
extern S32 bad_card_needed;
extern S32 bad_card_available;

U32 zVarEntryCB_IsSignedIn(void*);
U32 zVarEntryCB_PendingFriendRequest(void*);
U32 zVarEntryCB_PendingGameInvite(void*);
void var_init();
const char* var_text(const substr& name);
void zVarInit(zVarEntry* table);
void zVarNewGame();
U32 zVarEntryCB_SndMode(void* = NULL);
U32 zVarEntryCB_SndMusicVol(void* = NULL);
U32 zVarEntryCB_SndFXVol(void* = NULL);
U32 zVarEntryCB_MCAvailable(void*);
U32 zVarEntryCB_VibrationOnP1(void*);
U32 zVarEntryCB_VibrationOnP2(void*);
U32 zVarEntryCB_SubtitlesOn(void*);
U32 zVarEntryCB_CurrentSceneLetter(void*);
U32 zVarEntryCB_CurrentRoom(void*);
U32 zVarEntryCB_Date(void*);
U32 zVarEntryCB_Hour(void*);
U32 zVarEntryCB_Minute(void*);
U32 zVarEntryCB_CounterValue(void* context);
U32 zVarEntryCB_ShowHints(void*);
U32 zVarEntryCB_IsSceneUnlocked(void*);
U32 zVarEntryCB_IsSceneCompleted(void*);
U32 zVarEntryCB_IsEnabled(void* context);
U32 zVarEntryCB_IsVisible(void* context);
U32 zVarEntryCB_TimerSecondsLeftValue(void* context);
U32 zVarEntryCB_TimerMilliSecondsLeftValue(void* context);
U32 zVarEntryCB_IsMNUS(void*);
U32 zVarEntryCB_UserSelectsYes(void*);
U32 zVarEntryCB_UserSelectsNo(void*);
U32 zVarEntryCB_UserSelectsBack(void*);
U32 zVarEntryCB_PlayerType(void*);
U32 zVarEntryCB_DemoType(void*);
U32 zVarEntryCB_IsReferenceNULL(void* context);
U32 zVarEntryCB_StriaghtToMainMenuOnXbox(void*);
U32 zVarEntryCB_HitCheckpoints(void*);
U32 zVarEntryCB_TotalCheckpoints(void*);
U32 zVarEntryCB_PauseType(void*);
U32 zVarEntryCB_ShowEnglishVideos(void*);
U32 zVarEntryCB_UpgradeMrIHealth(void*);
U32 zVarEntryCB_UpgradeMrINuke(void*);
U32 zVarEntryCB_UpgradeMrIMelee(void*);
U32 zVarEntryCB_UpgradeMrIThrow(void*);
U32 zVarEntryCB_UpgradeMrISlam(void*);
U32 zVarEntryCB_UpgradeFroHealth(void*);
U32 zVarEntryCB_UpgradeFroNuke(void*);
U32 zVarEntryCB_UpgradeFroMelee(void*);
U32 zVarEntryCB_UpgradeFroFreeze(void*);
U32 zVarEntryCB_UpgradeFroGlide(void*);
U32 zVarEntryCB_IsOnePlayer(void*);
U32 zVarEntryCB_IsMrIAI(void*);
U32 zVarEntryCB_IsFrozoneAI(void*);
U32 zVarEntryCB_IsHelperLooseFollow(void*);
U32 zVarEntryCB_IsHelperCloseFollow(void*);
U32 zVarEntryCB_IsHelperGuard(void*);
U32 zVarEntryCB_IsPAL(void*);
U32 zVarEntryCB_ShouldShowBonus(void*);
U32 zVarEntryCB_IsLanguageUS(void*);
U32 zVarEntryCB_IsLanguageUK(void*);
U32 zVarEntryCB_IsLanguageDE(void*);
U32 zVarEntryCB_IsLanguageJP(void*);
U32 zVarEntryCB_IsLanguageKR(void*);
U32 zVarEntryCB_IsLanguageRU(void*);
U32 zVarEntryCB_IsLanguageIT(void*);
U32 zVarEntryCB_IsLanguageES(void*);
U32 zVarEntryCB_IsLanguageFR(void*);

#endif
