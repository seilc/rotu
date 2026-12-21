#include "xCommon.h"
#include "zCam.h"

#include "xCamTransition.h"
#include "xDebugTweak.h"
#include "xEvent.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zCameraCurve.h"
#include "zCamMarker.h"
#include "zCommonPlayer.h"
#include "zCommonPlayerActions.h"
#include "zEntTrigger.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zOtherAsset.h"
#include "zPlayer.h"
#include "zScene.h"

static void zCamCollideTriggersCamera();
static void zCamCollideTriggersCamTarget(xScene* sc);
static void zCamUpdateBlendedTargets(F32 dt);

class zTargetBlender
{
public:
    const xVec3& Update(F32 dt);

    void Reset()
    {
        mResult = mLastPos;
        mBlending = false;
        mFirstTime = true;
    }
    void SetBlendTime(F32 time, bool lazy)
    {
        mBlendTime = time;
        mLazy = lazy;
    }
    F32 BlendTime()
    {
        return mBlendTime;
    }
    bool IsBlending() { return mBlending; }

    void blend(F32& o, F32 a, F32 b, F32 s)
    {
        o = a * (1.0f - s) + b * s;
    }

    void SetGoal(const xVec3& position, S32 numTargets)
    {
        mPositionIn = position;
        mNumTargetsIn = numTargets;
    }

    const xVec3& Result() const { return mResult; }

    operator const xVec3&() const { return Result(); }

private:
    F32 mBlendTime;
    bool mLazy;
    xVec3 mPositionIn;
    S32 mNumTargetsIn;
    bool mBlending;
    bool mFirstTime;
    xVec3 mLastPos;
    xVec3 mStartPos;
    xVec3 mResult;
    S32 mNumTargets;
    F32 mTime;
};

const xVec3& zTargetBlender::Update(F32 dt)
{
    if (mFirstTime) {
        mNumTargets = mNumTargetsIn;
        mFirstTime = false;
    }
    if (!mBlending && BlendTime() > 0.0f) {
        if (mNumTargetsIn != mNumTargets) {
            mNumTargets = mNumTargetsIn;
            mStartPos = mResult;
            mLastPos = mPositionIn;
            mBlending = true;
            mTime = 0.0f;
        } else {
            mResult = mPositionIn;
        }
    }

    if (mBlending) {
        if (mNumTargetsIn != mNumTargets) {
            mNumTargets = mNumTargetsIn;
            mStartPos = mResult;
            mLastPos = mPositionIn;
            mTime = 0.0f;
        }
        if (!mLazy || !xVec3Eq(mPositionIn, mLastPos, 0.01f)) {
            F32 t;
            mLastPos = mPositionIn;
            mTime += dt;

            if (mTime < BlendTime()) {
                t = mTime / BlendTime();
            } else {
                mBlending = false;
                t = 1.0f;
            }
            F32 s = t;
            blend(mResult.x, mStartPos.x, mPositionIn.x, s);
            blend(mResult.y, mStartPos.y, mPositionIn.y, s);
            blend(mResult.z, mStartPos.z, mPositionIn.z, s);
        }
    }
    return *this;
}

namespace
{
U32 input_disabled;
bool have_default_orientation;
xVec3 default_orientation = { 0.0f, 0.0f, 0.0f };
xCamGroup global_cam;
xCamScreen global_screen;
zTargetBlender blendedLookat;
zTargetBlender blendedMidPoint;
zTargetBlender blendedFloorMount;
bool sYTrackingBelowFloorEnabled;
bool firstFrame = true;
xVec3 lastCameraLookAt;

inline void init_debug_cam(xScene&) {}
inline void reset_debug_cam() {}
inline bool update_debug_cam(F32) { return false; }
} // namespace

void zCamSceneEnter(zScene& scene)
{
    xCam::scene_enter();

    have_default_orientation = false;
    input_disabled = 0;

    globals.screen = &global_screen;
    globals.screen->create(FB_XRES, FB_YRES);
    globals.screen->set_scene(scene);
    globals.screen->set_fov(globals.settings.CameraFOV);

    globals.cam = &global_cam;
    globals.cam->create();
    globals.cam->fov_default = globals.screen->fov;

    zCamReset(false);

    init_debug_cam(scene);
}

void zCamSceneExit()
{
    xDebugRemoveTweaks("Camera|Follow|");
    globals.cam->destroy();
    globals.screen->destroy();
    zCameraCurve::SceneExit();
    zCamBinaryPOI::SceneExit();
    xCam::scene_exit();
    firstFrame = true;
}

