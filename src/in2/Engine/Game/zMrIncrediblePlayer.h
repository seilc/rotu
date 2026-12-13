#ifndef ZMRINCREDIBLEPLAYER_H
#define ZMRINCREDIBLEPLAYER_H

#include "zCommonPlayer.h"

struct zMrIncrediblePlayer : zCommonPlayer
{
    virtual void Exit();
    virtual void SetupRumbles();
    virtual void Rumble(U32 rumbleType);
    virtual void Init(xEntAsset* asset);
    void InitAtomicRenderOrder();
    virtual void SceneSetup();
    virtual void Reset();
    virtual void DefaultBeginUpdate(F32 dt);
    virtual void DefaultUpdate(F32 dt, bool defeated);
    virtual void RenderEffects();
    virtual void BoundUpdate(xVec3* _pos);
    virtual void BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone);
    void Update_FX(F32 dt);
    void Update_Particles(F32);
    virtual bool AllowInteraction(zInteraction*);
    bool SuperSlamming() const;
    virtual void UpdateAttackFX(F32 dt);
    virtual F32 InitialDepenetrationVelocity();
    virtual void BreakGrab();
    virtual xVec3 get_target();
    virtual void InitActions();
    virtual void SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level);
    virtual void LoadUpgrades();
    virtual void SetFrozenThrowDamage(U32 enable) { frozenThrowDamage = enable; }
    virtual U32 GetFrozenThrowDamage() { return frozenThrowDamage; }
    virtual void LoadSetupUpgrades();
    virtual S32* GetHeadBones();
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const;
    virtual F32 GetHierarchyMasterRadius() const;
    virtual bool CollideWithNPC();
    virtual void PlayGetHitSound();
    virtual xEnt* GetCarriedEntity();

    S32 lastSlickness;
    F32 minVelmag;
    F32 surfDamping;
    S32 surfSlickness;
    F32 surfFriction;
    U32 surfSticky;

private:
    F32 ShockRadius; // GUESSED NAME
    F32 ShockRadiusOld; // GUESSED NAME
    U32* atomics_order;
    U32 atomics_count;
    xVec3 bone_adjust;
    xVec3 prev_at;
    xVec3 prev_bi_normal;
    F32 x_lean;
    F32 y_lean;
    F32 last_sign;
    U32 frozenThrowDamage; // GUESSED NAME
    U32 modelRender; // GUESSED NAME
    U8 unk1390[0x4];
    xResponseCurve mShockWaveAlphaCurve; // GUESSED NAME
};

void zPlayerMRICreatePartAtPort(S32 port);
void zPlayerMRISetLastUsedPad(S32 port);
S32 zPlayerMRIGetLastUsedPad();

#endif
