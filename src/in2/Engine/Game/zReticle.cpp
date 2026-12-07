#include "xCommon.h"
#include "zReticle.h"

#include "iMath.h"
#include "xCam.h"
#include "xDynAsset.h"
#include "xFont.h"
#include "xFX.h"
#include "xFXHighDynamicRange.h"
#include "xIM.h"
#include "xMath.h"
#include "xRenderBuffer.h"
#include "xRenderState.h"
#include "xstransvc.h"
#include "xString.h"
#include "zBase.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zScene.h"
#include "zShrapnel.h"

#include <rwcore.h>

#define MAX_RETICLES 4

// zReticle::flags
#define k_ZRETICLE_ACTIVE 0x1
#define k_ZRETICLE_FADING_IN 0x2
#define k_ZRETICLE_FADING_OUT 0x4

struct zReticle
{
    S32 flags;
    F32 currAngle;
    F32 currFade;
    F32 currPulse;
    xVec3 pos;
    F32 radius;
    xColor color;
};

static xFuncPiece sFadeSize[2];
static xFuncPiece sDistSize;
static F32 sAlpha = 0.45f;
static F32 sFadeInSpeed = 6.0f;
static F32 sFadeOutSpeed = 6.0f;
static F32 sMinDist = 30.0f;
static F32 sPulseAmp = 0.1f;
static F32 sPulseSpeed = 8.0f;
static F32 sRotSpeed = -6.0f;
static F32 sSwirlMaxU = 0.89f;
static F32 sSwirlMinU = 0.11f;
static F32 sSwirlMaxV = 0.77f;
static F32 sSwirlMinV = 0.01f;
static U8 sSwirlRed = 0x43;
static U8 sSwirlGreen = 0xD8;
static U8 sSwirlBlue = 0xFF;
static U8 sSwirlRedLift1 = 0xB4;
static U8 sSwirlGreenLift1 = 0;
static U8 sSwirlBlueLift1 = 0x01;
static U8 sSwirlRedLift2 = 0xB4;
static U8 sSwirlGreenLift2 = 0;
static U8 sSwirlBlueLift2 = 0x01;
static U8 sSwirlRedIceBridge1 = 0x43;
static U8 sSwirlGreenIceBridge1 = 0xD8;
static U8 sSwirlBlueIceBridge1 = 0xFF;
static U8 sSwirlRedIceBridge2 = 0x43;
static U8 sSwirlGreenIceBridge2 = 0xD8;
static U8 sSwirlBlueIceBridge2 = 0xFF;
static U8 sSwirlRedSwitchLever1 = 0xB4;
static U8 sSwirlGreenSwitchLever1 = 0;
static U8 sSwirlBlueSwitchLever1 = 0x01;
static U8 sSwirlRedSwitchLever2 = 0x43;
static U8 sSwirlGreenSwitchLever2 = 0xD8;
static U8 sSwirlBlueSwitchLever2 = 0xFF;
static F32 sLetterMaxU = 0.83f;
static F32 sLetterMinU = 0.17f;
static F32 sLetterMaxV = 0.98f;
static F32 sLetterMinV = 0.78f;
static U8 sLetterRed = 0xB4;
static U8 sLetterGreen = 0xB4;
static U8 sLetterBlue = 0x01;
static F32 sXMult = 1.0f;
static F32 sZBias = 0.01f;
static zReticle reticle[MAX_RETICLES];
static S32 activeReticle = -1;
static S32 nextReticle;
static RwRaster* reticleRast;

void zReticle_Init()
{
    for (S32 i = 0; i < MAX_RETICLES; i++) {
        reticle[i].flags = 0;
        reticle[i].currAngle = 0.0f;
    }

    RwTexture* tex = (RwTexture*)xSTFindAsset(xStrHash("ui_in_reticle_logo"));
    if (tex)
        reticleRast = RwTextureGetRaster(tex);
    else
        reticleRast = NULL;

    sFadeSize[0].next = &sFadeSize[1];
    sFadeSize[1].next = NULL;
    xFuncPiece_EndPointsAndSlopes(&sFadeSize[0], 0.0f, 0.9f, 0.0f, 1.1f, 0.0f, 0.0f);
    xFuncPiece_EndPointsAndSlopes(&sFadeSize[1], 0.9f, 1.0f, 1.1f, 1.0f, 0.0f, 0.0f);

    sDistSize.next = NULL;
    xFuncPiece_EndPointsAndSlopes(&sDistSize, 0.0f, 1.0f, 0.0f, 1.0f, 5.0f, 0.0f);
}