void zCamReset(bool refreshCameraTarget)
{
    input_disabled = 0;
    globals.cam->reset();

    reset_debug_cam();

    CURPLAYERS[0]->SetCamera();

    blendedLookat.Reset();
    blendedMidPoint.Reset();
    blendedFloorMount.Reset();
    blendedLookat.SetBlendTime(1.0f, false);
    blendedMidPoint.SetBlendTime(1.0f, false);
    blendedFloorMount.SetBlendTime(1.0f, false);
    firstFrame = true;
    zCamSetYTracking(false);
    if (refreshCameraTarget) {
        zCamUpdateBlendedTargets(0.0f);
        lastCameraLookAt = globals.cameraLookAt;
    }
}

void zCamSetCamera(U32 cameraID, bool forceRestart)
{
    if (forceRestart) {
        blendedLookat.Reset();
        blendedMidPoint.Reset();
        blendedFloorMount.Reset();
        zCamUpdateBlendedTargets(0.0f);
        lastCameraLookAt = globals.cameraLookAt;
    }
    if (cameraID) {
        zEntEvent(cameraID, eEventSwitch, forceRestart ? 1.0f : 0.0f);
        if (globals.cam->primary) {
            globals.cam->mat = globals.cam->primary->mat;
            globals.cam->coll_mat = globals.cam->primary->coll_mat;
            F32 len;
            xVec3NormalizeXZMacro(&globals.cam->coll_atXZ, &globals.cam->coll_mat.at, &len);
            globals.cam->coll_atXZ.y = 0.0f;
        }
    }
}

void zCamSceneSetup()
{
    zCamCollideTriggersCamera();
    zCamCollideTriggersCamTarget(globals.sceneCur);
}

void zCamHalfAngleIntercept(xVec3& o, const xVec3& A, const xVec3& B, const xVec3& C)
{
    xVec3 BC;
    F32 lengthBC;
    xVec3 BA, CA;
    BC.Sub(C, B);
    lengthBC = BC.length();
    if (lengthBC < EPSILON) {
        o = B;
        return;
    }
    BA.Sub(A, B);
    CA.Sub(A, C);
    F32 lengthBA = BA.length();
    F32 lengthCA = CA.length();
    if (lengthBA < EPSILON || lengthCA < EPSILON) {
        if (lengthBA <= lengthCA)
            o = B;
        else
            o = C;
        return;
    }

    F32 angleA2 = 0.5f * xacos(BA.dot(CA) / (lengthBA * lengthCA));
    F32 angleB = xacos(BA.dot(BC) / (lengthBA * lengthBC));
    F32 angleCPrime = M_PI - (angleB + angleA2);

    F32 lengthBCPrime = lengthBA * isin(angleA2) / isin(angleCPrime);
    o.AddScale(B, BC, lengthBCPrime / lengthBC);
}

xVec3& zCamLookPlayer()
{
    return globals.cameraLookAt;
}

xVec3& zCamTransitionTarget()
{
    return globals.cameraLookAt;
}

void zCamSetYTracking(bool enable)
{
    sYTrackingBelowFloorEnabled = enable;
}

bool zCamIsChangingFocus()
{
    return blendedLookat.IsBlending();
}

static F32 GetTargetFloorHeight(S32 whichTarget)
{
    zCommonPlayer* player = (zCommonPlayer*)CURPLAYERS[whichTarget];
    F32 mountY = player->GetFloorPosition()->y;
    if (player->actionManager.GetCurrentActionID() != ezCommonPlayerActions_Ledge) {
        F32 dyFromMount = player->frame->mat.pos.y - mountY;
        if (dyFromMount > 3.5f)
            mountY = player->frame->mat.pos.y;
        else if (dyFromMount < 0.0f) {
            if (sYTrackingBelowFloorEnabled || player->IsCheating()) {
                mountY = player->frame->mat.pos.y;
            }
        }
    }
    return mountY;
}

F32 zCamFloorMountY()
{
    return blendedFloorMount.Result().y;
}

