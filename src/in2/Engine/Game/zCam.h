#ifndef ZCAM_H
#define ZCAM_H

#include "zCamPlayer.h"

void zCamSetCamera(U32 cameraID, bool forceRestart);
xVec3& zCamLookPlayer();
xVec3& zCamTransitionTarget();
void zCamSetYTracking(bool enable);
bool zCamIsChangingFocus();
F32 zCamFloorMountY();
void zCamUpdate(F32 dt);
void zCamPrepareRender();
void zCamBeginRender();
void zCamEndRender();
zCamPlayer* zCamGetDefault(); // UNUSED
xCam* zCamGetPrimary();
void zCamAdd(xCam& cam, bool force_cut);
void zCamRemove(xCam& cam, bool force_cut);
void zCamSetStartOrientation(U32 pointer_id);
xMat4x3& zCamGetMatrix();

inline void zCamTrackGround(bool track)
{
    static bool sTrackGround = track;
}

#endif