F32 zReticle_RotateSwirl(F32 angle, F32 dt)
{
    F32 result = angle + dt * sRotSpeed;
    if (result > M_PI)
        result -= 2.0f * M_PI;
    if (result < -M_PI) {
        result += 2.0f * M_PI;
    }

    return result;
}

static void UpdateReticle(zReticle* ret, F32 dt)
{
    if (ret->flags & k_ZRETICLE_FADING_IN) {
        ret->currFade += sFadeInSpeed * dt;
        if (ret->currFade > 1.0f) {
            ret->currFade = 1.0f;
            ret->flags &= ~k_ZRETICLE_FADING_IN;
        }
    } else if (ret->flags & k_ZRETICLE_FADING_OUT) {
        ret->currFade -= sFadeOutSpeed * dt;
        if (ret->currFade < 0.0f) {
            ret->flags &= ~(k_ZRETICLE_ACTIVE | k_ZRETICLE_FADING_OUT);
        }
    } else {
        ret->currPulse += sPulseSpeed * dt;
        if (ret->currPulse > 2.0f * M_PI) ret->currPulse -= 2.0f * M_PI;
    }

    ret->currAngle = zReticle_RotateSwirl(ret->currAngle, dt);
}

void zReticle_Update(F32 dt)
{
    for (S32 i = 0; i < MAX_RETICLES; i++) {
        if (reticle[i].flags & k_ZRETICLE_ACTIVE) {
            UpdateReticle(&reticle[i], dt);
        }
    }
}

void zReticle_RenderSwirl(xMat4x3* mat, F32 angle, xColor color1, xColor color2)
{
    zRenderState(eRenderStateDefault);

    RwIm3DVertex* vert = gRenderArr.m_vertex;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, reticleRast);

    S32 currVert = 0, currIndx = 0;
    F32 x, y, ang, aspect = sXMult * ((sSwirlMaxU - sSwirlMinU) / (sSwirlMaxV - sSwirlMinV));

    ang = angle + M_PI / 4.0f;
    xColor& color = color1;

    for (S32 i = 0; i < 2; i++) {
        x = aspect * icos(ang);
        y = isin(ang);

        RwIm3DVertexSetPos(&vert[currVert], x, y, 0.0f);
        RwIm3DVertexSetRGBA(&vert[currVert], color.r, color.g, color.b, color.a);
        ang += M_PI / 2.0f;
        RwIm3DVertexSetU(&vert[currVert], sSwirlMaxU);
        RwIm3DVertexSetV(&vert[currVert], sSwirlMinV);
        currVert++;

        x = aspect * icos(ang);
        y = isin(ang);

        RwIm3DVertexSetPos(&vert[currVert], x, y, 0.0f);
        RwIm3DVertexSetRGBA(&vert[currVert], color.r, color.g, color.b, color.a);
        ang += M_PI / 2.0f;
        RwIm3DVertexSetU(&vert[currVert], sSwirlMinU);
        RwIm3DVertexSetV(&vert[currVert], sSwirlMinV);
        currVert++;

        x = aspect * icos(ang);
        y = isin(ang);

        RwIm3DVertexSetPos(&vert[currVert], x, y, 0.0f);
        RwIm3DVertexSetRGBA(&vert[currVert], color.r, color.g, color.b, color.a);
        ang += M_PI / 2.0f;
        RwIm3DVertexSetU(&vert[currVert], sSwirlMinU);
        RwIm3DVertexSetV(&vert[currVert], sSwirlMaxV);
        currVert++;

        x = aspect * icos(ang);
        y = isin(ang);

        RwIm3DVertexSetPos(&vert[currVert], x, y, 0.0f);
        RwIm3DVertexSetRGBA(&vert[currVert], color.r, color.g, color.b, color.a);
        RwIm3DVertexSetU(&vert[currVert], sSwirlMaxU);
        RwIm3DVertexSetV(&vert[currVert], sSwirlMaxV);
        currVert++;

        U16* indx = gRenderArr.m_index;

        indx[currIndx + 0] = 0;
        indx[currIndx + 1] = 1;
        indx[currIndx + 2] = 3;
        indx[currIndx + 3] = 2;
        currIndx += 4;

        xIMRenderIndexedLegacy(&vert[i * 4], 4, (RwMatrix*)mat, rwPRIMTYPETRISTRIP, &indx[i * 4], 4);

        ang = angle + M_PI / 4.0f + M_PI / 2.0f;
        color = color2;
    }
}

