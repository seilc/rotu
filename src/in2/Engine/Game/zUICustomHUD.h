#ifndef ZUICUSTOMHUD_H
#define ZUICUSTOMHUD_H

#include "zUICustom.h"

class zUIText;
class zUIModel;

// GUESSED NAMES
enum zUICustomHUDIcon
{
    eHUDIcon_CloseFollow,
    eHUDIcon_Follow,
    eHUDIcon_Guard,
    eHUDIcon_Stunned,
    eHUDIcon_Portrait,
    eHUDIcon_Count
};

class zUICustomHUDManager : public zUICustom
{
public:
    zUICustomHUDManager(zUI* ui);

    bool GetMRIMasterCheat();
    bool GetFROMasterCheat();
    void PowerUpMRIAdd(U32 level);
    void PowerUpFROAdd(U32 level);
    void PowerUpMRIRemove(U32 level);
    void PowerUpFRORemove(U32 level);
    void PowerUpMRIUpgrade(U32 level);
    void PowerUpFROUpgrade(U32 level);
    void PlayerEnterDefeated();
    void PlayerExitDefeated();
    void ResetUVs();
    bool IsPlayerHUDInState(S32 state);
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    bool IsMRIFullUpgraded();
    bool IsFROFullUpgraded();
    void HideHUD();
    void SetPowerUps(S32 index);
    void SetPowerUps();
    void SetHealthBars();
    void SetMRIMasterCheat(bool enable);
    void SetFROMasterCheat(bool enable);
    void CheckExpPointsPly1(S32 index);
    void CheckExpPointsPly2(S32 index);
    void ClearExpPointsTextPly1();
    void ClearExpPointsTextPly2();
    virtual void Init();
    void PressToUpgradeMRI(bool show);
    void PressToUpgradeFRO(bool show);
    void SetHealthBarMRI(S32 level);
    void SetHealthBarFRO(S32 level);
    void SetExpPointsRatioMRI(F32 ratio);
    void SetExpPointsRatioFRO(F32 ratio);
    void SetHealthRatioMRI(F32 ratio, bool defeated, bool decrease);
    void SetHealthRatioFRO(F32 ratio, bool defeated, bool decrease);
    void SetExpPointsTextPLY1(const char* text);
    void SetExpPointsTextPLY2(const char* text);

    bool IsHUDOn() const
    {
        return hudOn;
    }

    // GUESSED NAMES
    zUIText* healthPly1Text;
    zUIText* healthPly2Text;
    zUIText* expPointsPly1Text;
    zUIText* expPointsPly2Text;
    zUIText* upgradePly1Text;
    zUIText* upgradePly2Text;
    zUIModel* logoMRI;
    zUIModel* logoFRO;
    zUIModel* barMRI;
    zUIModel* barFRO;
    zUI* iconsMRI[eHUDIcon_Count];
    zUI* iconsFRO[eHUDIcon_Count];
    bool hudOn;
    S32 defeatedCount;
};

extern zUICustomHUDManager* pUICustomHUDManager;

void zUICustomHUDParseINI(const char* filename);

#endif