static void zCamCollideTriggersCamera()
{
    xScene& s = *globals.sceneCur;
    xSphere camSphere;
    xVec3 dummyDir;

    camSphere.center = globals.cam->mat.pos;
    camSphere.r = 0.1f;

    dummyDir.assign(0.0f, 0.0f, 0.0f);
    zEntTrigger** it = (zEntTrigger**)s.trigs;
    zEntTrigger** end = it + s.numTrigs;
    for (; it != end; ++it) {
        zEntTrigger& trig = **it;
        if (!xBaseIsEnabled(&trig))
            continue;
        const xTriggerAsset& asset = zEntTriggerAsset(trig);

        if (asset.flags & (eSpecialVolumesMask | eDirectionalTrigger)) {
            continue;
        }

        bool want_enter = false, want_exit = false;
        const xLinkAsset* link = trig.link;
        const xLinkAsset* end_link = link + trig.linkCount;
        for (; link != end_link; ++link) {
            if (link->srcEvent == eEventEnterCamera)
                want_enter = true;
            else if (link->srcEvent == eEventExitCamera)
                want_exit = true;
        }

        want_enter = want_enter && !(trig.entered & 0x4);
        want_exit = want_exit && (trig.entered & 0x4);
        if (!want_enter && !want_exit) {
            continue;
        }
        bool inside = zEntTriggerHitsSphere(trig, camSphere, dummyDir);
        if (inside)
            trig.entered |= 0x4;
        else
            trig.entered &= ~0x4;

        if (want_enter && inside)
            zEntEvent(&trig, eEventEnterCamera);
        else if (want_exit && !inside)
            zEntEvent(&trig, eEventExitCamera);
    }
}

static void zCamCollideTriggersCamTarget(xScene* sc)
{
    xVec3 end_pos = zCamLookPlayer();
    xVec3 start_pos = lastCameraLookAt;

    xVec3 frame_disp;
    xVec3Sub(frame_disp, end_pos, start_pos);

    xVec3 frame_dir;
    F32 frame_dist = xVec3NormalizeSafe(frame_dir, frame_disp);
    if (0.0f == frame_dist) {
        frame_dir = globals.cam->mat.at;
    }

    for (S32 i = sc->numTrigs - 1; i >= 0; i--) {
        zEntTrigger* trig = (zEntTrigger*)sc->trigs[i];
        if (!xBaseIsEnabled(trig)) {
            continue;
        }

        xTriggerAsset* tasset = &trig->Asset();

        xRay3 ray;
        ray.origin = start_pos;
        ray.dir = frame_dir;
        ray.min_t = 0.0f;
        ray.max_t = frame_dist;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        bool start_inside = (trig->entered & 0x20) ? true : false;
        bool end_inside = false;
        bool collide = false;

        switch (trig->subType) {
        case eEntTriggerTypeBox:
            xVec3 start, end;
            xMat4x3ToLocal(&end, &trig->frame->mat, &end_pos);
            xMat4x3ToLocal(&start, &trig->frame->mat, &start_pos);
            collide = xRayHitsTrigger(start, end, trig->triggerBox, end_inside);
            break;
        case eEntTriggerTypeSphere:
            xSphere sphere;
            sphere.center = tasset->p[0];
            sphere.r = tasset->p[1].x;
            collide = xRayHitsTrigger(start_pos, end_pos, frame_dir, frame_dist, sphere,
                                      end_inside);
            break;
        }

        if (!start_inside && (end_inside || collide)) {
            if (!(tasset->flags & eDirectionalTrigger) || xVec3Dot(&tasset->direction, &ray.dir) <= 0.0f) {
                zEntEvent(trig, eEventEnterCameraTarget);
            }
            trig->entered |= 0x20;
        }

        if (!end_inside && (start_inside || collide)) {
            if (!(tasset->flags & eDirectionalTrigger) || xVec3Dot(&tasset->direction, &ray.dir) <= 0.0f) {
                zEntEvent(trig, eEventExitCameraTarget);
            }
            trig->entered &= ~0x20;
        }
    }

    zEntTrigger* camVolumeTriggers[3];
    S32 numVolumes = zSpecialTriggersTree::IntersectingSphere(zCamTransitionTarget(), 0.0f, eCameraTransitionVolume, 0, 3, camVolumeTriggers);
    for (S32 i = 0; i < numVolumes; i++) {
        xCamTransition* camTransition = camVolumeTriggers[i]->camTransition;
        if (camTransition && !camTransition->IsActive()) {
            camTransition->Start();
        }
    }
}