void zReticle_RenderLetter(xMat4x3* mat, xColor color)
{
    zRenderState(eRenderStateDefault);

    RwIm3DVertex* vert = gRenderArr.m_vertex;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, reticleRast);

    S32 currVert = 0;
    F32 x, y, ang, aspect = (sLetterMaxV - sLetterMinV) / (sLetterMaxU - sLetterMinU);

    ang = M_PI / 4.0f;

    x = aspect * icos(ang);
    y = isin(ang);

    RwIm3DVertexSetPos(&vert[currVert], x, y, 0.0f);
    RwIm3DVertexSetRGBA(&vert[currVert], color.r, color.g, color.b, color.a);
    ang += M_PI / 2.0f;
    RwIm3DVertexSetU(&vert[currVert], sLetterMinU);
    RwIm3DVertexSetV(&vert[currVert], sLetterMinV);
    currVert++;

    x = aspect * icos(ang);
    y = isin(ang);

    RwIm3DVertexSetPos(&vert[currVert], x, y, 0.0f);
    RwIm3DVertexSetRGBA(&vert[currVert], color.r, color.g, color.b, color.a);
    ang += M_PI / 2.0f;
    RwIm3DVertexSetU(&vert[currVert], sLetterMinU);
    RwIm3DVertexSetV(&vert[currVert], sLetterMaxV);
    currVert++;

    x = aspect * icos(ang);
    y = isin(ang);

    RwIm3DVertexSetPos(&vert[currVert], x, y, 0.0f);
    RwIm3DVertexSetRGBA(&vert[currVert], color.r, color.g, color.b, color.a);
    ang += M_PI / 2.0f;
    RwIm3DVertexSetU(&vert[currVert], sLetterMaxU);
    RwIm3DVertexSetV(&vert[currVert], sLetterMaxV);
    currVert++;

    x = aspect * icos(ang);
    y = isin(ang);

    RwIm3DVertexSetPos(&vert[currVert], x, y, 0.0f);
    RwIm3DVertexSetRGBA(&vert[currVert], color.r, color.g, color.b, color.a);
    RwIm3DVertexSetU(&vert[currVert], sLetterMaxU);
    RwIm3DVertexSetV(&vert[currVert], sLetterMinV);
    currVert++;

    U16* indx = gRenderArr.m_index;
    S32 currIndx = 0;

    indx[currIndx + 0] = 0;
    indx[currIndx + 1] = 1;
    indx[currIndx + 2] = 3;
    indx[currIndx + 3] = 2;
    currIndx += 4;

    xIMRenderIndexedLegacy(vert, currVert, (RwMatrix*)mat, rwPRIMTYPETRISTRIP, indx, currIndx);
}

static void RenderReticle(zReticle* ret)
{
    xMat4x3* cam = &globals.cam->mat;

    xVec3 disp;
    xVec3Sub(&disp, &cam->pos, &ret->pos);

    F32 dist = xVec3Length(&disp);
    if (dist < EPSILON) {
        xVec3Inv(&disp, &cam->at);
    } else {
        xVec3SMulBy(&disp, 1.0f / dist);
    }

    xVec3 adjPos;
    xVec3Copy(&adjPos, &ret->pos);
    adjPos.AddScale(disp, ret->radius);

    xVec3Sub(&disp, &cam->pos, &adjPos);

    F32 atDist = -xVec3Dot(&disp, &cam->at);
    if (atDist < 0.0f) {
        return;
    }

    dist = xVec3Length(&disp);
    if (dist < EPSILON) {
        xVec3Inv(&disp, &cam->at);
    } else {
        xVec3SMulBy(&disp, 1.0f / dist);
    }

    xMat4x3 objToWorld;
    xVec3Copy(&objToWorld.at, &disp);
    xVec3Cross(&objToWorld.right, &cam->up, &objToWorld.at);
    xVec3Normalize(&objToWorld.right, &objToWorld.right);
    xVec3Cross(&objToWorld.up, &objToWorld.at, &objToWorld.right);

    F32 scale = ret->radius;
    if (atDist < sMinDist) {
        scale *= xFuncPiece_Eval(&sDistSize, atDist / sMinDist);
    }

    if (ret->flags & (k_ZRETICLE_FADING_IN | k_ZRETICLE_FADING_OUT)) {
        scale *= xFuncPiece_Eval(sFadeSize, ret->currFade);
    }

    scale *= 1.0f + sPulseAmp * isin(ret->currPulse);

    xMat3x3SMul(&objToWorld, &objToWorld, scale);
    xVec3Copy(&objToWorld.pos, &adjPos);

    ret->color.a = 255.0f * sAlpha;

    xRenderStateSetAlphaDiscard(2);
    zReticle_RenderSwirl(&objToWorld, ret->currAngle, ret->color, ret->color);
    xRenderStateResetAlphaDiscard();
}

