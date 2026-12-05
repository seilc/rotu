#ifndef ZUICUSTOMHUD_H
#define ZUICUSTOMHUD_H

#include "zUICustom.h"

class zUICustomHUDManager : public zUICustom
{
public:
    zUICustomHUDManager(zUI* ui);

    bool GetMRIMasterCheat();
    bool GetFROMasterCheat();
    void PowerUpMRIAdd(U32);
    void PowerUpFROAdd(U32);
    void PowerUpFRORemove(U32 level);
    bool IsMRIFullUpgraded();
    bool IsFROFullUpgraded();
    void HideHUD();
    void SetPowerUps(S32);
    void SetPowerUps();
    void SetHealthBars();
    void SetMRIMasterCheat(bool);
    void SetFROMasterCheat(bool);
    void CheckExpPointsPly1(S32);
    void CheckExpPointsPly2(S32);
    void ClearExpPointsTextPly1();
    void ClearExpPointsTextPly2();
    void PressToUpgradeMRI(bool);
    void PressToUpgradeFRO(bool);
    void SetExpPointsRatioMRI(F32);
    void SetExpPointsRatioFRO(F32);
    void SetHealthRatioMRI(F32, bool, bool);
    void SetHealthRatioFRO(F32, bool, bool);
    void SetExpPointsTextPLY1(const char*);
    void SetExpPointsTextPLY2(const char*);
    void PlayerEnterDefeated();
    void PlayerExitDefeated();
    bool IsPlayerHUDInState(S32 state);

    bool IsHUDOn() const
    {
        return hudOn;
    }

    zUI* healthPly1Text;
    zUI* healthPly2Text;
    zUI* expPointsPly1Text;
    zUI* expPointsPly2Text;
    zUI* upgradePly1Text;
    zUI* upgradePly2Text;
    zUI* logoMRI;
    zUI* logoFRO;
    zUI* barMRI;
    zUI* barFRO;
    zUI* aiMRICloseFollow;
    zUI* aiMRIFollow;
    zUI* aiMRIGuard;
    zUI* aiMRIStunned;
    zUI* portraitMRI;
    zUI* aiFROCloseFollow;
    zUI* aiFROFollow;
    zUI* aiFROGuard;
    zUI* aiFROStunned;
    zUI* portraitFRO;
    bool hudOn;
    S32 defeatedCount;
};

extern zUICustomHUDManager* pUICustomHUDManager;

void zUICustomHUDParseINI(const char*);

#endif
