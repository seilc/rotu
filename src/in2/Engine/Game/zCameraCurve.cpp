#include "xCommon.h"
#include "zCameraCurve.h"

#include "xCam.h"
#include "xDebugTweak.h"
#include "xEnt.h"
#include "xGlobals.h"
#include "xSpacePartitionTree.h"
#include "xSplineAsset.h"
#include "xstransvc.h"
#include "zCam.h"
#include "zCamPool.h"
#include "zCamSpline.h"
#include "zCamTargetSpline.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zPlayer.h"

void zCameraCurve::Follower::Init(const zCameraCurve& curveInfo, const xVec3& playerPos)
{
    mCurves = &curveInfo;
    Reset();
    UpdatePosition(playerPos);
}

void zCameraCurve::Follower::Reset()
{
    mInfo.mCurveU[eCamCurve_Player] = HUGE;
}

F32 zCameraCurve::Follower::InterpVal(F32 frac, F32 start, F32 end, F32 defaultValue)
{
    if (start == 0.0f)
        start = defaultValue;
    if (end == 0.0f)
        end = defaultValue;
    if (start == end)
        return start;
    return frac * (end - start) + start;
}

void zCameraCurve::Follower::UpdatePosition(F32 playerU)
{
    mInfo.mCurveU[eCamCurve_Player] = playerU;
    mInfo.mCurveU[eCamCurve_Camera] = CameraUFromPlayerU(playerU, mInfo.mBeadIndex, mInfo.mBeadIndexFrac);
    mCurves->Curve(eCamCurve_Camera)->evaluate(mInfo.mCurveU[eCamCurve_Camera], mInfo.mCurvePos[eCamCurve_Camera]);

    mValidPlayerPathPos = false;

    const zCameraCurveBead* const b0 = mCurves->Bead(mInfo.mBeadIndex);
    const zCameraCurveBead* const b1 = mCurves->Bead(mInfo.mBeadIndex + 1);
    mInfo.mDistanceScale = InterpVal(mInfo.mBeadIndexFrac, b0->mDistanceAdjust, b1->mDistanceAdjust, 1.0f);
    mInfo.mLeadOffset = InterpVal(mInfo.mBeadIndexFrac, b0->mLeadOffset, b1->mLeadOffset, 0.0f);
    mInfo.mYOffset = InterpVal(mInfo.mBeadIndexFrac, b0->mYOffset, b1->mYOffset, 0.0f);
    mInfo.mPitchOffset = InterpVal(mInfo.mBeadIndexFrac, b0->mPitchOffset, b1->mPitchOffset, 0.0f);
    mInfo.mTargetMarginAngle = InterpVal(mInfo.mBeadIndexFrac, b0->mTargetMarginAngle, b1->mTargetMarginAngle, -20.0f);
    mInfo.mTargetRadius = InterpVal(mInfo.mBeadIndexFrac, b0->mTargetRadius, b1->mTargetRadius, 2.0f);
    mInfo.mNearWallScale = InterpVal(mInfo.mBeadIndexFrac, b0->mNearWallAdjust, b1->mNearWallAdjust, 1.0f);
    mInfo.mFarWallScale = InterpVal(mInfo.mBeadIndexFrac, b0->mFarWallAdjust, b1->mFarWallAdjust, 1.0f);
}

void zCameraCurve::Follower::UpdatePosition(const xVec3& playerPos)
{
    F32 newPlayerU;
    mCurves->Curve(eCamCurve_Player)->project_point(playerPos, &newPlayerU, NULL, mInfo.mCurveU[eCamCurve_Player]);
    UpdatePosition(newPlayerU);
}

xVec3& zCameraCurve::Follower::PlayerPathPos()
{
    if (!mValidPlayerPathPos) {
        mCurves->Curve(eCamCurve_Player)->evaluate(PlayerU(), mInfo.mCurvePos[eCamCurve_Player]);
        mValidPlayerPathPos = true;
    }
    return mInfo.mCurvePos[eCamCurve_Player];
}

const zCameraCurve::BeadInfo& zCameraCurve::Follower::InterpBeadInfo(bool wantPlayerPathPosition)
{
    if (wantPlayerPathPosition) {
        const xVec3& forcePlayerPathPosUpdate = PlayerPathPos();
    }

    return mInfo;
}