void zReticle_Render()
{
    for (S32 i = 0; i < MAX_RETICLES; i++) {
        if (reticle[i].flags & k_ZRETICLE_ACTIVE) {
            RenderReticle(&reticle[i]);
        }
    }

    bool wasBright = xFXHighDynamicRangeIsBright();
    xFXHighDynamicRangeBrighten(true);
    xFXHighDynamicRangeSetGlowClamp(2);

    zIcon_Render();

    xFXHighDynamicRangeBrighten(wasBright);
    xFXHighDynamicRangeResetGlowClamp();
}

void zReticle_NewActive(const xVec3* pos, F32 radius, xColor* color)
{
    if (activeReticle >= 0) {
        zReticle_ActiveOff();
    }

    activeReticle = nextReticle;
    nextReticle = (nextReticle + 1) % MAX_RETICLES;

    reticle[activeReticle].flags &= ~k_ZRETICLE_FADING_OUT;
    reticle[activeReticle].flags |= k_ZRETICLE_ACTIVE | k_ZRETICLE_FADING_IN;
    reticle[activeReticle].currFade = 0.0f;
    reticle[activeReticle].currPulse = 0.0f;
    xVec3Copy(&reticle[activeReticle].pos, pos);
    reticle[activeReticle].radius = radius;

    if (color) {
        reticle[activeReticle].color.r = color->r;
        reticle[activeReticle].color.g = color->g;
        reticle[activeReticle].color.b = color->b;
    } else {
        reticle[activeReticle].color.r = sSwirlRed;
        reticle[activeReticle].color.g = sSwirlGreen;
        reticle[activeReticle].color.b = sSwirlBlue;
    }
}

void zReticle_ActiveOff()
{
    if (activeReticle >= 0) {
        reticle[activeReticle].flags &= ~k_ZRETICLE_FADING_IN;
        reticle[activeReticle].flags |= k_ZRETICLE_FADING_OUT;
        activeReticle = -1;
    }
}

void zReticle_MoveActive(const xVec3* pos, F32 radius)
{
    if (activeReticle < 0) {
        zReticle_NewActive(pos, radius, NULL);
    } else {
        xVec3Copy(&reticle[activeReticle].pos, pos);
        reticle[activeReticle].radius = radius;
    }
}

static F32 sAlphaUpRate = 1.0f;
static F32 sAlphaDownRate = 2.0f;
static F32 sMinDrawDist2 = 1.0f;
static F32 sMaxDrawAlpha = 0.75f;
static F32 sIconAngle;

void zIcon_Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    zIcon_Init((zIcon*)&data, (zIconAsset*)&asset);
}

void zIcon_Init(zIcon* icon, zIconAsset* asset)
{
    xBaseInit(icon, asset);

    icon->iconAsset = asset;
    icon->eventFunc = zIcon_EventCB;

    if (icon->linkCount)
        icon->link = (xLinkAsset*)(asset + 1);
    else
        icon->link = NULL;

    icon->runFlags = asset->flags;

    F32 yaw = DEG2RAD(asset->yaw), pitch = DEG2RAD(asset->pitch), roll = DEG2RAD(asset->roll);

    xMat3x3Euler(&icon->mat, yaw, pitch, roll);
    xVec3Copy(&icon->mat.pos, &asset->position);
}

void zIcon_Reset()
{
    zScene* zsc = globals.sceneCur;
    S32 count = zsc->baseCount[eBaseTypeIcon];
    zIcon* iconList = (zIcon*)zsc->baseList[eBaseTypeIcon];

    for (S32 i = 0; i < count; i++) {
        iconList[i].runFlags = iconList[i].iconAsset->flags;
    }
}

void zIcon_Update(F32 dt)
{
    sIconAngle = zReticle_RotateSwirl(sIconAngle, dt);

    zScene* zsc = globals.sceneCur;
    S32 count = zsc->baseCount[eBaseTypeIcon];
    zIcon* iconList = (zIcon*)zsc->baseList[eBaseTypeIcon];

    for (S32 i = 0; i < count; i++) {
        zIcon* icon = &iconList[i];
        zIconAsset* asset = icon->iconAsset;
        icon->currAlpha = zIcon_GetNewAlpha(icon->currAlpha, dt, icon->mat.pos, icon->runFlags & k_ZICON_ON, asset->radius);
    }
}

