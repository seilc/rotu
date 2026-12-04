#ifndef ZUICUSTOMHUD_H
#define ZUICUSTOMHUD_H

#include "zUICustom.h"

class zUICustomHUDManager : public zUICustom
{
public:
    zUICustomHUDManager(zUI* ui);

    bool GetMRIMasterCheat();
    bool GetFROMasterCheat();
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

    bool IsHUDOn() const
    {
        return hudOn;
    }

private:
    U8 unk8[0x50];
    bool hudOn;
    S32 defeatedCount;
};

extern zUICustomHUDManager* pUICustomHUDManager;

#endif
