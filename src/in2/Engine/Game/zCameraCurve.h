#ifndef ZCAMERACURVE_H
#define ZCAMERACURVE_H

#include "xBase.h"
#include "xVec3.h"
#include "zCameraCurveAsset.h"

struct xCam;
struct xCamTransitionParams;
class xNurbs;
class zCamPoolBase;

class zCameraCurve : public xBase
{
public:
    struct BeadInfo
    {
        S32 mBeadIndex;
        F32 mBeadIndexFrac;
        F32 mCurveU[2];
        xVec3 mCurvePos[2];
        F32 mDistanceScale;
        F32 mPitchOffset;
        F32 mTargetRadius;
        F32 mTargetMarginAngle;
        F32 mLeadOffset;
        F32 mYOffset;
        F32 mNearWallScale;
        F32 mFarWallScale;
    };

    class Follower
    {
    public:
        void Init(const zCameraCurve& curveInfo, const xVec3& playerPos);
        void Reset();
        void UpdatePosition(F32 playerU);
        void UpdatePosition(const xVec3& playerPos);
        const xVec3& CameraPathPos() const { return mInfo.mCurvePos[eCamCurve_Camera]; }
        xVec3& PlayerPathPos();
        F32 PlayerU() const { return mInfo.mCurveU[eCamCurve_Player]; }
        const BeadInfo& InterpBeadInfo(bool wantPlayerPathPosition = false);

    private:
        F32 InterpVal(F32 frac, F32 start, F32 end, F32 defaultValue);
        F32 CameraUFromPlayerU(F32 playerU, S32& outBeadIndex, F32& outBeadIndexFrac) const;

        bool mValidPlayerPathPos;
        const zCameraCurve* mCurves;
        BeadInfo mInfo;
    };

    void Init(zCameraCurveAsset* asset);
    static void SceneExit();
    void Start(xCam&);
    void Stop(xCam&);
    bool Activate(const xCamTransitionParams* transition, bool forceRestart);
    void Reset();
    S32 FindBeadPlayerU(F32 playerU) const;
    const zCameraCurveBead* Bead(S32 beadIndex) const { return mAsset->Bead(beadIndex); }
    const xNurbs* Curve(eCamCurve whichCurve) const { return mCurve[whichCurve]; }

private:
    void InitOneCurve(eCamCurve whichCurve);

    static xCam* sLastAddedCam;

    zCameraCurveAsset* mAsset;
    xNurbs* mCurve[2];
    F32 mCurveLength[2];
    F32 mRenderIncU[2];
    zCamPoolBase* mCamPool;
    const xCam* mCamera;
};

void zCameraCurve_Init(void* base, void* asset);
void zCameraCurve_EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32);

#endif