F32 zIcon_GetNewAlpha(F32 currAlpha, F32 dt, const xVec3& pos, bool active, F32 radius)
{
    F32 newAlpha = 0.0f;

    if (active) {
        xVec3 disp;
        xVec3Sub(&disp, &globals.cam->mat.pos, &pos);
        F32 len2 = xVec3Length2(&disp);
        if (len2 < sMinDrawDist2) {
            newAlpha = sMaxDrawAlpha;
        } else {
            F32 radius2 = radius * radius;
            newAlpha = sMaxDrawAlpha * (len2 - radius2) / (sMinDrawDist2 - radius2);
        }
    }

    F32 alphaDiff = newAlpha - currAlpha;
    F32 maxUp = sAlphaUpRate * dt;
    F32 maxDown = -sAlphaDownRate * dt;
    if (alphaDiff > maxUp) {
        alphaDiff = maxUp;
    } else if (alphaDiff < maxDown) {
        alphaDiff = maxDown;
    }

    currAlpha += alphaDiff;
    if (currAlpha < 0.0f) {
        currAlpha = 0.0f;
    }
    else if (currAlpha > 1.0f) {
        currAlpha = 1.0f;
    }

    return currAlpha;
}

void zIcon_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zIcon* icon = (zIcon*)to;
    zIconAsset* asset = icon->iconAsset;

    switch (toEvent) {
    case eEventOn:
        icon->runFlags |= k_ZICON_ON;
        break;
    case eEventOff:
        icon->runFlags &= ~k_ZICON_ON;
        break;
    }
}

void zIcon_Render()
{
    zScene* zsc = globals.sceneCur;
    S32 count = zsc->baseCount[eBaseTypeIcon];
    zIcon* iconList = (zIcon*)zsc->baseList[eBaseTypeIcon];

    for (S32 i = 0; i < count; i++) {
        zIcon* icon = &iconList[i];
        zIcon_Render(icon->mat, icon->currAlpha);
    }
}

void zIcon_Render(const xMat4x3& mat, F32 alpha, zInteractionType type)
{
    xColor color1, color2;

    switch (type) {
    case eInteractionTypeLift:
    default:
        color1.r = sSwirlRedLift1;
        color1.g = sSwirlGreenLift1;
        color1.b = sSwirlBlueLift1;
        color2.r = sSwirlRedLift2;
        color2.g = sSwirlGreenLift2;
        color2.b = sSwirlBlueLift2;
        break;
    case eInteractionTypeIceBridge:
        color1.r = sSwirlRedIceBridge1;
        color1.g = sSwirlGreenIceBridge1;
        color1.b = sSwirlBlueIceBridge1;
        color2.r = sSwirlRedIceBridge2;
        color2.g = sSwirlGreenIceBridge2;
        color2.b = sSwirlBlueIceBridge2;
        break;
    case eInteractionTypeSwitchLever:
        color1.r = sSwirlRedSwitchLever1;
        color1.g = sSwirlGreenSwitchLever1;
        color1.b = sSwirlBlueSwitchLever1;
        color2.r = sSwirlRedSwitchLever2;
        color2.g = sSwirlGreenSwitchLever2;
        color2.b = sSwirlBlueSwitchLever2;
        break;
    }

    color1.a = 255.0f * alpha;
    color2.a = 255.0f * alpha;
    zIcon_Render(mat, color1, color2);
}

void zIcon_Render(const xMat4x3& mat, F32 alpha)
{
    if (alpha > EPSILON) {
        xColor color;
        color.r = sSwirlRed;
        color.g = sSwirlGreen;
        color.b = sSwirlBlue;
        color.a = 255.0f * alpha;
        zIcon_Render(mat, color, color);
    }
}

void zIcon_Render(const xMat4x3& mat, xColor& color1, xColor& color2)
{
    xMat4x3 tempMat = mat;
    zReticle_RenderSwirl(&tempMat, sIconAngle, color1, color2);
    tempMat.pos.AddScale(tempMat.at, sZBias);

    xColor color;
    color.r = sLetterRed;
    color.g = sLetterGreen;
    color.b = sLetterBlue;
    color.a = color1.a;
    zReticle_RenderLetter(&tempMat, color);
}