static void zCamUpdateBlendedTargets(F32 dt)
{
    S32 theSingleFocusTarget = -1, dontFocus = -1;
    bool hasFocus = true;

    if (CURPLAYERS.size() > 1) {
        if (CURPLAYERS[0]->GetCameraFocus() == 0 && CURPLAYERS[1]->GetCameraFocus() == 0) {
            hasFocus = false;
        } else {
            if (CURPLAYERS[0]->GetCameraFocus() == 0) {
                dontFocus = 0;
            }
            else if (CURPLAYERS[1]->GetCameraFocus() == 0) {
                dontFocus = 1;
            }

            if (dontFocus >= 0) {
                theSingleFocusTarget = 1 - dontFocus;
            }
        }
    } else {
        theSingleFocusTarget = 0;
    }
    if (hasFocus) {
        if (theSingleFocusTarget >= 0) {
            xVec3 floorMount = { 0.0f, GetTargetFloorHeight(theSingleFocusTarget), 0.0f };
            blendedFloorMount.SetGoal(floorMount, theSingleFocusTarget + 1);
            xVec3 pos = CURPLAYERS[theSingleFocusTarget]->frame->mat.pos;
            pos.y = floorMount.y;
            blendedMidPoint.SetGoal(pos, theSingleFocusTarget + 1);
            blendedLookat.SetGoal(pos, theSingleFocusTarget + 1);
        } else {
            xVec3 floorMount0 = { 0.0f, GetTargetFloorHeight(0), 0.0f };
            xVec3 floorMount1 = { 0.0f, GetTargetFloorHeight(1), 0.0f };
            xVec3 midPointFM;
            midPointFM.Average(floorMount0, floorMount1);
            blendedFloorMount.SetGoal(midPointFM, 3);

            xVec3 Pos0 = CURPLAYERS[0]->frame->mat.pos;
            Pos0.y = floorMount0.y;
            xVec3 Pos1 = CURPLAYERS[1]->frame->mat.pos;
            Pos1.y = floorMount1.y;
            xVec3 midPoint;
            midPoint.Average(Pos0, Pos1);
            blendedMidPoint.SetGoal(midPoint, 3);

            xVec3 lookAt;
            zCamHalfAngleIntercept(lookAt, globals.cam->mat.pos, Pos0, Pos1);
            blendedLookat.SetGoal(lookAt, 3);
        }

        globals.cameraLookAt = blendedLookat.Update(dt);
        globals.cameraPlayersMidpoint = blendedMidPoint.Update(dt);
        blendedFloorMount.Update(dt);
    }
}

static void zCamDoAnalogInput()
{
    globals.cam->analog.ang = 0.0f;
    globals.cam->analog.dir.assign(1.0f, 0.0f);
    globals.cam->analog.mag = 0.0f;
    globals.cam->analog.offset.assign(0.0f);
}

void zCamUpdate(F32 dt)
{
    lastCameraLookAt = globals.cameraLookAt;

    zCamDoAnalogInput();

    zCamUpdateBlendedTargets(dt);

    globals.cam->update(*globals.sceneCur, dt);

    bool InDebugCam = update_debug_cam(dt);
    if (!InDebugCam) {
        if (globals.screen->fov != globals.cam->fov) {
            globals.screen->set_fov(globals.cam->fov);
        }
        globals.screen->set_world_matrix(globals.cam->mat);
    }

    zCamCollideTriggersCamera();

    zCamCollideTriggersCamTarget(globals.sceneCur);
}

void zCamPrepareRender()
{
    globals.screen->prepare_render();
}

void zCamBeginRender()
{
    globals.screen->begin_render(false);
}

void zCamEndRender()
{
    globals.screen->end_render();
}

void zCamAdd(xCam& cam, bool force_cut)
{
    globals.cam->add(cam, force_cut);
}

void zCamRemove(xCam& cam, bool force_cut)
{
    globals.cam->remove(cam, force_cut);
}

void zCamSetStartOrientation(U32 pointer_id)
{
    U32 size;
    void* a = xSTFindAsset(pointer_id, &size);
    const pointer_asset& pa = *(pointer_asset*)a;
    zCamSetStartOrientation(pa.yaw, pa.pitch, pa.roll);
}

void zCamSetStartOrientation(F32 yaw, F32 pitch, F32 roll)
{
    have_default_orientation = true;
    default_orientation.assign(yaw, pitch, roll);
}

xCam* zCamGetPrimary()
{
    return globals.cam->primary;
}

F32 zCamGetCameraPlayerAudioBias()
{
    return globals.cam->cameraPlayerAudioBias;
}

xMat4x3& zCamGetMatrix()
{
    return globals.cam->mat;
}