F32 zCameraCurve::Follower::CameraUFromPlayerU(F32 playerU, S32& outBeadIndex, F32& outBeadIndexFrac) const
{
    S32 index = mCurves->FindBeadPlayerU(playerU);
    const zCameraCurveBead* result = mCurves->Bead(index);
    playerU = CLAMP(playerU, 0.0f, 1.0f);
    F32 frac;
    F32 diffPlayerU = result[1].CurveU(eCamCurve_Player) - result->CurveU(eCamCurve_Player);
    if (diffPlayerU == 0.0f)
        frac = 0.0f;
    else
        frac = (playerU - result->CurveU(eCamCurve_Player)) / diffPlayerU;
    F32 cameraU = frac * (result[1].CurveU(eCamCurve_Camera) - result->CurveU(eCamCurve_Camera)) + result->CurveU(eCamCurve_Camera);
    outBeadIndex = index;
    outBeadIndexFrac = frac;
    return cameraU;
}

static zCamPool<zCamTargetSpline> sCamCurvePOIPool;
static zCamPool<zCamSpline> sCamCurveRailPool;
xCam* zCameraCurve::sLastAddedCam;

void zCameraCurve_Init(void* base, void* asset)
{
    ((zCameraCurve*)base)->Init((zCameraCurveAsset*)asset);
}

void zCameraCurve::Init(zCameraCurveAsset* asset)
{
    asset->Validate();
    xBaseInit(this, asset);
    if (linkCount)
        link = asset->Links();
    eventFunc = zCameraCurve_EventCB;

    mAsset = asset;
    InitOneCurve(eCamCurve_Player);
    InitOneCurve(eCamCurve_Camera);

    switch (asset->mCameraType) {
    case eCamCurveCam_POI:
        if (sCamCurvePOIPool.NumCameras() == 0) {
            sCamCurvePOIPool.AddCamera("Camera|Curve:POI_0|");
            sCamCurvePOIPool.AddCamera("Camera|Curve:POI_1|");
            sCamCurvePOIPool.AddCamera("Camera|Curve:POI_2|");
            sCamCurvePOIPool.AddCamera("Camera|Curve:POI_3|");
        }
        mCamPool = &sCamCurvePOIPool;
        break;
    case eCamCurveCam_Rail:
        if (sCamCurveRailPool.NumCameras() == 0) {
            sCamCurveRailPool.AddCamera("Camera|Curve:Rail_0|");
            sCamCurveRailPool.AddCamera("Camera|Curve:Rail_1|");
            sCamCurveRailPool.AddCamera("Camera|Curve:Rail_2|");
            sCamCurveRailPool.AddCamera("Camera|Curve:Rail_3|");
        }
        mCamPool = &sCamCurveRailPool;
        break;
    }
}

void zCameraCurve::SceneExit()
{
    sCamCurveRailPool.SceneExit();
    sCamCurvePOIPool.SceneExit();
    sLastAddedCam = NULL;
}

void zCameraCurve::InitOneCurve(eCamCurve whichCurve)
{
    const xNurbs* pCurve = (const xNurbs*)xSTFindAsset(mAsset->mCurveID[whichCurve]);
    mCurve[whichCurve] = (xNurbs*)pCurve;
    if (pCurve) {
        mCurveLength[whichCurve] = pCurve->approximate_length(pCurve->numKnots() * 4);
        mRenderIncU[whichCurve] = 2.0f / mCurveLength[whichCurve];
    }
}

S32 zCameraCurve::FindBeadPlayerU(F32 playerU) const
{
    playerU = CLAMP(playerU, 0.0f, 1.0f);

    const zCameraCurveBead* search = mAsset->Beads();

    S32 lo = 0;
    S32 hi = mAsset->mNumBeads - 1;
    S32 test = 0;
    while (hi > lo) {
        test = (lo + hi) >> 1;
        F32 testU = search[test].mCurveU[eCamCurve_Player];
        if (playerU > testU)
            lo = test + 1;
        else if (playerU < testU)
            hi = test;
        else
            return test;
    }
    if (test < lo)
        return test;
    return lo - 1;
}

void zCameraCurve::Start(xCam&)
{
}

void zCameraCurve::Stop(xCam&)
{
    mCamera = NULL;
}

bool zCameraCurve::Activate(const xCamTransitionParams* transition, bool forceRestart)
{
    xCam* theCam = mCamPool->GetNextCamera();
    if (theCam) {
        zCamSplineCommonMix* splineHelper = theCam->get_common_mix();
        splineHelper->SetCurves(this);
        theCam->owner = id;
        globals.cam->transition_to(*theCam, transition, forceRestart, false);
        sLastAddedCam = theCam;
        return true;
    }
    return false;
}

void zCameraCurve_EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    switch (toEvent) {
    case eEventSwitch:
        ((zCameraCurve*)to)->Activate(NULL, toParam && toParam[0] != 0.0f);
        break;
    case eEventEnable:
    case eEventDisable:
        break;
    case eEventDebugReset:
        ((zCameraCurve*)to)->Reset();
        break;
    }
}

void zCameraCurve::Reset()
{
    Init(mAsset);
}
