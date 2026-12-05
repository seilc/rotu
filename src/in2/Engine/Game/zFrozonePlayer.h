#ifndef ZFROZONEPLAYER_H
#define ZFROZONEPLAYER_H

#include "zCommonPlayer.h"

class zFrozonePlayer : public zCommonPlayer
{
public:
    virtual void Exit();
    virtual void SetupRumbles();
    virtual void Rumble(U32 rumbleType);
    virtual S32* GetHeadBones();
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const;
    virtual void BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    virtual void Init(xEntAsset* asset);
    virtual F32 GetHierarchyMasterRadius() const;
    virtual void InitActions();
    virtual void Reset();
    virtual void RenderEffects();
    virtual void BoundUpdate(xVec3* _pos);
    virtual void UpdateAttackFX(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level);
    virtual void LoadUpgrades();
    virtual void LoadSetupUpgrades();
    F32 GetFreezeRayRange() const;
    virtual void PlayGetHitSound();
};

void zPlayerFROCreatePartAtPort(S32 port);
void zPlayerFROSetLastUsedPad(S32 port);
S32 zPlayerFROGetLastUsedPad();

#endif
