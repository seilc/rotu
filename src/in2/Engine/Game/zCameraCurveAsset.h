#ifndef ZCAMERACURVEASSET_H
#define ZCAMERACURVEASSET_H

#include "xBaseAsset.h"

struct xLinkAsset;

enum eCamCurveCam
{
    eCamCurveCam_POI,
    eCamCurveCam_Rail,
    eCamCurveCam_NumCam
};

enum eCamCurve
{
    eCamCurve_Player,
    eCamCurve_Camera,
    eCamCurve_NumCurve
};

struct zCameraCurveBead
{
    F32 mCurveU[2];
    F32 mDistanceAdjust;
    F32 mPitchOffset;
    F32 mTargetRadius;
    F32 mTargetMarginAngle;
    F32 mLeadOffset;
    F32 mYOffset;
    F32 mNearWallAdjust;
    F32 mFarWallAdjust;

    F32 CurveU(eCamCurve whichCurve) const { return mCurveU[whichCurve]; }
};

struct zCameraCurveAsset : xBaseAsset
{
    friend class zCameraCurve;

private:
    U8 mVersion;
    U8 pad[3];
    S32 mCameraType;
    U32 mFlags;
    S32 mTransitionType;
    F32 mTransitionTime;
    U32 mCurveID[2];
    S32 mNumBeads;

public:
    void Validate() const {}
    const zCameraCurveBead* Beads() const { return (const zCameraCurveBead*)(this + 1); }
    const zCameraCurveBead* Bead(S32 index) const { return &Beads()[index]; }
    xLinkAsset* Links() const { return (xLinkAsset*)(Beads() + mNumBeads); }
    U32 GetCurveID(eCamCurveCam curveType) { return mCurveID[curveType]; }
};

#endif
