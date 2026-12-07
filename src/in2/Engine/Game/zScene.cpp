#include "xCommon.h"
#include "zScene.h"

#include "i2dQuadBuffer.h"
#include "iCamera.h"
#include "iFMV.h"
#include "iModel.h"
#include "iScrFx.h"
#include "iTRC.h"
#include "iWater.h"
#include "xCamTransition.h"
#include "xCM.h"
#include "xCounter.h"
#include "xDebug.h"
#include "xDebugGraph.h"
#include "xEntBoulder.h"
#include "xFFX.h"
#include "xFog.h"
#include "xFunctionGenerator.h"
#include "xFXHighDynamicRange.h"
#include "xGlobals.h"
#include "xGroup.h"
#include "xHudFontMeter.h"
#include "xHudImage.h"
#include "xHudModel.h"
#include "xHudText.h"
#include "xHudUnitMeter.h"
#include "xLight.h"
#include "xLightEffect.h"
#include "xMarkerAsset.h"
#include "xMemMgr.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xModelWarp.h"
#include "xNavigationMeshAsset.h"
#include "xOutputMgr.h"
#include "xParEmitter.h"
#include "xParSys.h"
#include "xPartition.h"
#include "xpkrsvc.h"
#include "xRenderState.h"
#include "xRumbleEmitter.h"
#include "xRumbleManager.h"
#include "xScreenFade.h"
#include "xScreenWarp.h"
#include "xScrFx.h"
#include "xScrPulseGlare.h"
#include "xserializer.h"
#include "xShadow.h"
#include "xSoundFX.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "xString.h"
#include "xSurface.h"
#include "xTextAsset.h"
#include "xTimer.h"
#include "xTRC.h"
#include "zActionLine.h"
#include "zAnimCache.h"
#include "zAnimCustom.h"
#include "zAnimList.h"
#include "zBulletMarkAsset.h"
#include "zBulletTime.h"
#include "zBulletTimeAsset.h"
#include "zCam.h"
#include "zCameraCurve.h"
#include "zCameraFly.h"
#include "zCameraRBand.h"
#include "zCameraTweak.h"
#include "zCamMarker.h"
#include "zCamPreset.h"
#include "zCheat.h"
#include "zCheckpoint.h"
#include "zCineFX.h"
#include "zCollGeom.h"
#include "zCombat.h"
#include "zCombatSystem.h"
#include "zCombo.h"
#include "zCommonPlayer.h"
#include "zConditional.h"
#include "zConfiguration.h"
#include "zConversation.h"
#include "zCutsceneMgr.h"
#include "zDestructible.h"
#include "zDispatcher.h"
#include "zDust.h"
#include "zEGenerator.h"
#include "zEnt.h"
#include "zEntButton.h"
#include "zEntSimpleObj.h"
#include "zEntTrigger.h"
#include "zEnv.h"
#include "zEvent.h"
#include "zFlameEmitter.h"
#include "zFlameThrower.h"
#include "zForceFieldEffect.h"
#include "zFreezableObject.h"
#include "zFrostEffect.h"
#include "zFrozoneBlast.h"
#include "zFrozoneIce.h"
#include "zFX.h"
#include "zFXBossBrain.h"
#include "zFXFreezeNPC.h"
#include "zFXFrozoneSkis.h"
#include "zFXLightDust.h"
#include "zFXRibbonPool.h"
#include "zGame.h"
#include "zGameExtras.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zGoo.h"
#include "zGrapple.h"
#include "zGrass.h"
#include "zGrid.h"
#include "zHangable.h"
#include "zHashes.h"
#include "zHud.h"
#include "zIncrediSlam.h"
#include "zInteraction.h"
#include "zJSPExtraData.h"
#include "zLaserBeam.h"
#include "zLayerType.h"
#include "zLightning.h"
#include "zLOD.h"
#include "zMain.h"
#include "zMovePoint.h"
#include "zMusic.h"
#include "zNavigationMesh.h"
#include "zNPCAsset.h"
#include "zNPCCombat.h"
#include "zNPCCommonBehavior.h"
#include "zNPCCoverPoint.h"
#include "zNPCCustomAV.h"
#include "zNPCDodgeList.h"
#include "zNPCGroup.h"
#include "zNPCMgr.h"
#include "zNPCProjectileExplodingGrub.h"
#include "zNPCProjectileGrub.h"
#include "zNPCProjectileMetalSheet.h"
#include "zNPCProjectileTrackingGrub.h"
#include "zOneLinerSystem.h"
#include "zParCmd.h"
#include "zParticleCustom.h"
#include "zParticleFXCommon.h"
#include "zParticleGenerator.h"
#include "zPendulum.h"
#include "zPickup.h"
#include "zPlatform.h"
#include "zPlayer.h"
#include "zPlayerBase.h"
#include "zPortal.h"
#include "zProgressScript.h"
#include "zReactiveAnimation.h"
#include "zReference.h"
#include "zRenderState.h"
#include "zReticle.h"
#include "zRubbleGenerator.h"
#include "zScreenWarp.h"
#include "zScript.h"
#include "zShrapnel.h"
#include "zShrapnelEmitter.h"
#include "zSmashRing.h"
#include "zSmoke.h"
#include "zSparkEmitter.h"
#include "zSplash.h"
#include "zSpotlight.h"
#include "zSurface.h"
#include "zSymbol.h"
#include "zTalkBox.h"
#include "zTaskBox.h"
#include "zTextBox.h"
#include "zThrowableSystem.h"
#include "zTimeHandler.h"
#include "zTransient.h"
#include "zTransientModel.h"
#include "zUberLaser.h"
#include "zUI.h"
#include "zUIBox.h"
#include "zUIController.h"
#include "zUICustomGenericHUD.h"
#include "zUICustomHUD.h"
#include "zUICustomOptionsManager.h"
#include "zUIImage.h"
#include "zUIIncredibles.h"
#include "zUIMgr.h"
#include "zUIModel.h"
#include "zUIText.h"
#include "zUIUserString.h"
#include "zVent.h"
#include "zVentType.h"
#include "zVolume.h"
#include "zWater.h"
#include "zWaterhose.h"
#include "zZipLine.h"
#include "xLightVolume.h"
#include "xOneLiner.h"

#include "decomp.h"

#include <cstring>

#define ZSCENE_PRINT

static S32 bytesNeeded;
static S32 availOnDisk;
static S32 neededFiles;
static U32 enableScreenAdj;
static F32 offsetx;
static F32 offsety;
static F32 oldOffsetx;
static F32 oldOffsety;
static F32 menuOldOffsetx;
static F32 menuOldOffsety;
static S32 sMemDepthSceneStart = -1;
static S32 sMemDepthJustHIPStart = -1;

static inline void IncrementTweakReloadIndex()
{
}

static bool sLoadingPackFile;

bool zSceneIsLoadingPackFile()
{
    return sLoadingPackFile;
}

inline void add_scene_tweaks()
{
}
inline void model_poly_count_helper() {}

struct zSceneObjectInstanceDesc
{
    char* name;
    S32 baseType;
    U32 assetType;
    U32 sizeRuntime;
    U32 (*func)(zScene*, zSceneObjectInstanceDesc*, U32);
    void (*objectInitFunc)(void*, void*);
    U32 (*querySubObjects)(void*);
};

static U32 zSceneInitFunc_DefaultEnt(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Default(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_MovePoint(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Player(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Camera(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Surface(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Volume(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_LobMaster(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Dispatcher(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);

static zSceneObjectInstanceDesc sInitTable[] =
{
    { "Trig", eBaseTypeTrigger, 'TRIG', sizeof(zEntTrigger), zSceneInitFunc_DefaultEnt, zEntTriggerInit, NULL },
    { "Move Point", eBaseTypeMovePoint, 'MVPT', sizeof(zMovePoint), zSceneInitFunc_MovePoint, NULL, NULL },
    { "ParticleSystem", eBaseTypeParticleSystem, 'PARS', sizeof(xParSys), zSceneInitFunc_Default, xParSysInit, NULL },
    { "ParticleEmitter", eBaseTypeParticleEmitter, 'PARE', sizeof(xParEmitter), zSceneInitFunc_Default, xParEmitterInit, NULL },
    { "Simple", eBaseTypeStatic, 'SIMP', sizeof(zEntSimpleObj), zSceneInitFunc_DefaultEnt, zEntSimpleObj_Init, NULL },
    { "Track", eBaseTypeTrackPhysics, 'TRCK', sizeof(zEntSimpleObj), zSceneInitFunc_DefaultEnt, zEntTrackPhysics_Init, NULL },
    { "Platform", eBaseTypePlatform, 'PLAT', sizeof(zPlatform), zSceneInitFunc_DefaultEnt, zPlatform_Init, NULL },
    { "Pendulum", eBaseTypePendulum, 'PEND', sizeof(zPendulum), zSceneInitFunc_DefaultEnt, zPendulum_Init, NULL },
    { "Boulder", eBaseTypeBoulder, 'BOUL', sizeof(xEntBoulder), zSceneInitFunc_DefaultEnt, xEntBoulder_Init, NULL },
    { "Button", eBaseTypeButton, 'BUTN', sizeof(zEntButton), zSceneInitFunc_DefaultEnt, zEntButton_Init, NULL },
    { "EGenerator", eBaseTypeEGenerator, 'EGEN', sizeof(zEGenerator), zSceneInitFunc_DefaultEnt, zEGenerator_Init, NULL },
    { "Player", eBaseTypePlayer, 'PLYR', sizeof(zEnt), zSceneInitFunc_Player, NULL, NULL },
    { "Timer", eBaseTypeTimer, 'TIMR', sizeof(xTimer), zSceneInitFunc_Default, xTimerInit, NULL },
    { "Counter", eBaseTypeCounter, 'CNTR', sizeof(xCounter), zSceneInitFunc_Default, xCounterInit, NULL },
    { "SoundFX", eBaseTypeSoundFX, 'SDFX', sizeof(xSoundFX), zSceneInitFunc_Default, xSoundFXInit, NULL },
    { "Group", eBaseTypeGroup, 'GRUP', sizeof(xGroup), zSceneInitFunc_Default, xGroupInit, NULL },
    { "Portal", eBaseTypePortal, 'PORT', sizeof(zPortal), zSceneInitFunc_Default, zPortalInit, NULL },
    { "Camera", eBaseTypeCamera, 'CAM ', sizeof(zCamMarker), zSceneInitFunc_Camera, NULL, NULL },
    { "Camera Curve", eBaseTypeCameraCurve, 'CCRV', sizeof(zCameraCurve), zSceneInitFunc_Default, zCameraCurve_Init, NULL },
    { "NavigationMesh", eBaseTypeNavigationMesh, 'NGMS', sizeof(zNavigationMesh), zSceneInitFunc_Default, zNavigationMesh_Init, NULL },
    { "Surface", eBaseTypeSurface, 'SURF', sizeof(xSurface), zSceneInitFunc_Surface, NULL, NULL },
    { "Volume", eBaseTypeVolume, 'VOLU', sizeof(zVolume), zSceneInitFunc_Volume, NULL, NULL },
    { "Conditional", eBaseTypeCond, 'COND', sizeof(zConditional), zSceneInitFunc_Default, zConditionalInit, NULL },
    { "Lob Master", eBaseTypeLobMaster, 'LOBM', 0, zSceneInitFunc_LobMaster, NULL, NULL },
    { "Env", eBaseTypeEnv, 'ENV ', sizeof(zEnv), zSceneInitFunc_Default, zEnvInit, NULL },
    { "Dispatcher", eBaseTypeDispatcher, 'DPAT', 0, zSceneInitFunc_Dispatcher, NULL, NULL },
    { "Fog", eBaseTypeFog, 'FOG ', sizeof(xFog), zSceneInitFunc_Default, xFogInit, NULL },
    { "CutSceneMgr", eBaseTypeCutsceneMgr, 'CSNM', sizeof(zCutsceneMgr), zSceneInitFunc_Default, zCutsceneMgrInit, NULL },
    { "Script", eBaseTypeScript, 'SCRP', sizeof(zScript), zSceneInitFunc_Default, zScriptInit, NULL },
    { "Zip Line", eBaseTypeZipLine, 'ZLIN', sizeof(zZipLine), zSceneInitFunc_Default, zZipLineInit, NULL },
    { "Progress Script", eBaseTypeProgressScript, 'PGRS', sizeof(zProgressScript), zSceneInitFunc_Default, zProgressScript_Init, NULL },
    { NULL }
};

struct dynamic_type_data
{
    const char* name;
    S32 type;
    U32 size;
    bool is_ent;
    void (*load)(xBase&, xDynAsset&, size_t);
};

static const dynamic_type_data dynamic_types[] =
{
    { "hud:model", eBaseTypeHUD_model, sizeof(xhud::model_widget::widget_chunk), false, xhud::model_widget::load },
    { "hud:meter:font", eBaseTypeHUD_font_meter, sizeof(xhud::font_meter_widget::widget_chunk), false, xhud::font_meter_widget::load },
    { "hud:meter:unit", eBaseTypeHUD_unit_meter, sizeof(xhud::unit_meter_widget::widget_chunk), false, xhud::unit_meter_widget::load },
    { "hud:text", eBaseTypeHUD_text, sizeof(xhud::text_widget::widget_chunk), false, xhud::text_widget::load },
    { "hud:image", eBaseTypeHUD_image, sizeof(xhud::image_widget::widget_chunk), false, xhud::image_widget::load },
    { "game_object:text_box", eBaseTypeTextBox, sizeof(ztextbox), false, ztextbox::load },
    { "game_object:talk_box", eBaseTypeTalkBox, sizeof(ztalkbox), false, ztalkbox::load },
    { "game_object:task_box", eBaseTypeTaskBox, sizeof(ztaskbox), false, ztaskbox::load },
    { "game_object:BoulderGenerator", eBaseTypeBoulderGenerator, sizeof(xBoulderGenerator), false, xBoulderGenerator_Init },
    { "game_object:Flythrough", eBaseTypeCameraFly, sizeof(zCameraFly), false, zCameraFly_Init },
    { "game_object:Camera_Tweak", eBaseTypeCameraTweak, sizeof(zCameraTweak), false, zCameraTweak_Init },
    { "effect:Rumble", eBaseTypeRumbleEffect, sizeof(xRumble::effect), false, xRumble::effect::Init },
    { "effect:Rumble Spherical Emitter", eBaseTypeRumbleSphericalEmitter, sizeof(xRumble::sphericalEmitter), false, xRumble::sphericalEmitter::Init },
    { "effect:Rumble Box Emitter", eBaseTypeRumbleBoxEmitter, sizeof(xRumble::boxEmitter), false, xRumble::boxEmitter::Init },
    { "ui:text", eBaseTypeUIText, sizeof(zUIText), false, zUIText_Init },
    { "ui:image", eBaseTypeUIImage, sizeof(zUIImage), false, zUIImage_Init },
    { "ui:model", eBaseTypeUIModel, sizeof(zUIModel), false, zUIModel_Init },
    { "ui:box", eBaseTypeUIBox, sizeof(zUIBox), false, zUIBox_Init },
    { "ui:text:user string", eBaseTypeUIUserString, sizeof(zUIUserString), false, zUIUserString_Init },
    { "ui:controller", eBaseTypeUIController, sizeof(zUIController), false, zUIController_Init },
    { "effect:ScreenFade", eBaseTypeScreenFade, sizeof(xScreenFade), false, xScreenFade::load },
    { "game_object:flame_emitter", eBaseTypeFlameEmitter, sizeof(zFlameEmitter), false, zFlameEmitter::load },
    { "effect:smoke_emitter", eBaseTypeSmokeEmitter, sizeof(zSmokeEmitter), false, zSmokeEmitter::load },
    { "JSP Extra Data", eBaseTypeJSPExtraData, sizeof(zJSPExtraData), false, zJSPExtraData::Load },
    { "effect:water_body", eBaseTypeWaterBody, sizeof(zWaterBody), false, zWaterBody::load },
    { "effect:Lightning", eBaseTypeLightning, sizeof(zLightningWidget), false, zLightningWidget::Init },
    { "effect:spotlight", eBaseTypeSpotlight, sizeof(zSpotlight), false, zSpotlight::load },
    { "effect:light", eBaseTypeLight, sizeof(xLight), false, xLightInit },
    { "effect:Light Effect Flicker", eBaseTypeLightEffectFlicker, sizeof(xLightEffectFlicker), false, xLightEffectFlicker::Init },
    { "effect:Light Effect Strobe", eBaseTypeLightEffectStrobe, sizeof(xLightEffectStrobe), false, xLightEffectStrobe::Init },
    { "camera:transition_time", eBaseTypeCamTransitionTime, sizeof(xCamTransition), false, xCamTransition::Init },
    { "camera:transition_path", eBaseTypeCamTransitionPath, sizeof(xCamTransition), false, xCamTransition::Init },
    { "camera:binary_poi", eBaseTypeCamBinaryPOI, sizeof(zCamBinaryPOI), false, zCamBinaryPOI::Init },
    { "effect:spark_emitter", eBaseTypeSparkEmitter, sizeof(zSparkEmitter), false, zSparkEmitter::Load },
    { "game_object:Grapple", eBaseTypeGrapple, sizeof(zGrapple), false, zGrapple_Init },
    { "game_object:Hangable", eBaseTypeHangableObj, sizeof(zHangable), false, zHangable_Init },
    { "interaction:Lift", eBaseTypeLift, sizeof(zLift), false, zLift::Init },
    { "interaction:Ice Bridge", eBaseTypeIceBridge, sizeof(zIceBridge), false, zIceBridge::Init },
    { "interaction:SwitchLever", eBaseTypeSwitchLever, sizeof(zSwitchLever), false, zSwitchLever::Init },
    { "Incredibles:Icon", eBaseTypeIcon, sizeof(zIcon), false, zIcon_Init },
    { "npc:group", eBaseTypeNPCGroup, sizeof(zNPC::group), false, zNPC::group::init },
    { "effect:Waterhose", eBaseTypeWaterhose, sizeof(zWaterhoseWidget), false, zWaterhoseWidget::Init },
    { "effect:Flamethrower", eBaseTypeFlamethrower, sizeof(zFlameThrowerWidget), false, zFlameThrowerWidget::Init },
    { "effect:uber_laser", eBaseTypeUberLaser, sizeof(zUberLaser), false, zUberLaser::load },
    { "effect:Screen Warp", eBaseTypeScreenWarp, sizeof(zScreenWarp), false, zScreenWarp::Init },
    { "game_object:laser_beam", eBaseTypeLaserBeam, sizeof(zLaserBeam), false, zLaserBeam::load },
    { "game_object:camera_param_asset", eBaseTypeStaticCameraAsset, sizeof(zStaticCameraObject), false, zStaticCameraAsset_Init },
    { "game_object:rband_camera_asset", eBaseTypeCameraRBandAsset, sizeof(zCameraRBandObject), false, zCameraRBandAsset_Init },
    { "game_object:bullet_mark", eBaseTypeBulletMarkAsset, sizeof(zBulletMarkAsset), false, zBulletMarkAsset_Init },
    { "game_object:bullet_time", eBaseTypeBulletTimeAsset, sizeof(zBulletTimeAsset), false, zBulletTimeAsset_Init },
    { "game_object:IN_Pickup", eBaseTypeInPickup, sizeof(zPickup), false, zPickup::InitDynamic },
    { "game_object:RubbleGenerator", eBaseTypeRubbleGenerator, sizeof(zRubbleGenerator), false, zRubbleGenerator::InitDynamic },
    { "game_object:FreezableObject", eBaseTypeFreezableObject, sizeof(zFreezableObject), true, zFreezableObject::InitDynamic },
    { "effect:grass", eBaseTypeGrass, sizeof(zGrass::base_widget), false, zGrass::load },
    { "effect:Boss Brain", eBaseTypeBossBrain, sizeof(zFXBossBrain), false, zFXBossBrain::Init },
    { "camera:preset", eBaseTypeCamPreset, sizeof(zCamPreset), false, zCamPreset::load },
    { "game_object:VentType", eBaseTypeVentType, sizeof(zVentType), false, zVentType::load },
    { "game_object:Vent", eBaseTypeVent, sizeof(zVent), false, zVent::load },
    { "Interest_Pointer", eBaseTypeInterestPointer, sizeof(zNPC::zNPCInterestPointer), false, zNPC::zNPCInterestPointer::Init },
    { "logic:Function Generator", eBaseTypeFunctionGenerator, sizeof(xFunctionGenerator), false, xFunctionGenerator_Init },
    { "npc:NPC_Custom_AV", eBaseTypeNPCCustomAV, sizeof(zNPCCustomAV), false, zNPCCustomAV::Init },
    { "npc:CoverPoint", eBaseTypeNPCCoverPoint, sizeof(zNPCCoverPoint), false, zNPCCoverPoint::Init },
    { "audio:conversation", eBaseTypeConversation, sizeof(zConversation), false, zConversation::Init },
    { "Checkpoint", eBaseTypeCheckpoint, sizeof(zCheckpoint), false, zCheckpoint::Init },
    { "logic:reference", eBaseTypeReference, sizeof(zReference), false, zReferenceInit },
};

static U32 count_dynamic_types(const char* name)
{
    U32 type = xStrHash(name);
    S32 dyn_size = xSTAssetCountByType('DYNA');
    U32 total = 0;

    for (S32 i = 0; i < dyn_size; i++) {
        U32 asset_size;
        const xDynAsset* a = (const xDynAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (a && a->type == type)
            total++;
    }

    return total;
}

static void add_dynamic_types(zScene& s)
{
    for (size_t i = 0; i < ARRAY_LENGTH(dynamic_types); i++) {
        const dynamic_type_data& d = dynamic_types[i];

        S32 count = count_dynamic_types(d.name);
        s.baseCount[d.type] = count;

        if (d.size) {
            s.num_base += count;
        }
    }
}

static U32 init_dynamic_type(zScene& s, U32 index, const dynamic_type_data& d)
{
    s.baseList[d.type] = NULL;
    S32 count = s.baseCount[d.type];
    if (count == 0)
        return index;

    if (d.size) {
        s.baseList[d.type] = (xBase*)xMEMALLOC(count * d.size, 0);
    }

    U32 type = xStrHash(d.name);
    S32 dyn_size = xSTAssetCountByType('DYNA'), i = 0, cnt = 0;

    for (; i < dyn_size; i++) {
        U32 asset_size;
        xDynAsset* a = (xDynAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (!a) {
            continue;
        }

        if (a->type != type) {
            continue;
        }

        a->baseType = d.type;

        xBase* b = NULL;
        if (d.size) {
            b = (xBase*)((U8*)s.baseList[d.type] + cnt * d.size);
            zSceneSet(b, index);
        }

        if (d.load) {
            d.load(*b, *a, asset_size);
        }

        if (d.size) {
            if (d.is_ent) {
                xSceneAddEnt(&s, (xEnt*)s.base[index]);
            }

            zSceneObjHashtableAdd(b->id, b);

            index++;
            cnt++;
        }
    }

    return index;
}

static U32 init_dynamic_types(zScene& s, U32 index)
{
    for (size_t i = 0; i < ARRAY_LENGTH(dynamic_types); i++) {
        const dynamic_type_data& d = dynamic_types[i];
        if (d.load) {
            index = init_dynamic_type(s, index, d);
        }
    }

    return index;
}

static U32 zSceneInitFunc_DefaultEnt(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    U8* block = NULL;
    S32 count = 0;
    U32 assetSize = 0, offset;
    xBase* b = NULL;

    offset = desc->sizeRuntime;
    count = s->baseCount[desc->baseType];
    if (count) {
        block = (U8*)xMEMALLOC(count * offset, 0);

        s->baseList[desc->baseType] = (xBase*)block;
    }

    for (S32 i = 0; i < count; i++) {
        void* asset = xSTFindAssetByType(desc->assetType, i, &assetSize);
        if (!asset) {
        }

        b = (xBase*)(block + i * offset);

        zSceneSet(b, base_idx);

        if (desc->objectInitFunc) {
            desc->objectInitFunc(b, asset);
        }

        xSceneAddEnt(s, (xEnt*)s->base[base_idx]);

        zSceneObjHashtableAdd(b->id, b);

        base_idx++;
    }

    return base_idx;
}

static U32 zSceneInitFunc_Default(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    U8* block = NULL;
    S32 count = 0;
    U32 assetSize = 0, offset;
    xBase* b = NULL;

    offset = desc->sizeRuntime;
    count = s->baseCount[desc->baseType];
    if (count) {
        block = (U8*)xMEMALLOC(count * offset, 0);

        s->baseList[desc->baseType] = (xBase*)block;
    }

    for (S32 i = 0; i < count; i++) {
        void* asset = xSTFindAssetByType(desc->assetType, i, &assetSize);
        if (!asset) {
        }

        b = (xBase*)(block + i * offset);
        zSceneSet(b, base_idx);

        if (desc->objectInitFunc) {
            desc->objectInitFunc(b, asset);
        }

        zSceneObjHashtableAdd(b->id, b);

        base_idx++;
    }

    return base_idx;
}

static U32 zSceneInitFunc_MovePoint(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;
    U32 assetSize = 0;

    count = s->baseCount[desc->baseType];

    zMovePoint* movpBlock = zMovePoint_GetMemPool(count, eMemMgrTag_Scene);
    if (movpBlock) {
        s->baseList[desc->baseType] = movpBlock;

        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = zMovePoint_GetInst(idx);

            xBaseAsset* basset = (xBaseAsset*)xSTFindAssetByType('MVPT', idx, &assetSize);

            zSceneSet(b, base_idx);

            zMovePointInit(zMovePoint_GetInst(idx), (xMovePointAsset*)basset);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_Player(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = s->baseCount[desc->baseType];

    if (count) {
        zEnt* entBlock = (zEnt*)xMEMALLOC(count * sizeof(zEnt), 0);
        s->baseList[desc->baseType] = entBlock;
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = CURPLAYERS[idx];

            zSceneSet(b, base_idx);
            b->baseType = eBaseTypePlayer;

            b->baseFlags |= k_XBASE_IS_ENTITY;
            xSceneAddEnt(s, (xEnt*)s->base[base_idx]);

            xEntAsset* asset = (xEntAsset*)xSTFindAssetByType('PLYR', idx, NULL);
            b->id = asset->id;

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    } else {
    }

    return base_idx;
}

static U32 zSceneInitFunc_Camera(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    if (count) {
        zCamMarker* camBlock = (zCamMarker*)xMEMALLOC(count * sizeof(zCamMarker), 0);
        s->baseList[desc->baseType] = camBlock;
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = &camBlock[idx];

            xCamAsset* assetCam = (xCamAsset*)xSTFindAssetByType('CAM ', idx, NULL);

            zSceneSet(b, base_idx);

            zCamMarkerInit(b, assetCam);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_Surface(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    if (count) {
        s->baseList[desc->baseType] = xSurfaceGetByIdx(0);
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = xSurfaceGetByIdx(idx);

            zSceneSet(b, base_idx);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_Volume(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    zVolumeInit();

    if (count) {
        s->baseList[desc->baseType] = zVolumeGetVolume(0);
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = zVolumeGetVolume(idx);

            zSceneSet(b, base_idx);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_LobMaster(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    return base_idx;
}

static U32 zSceneInitFunc_Dispatcher(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    if (count) {
        st_ZDISPATCH_DATA* dpat_pool;
        S32 idx;
        xBase* b;

        dpat_pool = zDispatcher_memPool(count);
        DECOMP_FORCEVREGS(dpat_pool);
        s->baseList[desc->baseType] = dpat_pool;
        for (idx = 0; idx < count; idx++) {
            b = zDispatcher_getInst(dpat_pool, idx);

            xEntAsset* asset = (xEntAsset*)xSTFindAssetByType('DPAT', idx, NULL);

            zSceneSet(b, base_idx);

            zDispatcher_Init((st_ZDISPATCH_DATA*)b, asset);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

void zSceneSet(xBase* b, S32 idx)
{
    globals.sceneCur->base[idx] = b;
}

zEnv* gCurEnv;
static U32 sPipeSceneAssetID;

static void PipeCountStuffCB(RpAtomic* data, xModelPipe& pipe, U32)
{
    pipe.Flags = xModelBucket_HackPipeFlags(data, pipe.Flags, sPipeSceneAssetID);
    xModelLookupCount++;
}

static void PipeAddStuffCB(RpAtomic* data, xModelPipe& pipe, U32)
{
    xModelLookupList[xModelLookupCount].model = data;
    xModelLookupList[xModelLookupCount].Pipe = pipe;
    xModelLookupCount++;
}

static void PipeForAllSceneModels(void (*pipeCB)(RpAtomic*, xModelPipe&, U32))
{
    S32 i, j, k;

    S32 numModels = xSTAssetCountByType('MODL');
    for (i = 0; i < numModels; i++) {
        RpAtomic* model = (RpAtomic*)xSTFindAssetByType('MODL', i, NULL);
        if (model) {
            PKRAssetTOCInfo ainfo;
            U32 numSubObjects, remainSubObjBits, currSubObjBits;
            RpAtomic* tempmodel;

            xSTGetAssetInfoByType('MODL', i, &ainfo);
            sPipeSceneAssetID = ainfo.aid;

            numSubObjects = 0;
            tempmodel = model;
            do {
                numSubObjects++;
                tempmodel = iModelFile_RWMultiAtomic(tempmodel);
            } while (tempmodel);

            remainSubObjBits = (1 << numSubObjects) - 1;

            for (j = 0; j < xModelPipeNumTables; j++) {
                for (k = 0; k < xModelPipeCount[j]; k++) {
                    if (ainfo.aid == xModelPipeData[j][k].ModelHashID || ainfo.aid == xStrHashCat(xModelPipeData[j][k].ModelHashID, ".dff")) {
                        static U32 modelToCheck = HASH_glass_tubing_mm;
                        if (ainfo.aid == modelToCheck) {
                            S32 asdf = 123;
                        }

                        currSubObjBits = remainSubObjBits & xModelPipeData[j][k].SubObjectBits;
                        if (currSubObjBits) {
                            pipeCB(model, xModelPipeData[j][k].Pipe, currSubObjBits);

                            if ((xModelPipeData[j][k].Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_CLONE) {
                                if (iModelNumBones(model)) {
                                    xModelPipeData[j][k].Pipe.Flags &= ~(xModelPipeData[j][k].Pipe.Flags & ePIPELINE_CLONE);
                                    xModelPipeData[j][k].Pipe.Flags |= ePIPELINE_CLIP;
                                }
                            }
                        }

                        remainSubObjBits &= ~currSubObjBits;
                        if (!remainSubObjBits) {
                            goto next_model;
                        }
                    }
                }
            }

            if (remainSubObjBits) {
                pipeCB(model, modelDefaultPipe, remainSubObjBits);
            }
        }
    next_model:;
    }
}

void zScenePipeForAllNonSceneModels()
{
    static bool ScenePipeForAllNonSceneModelsCalled = false;

    if (!ScenePipeForAllNonSceneModelsCalled) {
        xModelInit();

        xModelPipeNumTables = xSTAssetCountByType('PIPT');
        for (S32 i = 0; i < xModelPipeNumTables; i++) {
            void* data = xSTFindAssetByType('PIPT', i, NULL);
            xModelPipeCount[i] = *(S32*)data;
            xModelPipeData[i] = (xModelPipeTable*)((S32*)data + 1);
        }

        xModelLookupCount = 0;
        PipeForAllSceneModels(PipeCountStuffCB);
        if (xModelLookupCount) {
            xModelLookupList = (xModelPipeLookup*)xMEMALLOC(xModelLookupCount * sizeof(xModelPipeLookup), 0);
            xModelLookupCount = 0;
            PipeForAllSceneModels(PipeAddStuffCB);
        }

        xModelBucket_PreCountReset();
        PipeForAllSceneModels(xModelBucket_PreCountBucket);
        xModelBucket_PreCountAlloc(512);
        PipeForAllSceneModels(xModelBucket_InsertBucket);
        xModelBucket_Init();

        ScenePipeForAllNonSceneModelsCalled = true;
    }
}

static U32 BaseTypeNeedsUpdate(U8 baseType)
{
    if (baseType == eBaseTypeUnknown || baseType == eBaseTypePlayer || baseType == eBaseTypeEnv ||
        baseType == eBaseTypeCamera || baseType == eBaseTypeStatic || baseType == eBaseTypeMovePoint ||
        baseType == eBaseTypeBubble || baseType == eBaseTypePortal || baseType == eBaseTypeGroup ||
        baseType == eBaseTypeSFX || baseType == eBaseTypeFFX || baseType == eBaseTypeVFX ||
        baseType == eBaseTypeCounter || baseType == eBaseTypeProj || baseType == eBaseTypeHUD_image ||
        baseType == eBaseTypeVolume || baseType == eBaseTypeDispatcher || baseType == eBaseTypeCond ||
        baseType == eBaseTypeUI || baseType == eBaseTypeProjectileType || baseType == eBaseTypeLobMaster ||
        baseType == eBaseTypeCutsceneMgr || baseType == eBaseTypeHud || baseType == eBaseTypeNPCProps ||
        baseType == eBaseTypeNPC || baseType == eBaseTypeParticleEmitterProps || baseType == eBaseTypeCruiseBubble ||
        baseType == eBaseTypeTextBox || baseType == eBaseTypeTalkBox || baseType == eBaseTypeTaskBox ||
        baseType == eBaseTypeBoulderGenerator || baseType == eBaseTypeNPCSettings || baseType == eBaseTypeTurret) {
        return FALSE;
    }

    return TRUE;
}

struct iAnimFile;

U32 gTransitionSceneID;

namespace {
bool gMriOnTheLeft;
bool gSwitchedPlayersOnInit;
U32 gLastSceneID;
} // namespace

bool gInSceneResetOrInit;

void zSceneSetLastSceneID(U32 value)
{
    gLastSceneID = value;
}

void zSceneRestorePlayersOnInit()
{
    gSwitchedPlayersOnInit = false;
}

bool zSceneSwitchedPlayersOnInit()
{
    return gSwitchedPlayersOnInit;
}

void zSceneSwitchPlayersConfig(U32 sceneID)
{
    if (sceneID != IDTAG('M','N','U','S')) {
        if (gLastSceneID != IDTAG('M','N','U','S')) {
            if (xTRCPadCountWereActiveTotal() == 2) {
                if ((gMriOnTheLeft && !zConfigIsMRIOnLeft(sceneID)) || (!gMriOnTheLeft && zConfigIsMRIOnLeft(sceneID))) {
                    zConfigSwitchPlayers(sceneID);
                    gSwitchedPlayersOnInit = true;
                }
            }
        } else {
            gLastSceneID = 0;
        }
    }
}

#define SCOBJ_HASHTABLE_SIZE (1 << 12)

static void zSceneObjHashtableInit(S32 nobj);
static S32 zSceneObjHashtableUsage();
static void zSceneObjHashtableExit();
static xBase* zSceneExitSoundIteratorCB(xBase* b, zScene*, void*);

void zSceneInit(U32 theSceneID, S32 reloadInProgress)
{
    gInSceneResetOrInit = true;

    zJSPExtraData::ClearGroupAssociations();
    xDebugGraphSceneEnter();

    IncrementTweakReloadIndex();

    zPlayerSceneInit(theSceneID);

    F32 pdone;
    zScene* s;
    S32 i;
    U8 rgba_bkgrd[4] = { 0xF, 0xF, 0xF, 0x0 };

    gTransitionSceneID = theSceneID;
    gOccludeCount = 0;

    char* pSceneId = (char*)&theSceneID;
    pSceneId[0] = xToUpper(pSceneId[0]);
    pSceneId[1] = xToUpper(pSceneId[1]);
    pSceneId[2] = xToUpper(pSceneId[2]);
    pSceneId[3] = xToUpper(pSceneId[3]);

    ZSCENE_PRINT(xUtil_idtag2string(theSceneID));

    xFogClearFog();

    if (!reloadInProgress) {
        sMemDepthSceneStart = xMemPushBase();
    }

    zSparkSceneEnter();
    zGameScreenTransitionBegin();
    zAnimCustomInit(64);

    zNPCMgr_sceneInit();

    xModelBlur::scene_enter();
    zFX::light_dust::setup();

    F32 percentageInc = 2.0f;
    pdone = percentageInc;

    if (!reloadInProgress) {
        zGameScreenTransitionUpdate(pdone, "... scene preload ...\n");

        bool loaded = false;
        loaded = zSceneLoadPackFile(theSceneID, 2, false);
    }

    sMemDepthJustHIPStart = xMemPushBase();

    s = globals.sceneCur = (zScene*)xMEMALLOC(sizeof(zScene), 0);
    xSceneInit(s, 200, 448, 2048, 2068, 384);
    s->env = (xEnv*)xMEMALLOC(sizeof(xEnv), 0);

    s->sceneID = theSceneID;

    iTime time = iTimeGet();
    xOutInfo(__FILE__, "zScene: PreLoading scene %s at %f (%ld)\n", xUtil_idtag2string(theSceneID), iTimeDiffSec(time), time);

    zSceneLoadPackFile(theSceneID, 1, false);

    pdone += percentageInc;
    zGameScreenTransitionUpdate(pdone, "...initializing scene - sound\n");

    s->parameters = NULL;
    S32 numDynAsset = xSTAssetCountByType('DYNA');
    for (i = 0; i < numDynAsset; i++) {
        U32 asset_size;
        xDynAsset* asset = (xDynAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (asset->type == HASH_Property_Scene) {
            s->parameters = (zSceneParameters*)asset;
            break;
        }
    }

    if (!s->parameters) {
        s->parameters = (zSceneParameters*)xMEMALLOC(sizeof(zSceneParameters), 0);
        memset(s->parameters, 0, sizeof(zSceneParameters));
        s->parameters->bombCount = 20;
        s->parameters->extraIdleDelay = 5;
        s->parameters->hdrGlow = 10;
        s->parameters->hdrDarken = 80;
        s->parameters->uDefaultMusicHash = 0;
        s->parameters->flags = 0;
        s->parameters->lodFadeDistance = 4.0f;
    }

    s->parameters->idle03Extras = (xAnimFile**)((U32)s->parameters + sizeof(xDynAsset) + (U32)s->parameters->idle03Extras);

    U32 idleWrite = 0;
    for (U32 j = 0; j < s->parameters->idle03ExtraCount; j++) {
        iAnimFile* raw = (iAnimFile*)xSTFindAsset((U32)s->parameters->idle03Extras[j]);

        if (raw)
            s->parameters->idle03Extras[idleWrite++] = xAnimFileNew(raw, "");
    }
    s->parameters->idle03ExtraCount = idleWrite;

    s->parameters->idle04Extras = (xAnimFile**)((U32)s->parameters + sizeof(xDynAsset) + (U32)s->parameters->idle04Extras);

    idleWrite = 0;
    for (U32 j = 0; j < s->parameters->idle04ExtraCount; j++) {
        iAnimFile* raw = (iAnimFile*)xSTFindAsset((U32)s->parameters->idle04Extras[j]);

        if (raw)
            s->parameters->idle04Extras[idleWrite++] = xAnimFileNew(raw, "");
    }
    s->parameters->idle04ExtraCount = idleWrite;

    iSndInitSceneLoaded();

    xSndMgrSceneInit();

    zHud::hud_system::instance().init();
    xtextbox::clear_layout_cache();

    xSTSwitchScene(theSceneID, NULL, NULL);

    globals.sceneCur->resolvID = zSceneFindObject;
    globals.sceneCur->id2Name = zSceneGetName;
    globals.sceneCur->base2Name = zSceneGetName;

    xModelPipeNumTables = xSTAssetCountByType('PIPT');
    for (S32 i = 0; i < xModelPipeNumTables; i++) {
        void* data = xSTFindAssetByType('PIPT', i, NULL);
        xModelPipeCount[i] = *(S32*)data;
        xModelPipeData[i] = (xModelPipeTable*)((S32*)data + 1);
    }

    xModelLookupCount = 0;
    PipeForAllSceneModels(PipeCountStuffCB);
    if (xModelLookupCount) {
        xModelLookupList = (xModelPipeLookup*)xMEMALLOC(xModelLookupCount * sizeof(xModelPipeLookup), 0);
        xModelLookupCount = 0;
        PipeForAllSceneModels(PipeAddStuffCB);
    }

    add_scene_tweaks();

    iTRC_CHECK();

    xModelBucket_PreCountReset();
    PipeForAllSceneModels(xModelBucket_PreCountBucket);
    xModelBucket_PreCountAlloc(512);
    PipeForAllSceneModels(xModelBucket_InsertBucket);
    xModelBucket_Init();
    iTRC_CHECK();

    xRenderSceneEnter();
    xScrFX_PulseGlaresReset();
    xFXHighDynamicRangeSceneEnter();

    xPTankPoolSceneEnter();
    xParticleBatchSceneEnter();
    zParticleCustomSceneEnter();

    xhud::widget::scene_enter();

    xDecal::scene_enter();
    xDecalInit();

    zScreenWarp::SceneEnter();
    xScreenWarp::scene_enter();

    xLightSceneInit();
    xShadowSimple_Reset();

    zDispatcher_scenePrepare();

    zAnimListInit();

    zGooInit(24);

    xModelWarpSceneEnter();

    zNPCMgr_findFX();

    zGameScreenTransitionUpdate(100.0f, "...initializing scene - base types\n");

    for (i = 0; i < eBaseTypeCount; i++) {
        s->baseCount[i] = 0;
        s->baseList[i] = NULL;
    }

    zCollGeom_Init();

    ztextbox::init();
    ztalkbox::init();
    ztaskbox::init();
    z::symbol::init();

    bulletmark_mgr.init();

    zPickup::SceneSetup();
    zGrass::scene_enter();
    zUIIncrediblesSceneSetup();

    zDustSceneEnter();

    zLaserBeam::scene_enter();
    zSmashRingSceneEnter();
    zShrapnelEmitterSceneEnter();
    zTransientModelSceneEnter();
    zFrozoneIceSceneEnter();
    zFrostEffect::Init();
    zFXFreezeNPC::Init();
    zFrozoneBlast::SceneEnter();
    zFreezableObject::SceneEnter();

    xCounterInit();
    zSurfaceInit();
    xOneLiner::SceneInit();

    xDrawTextInit(0, 0);

    iTRC_CHECK();

    xModelInstStaticAlloc = TRUE;

    s->num_base = 0;
    i = 0;
    while (sInitTable[i].name) {
        S32 typeCount = xSTAssetCountByType(sInitTable[i].assetType);

        s->baseCount[sInitTable[i].baseType] = typeCount;
        s->num_base += typeCount;

        if (sInitTable[i].querySubObjects) {
            for (S32 j = 0; j < typeCount; j++) {
                s->num_base += sInitTable[i].querySubObjects(xSTFindAssetByType(sInitTable[i].assetType, j, NULL));
            }
        }

        i++;
    }

    add_dynamic_types(*s);
    iTRC_CHECK();

    zAnimCacheClear();

    zLightweightManager::Setup();
    zConversationInit();

    iTRC_CHECK();

    S32 total_npcs = zNPCMgr_preCreateNPCs();

    s->baseCount[eBaseTypeNPC] = total_npcs;
    s->num_base += total_npcs;

    zNPCMgr_scenePrepare(total_npcs);

    iTRC_CHECK();

    xAnimTempTransitionInit(total_npcs * 2 + 16);
    xAnimTempStateInit(total_npcs * 2 + 16);

    if (s->num_base)
        s->base = (xBase**)xMEMALLOC(s->num_base * sizeof(xBase*), 0);
    else
        s->base = NULL;

    zSceneObjHashtableInit(SCOBJ_HASHTABLE_SIZE);

    zPlatform_ScenePrepare();

    xFFXPoolInit(12);
    xFFXShakePoolInit(3);
    xFFXRotMatchPoolInit(1);

    xEntSceneInit();

    xPartitionReset();

    xFXRibbon::scene_enter();
    zSmokeSceneEnter();

    zCamMarkerSceneEnter();

    S32 base_idx = 0;

    iTRC_CHECK();

    i = 0;
    while (sInitTable[i].name) {
        if (sInitTable[i].func) {
            base_idx = sInitTable[i].func(s, &sInitTable[i], base_idx);
        }

        i++;
    }
    iTRC_CHECK();

    zParticleSceneEnter();

    base_idx = init_dynamic_types(*s, base_idx);

    zNPCMgr_findRumbles();

    s->baseList[eBaseTypeNPC] = NULL;

    zNPCAsset_CreateNPCs();
    zNPCAsset_RegisterNPCs(s, &base_idx);
    iTRC_CHECK();

    s->num_update_base = 0;
    for (i = 0; i < s->num_base; i++) {
        if (s->base[i] && BaseTypeNeedsUpdate(s->base[i]->baseType)) {
            s->num_update_base++;
        }
    }

    s->update_base = (xBase**)xMEMALLOC(s->num_update_base * sizeof(xBase*), 0);
    S32 curidx = 0;
    for (i = 0; i < s->num_base; i++) {
        if (s->base[i] && BaseTypeNeedsUpdate(s->base[i]->baseType)) {
            s->update_base[curidx++] = s->base[i];
        }
    }

    xModelInstStaticAlloc = FALSE;

    iTRC_CHECK();

    zGameScreenTransitionEnd();

    zSceneObjHashtableUsage();

    xLightResolveLinks();

    zRenderStateInit();

    zLightningInit();

    zParCmdFindClipVolumes();

    zShrapnel_SceneInit(globals.sceneCur);

    static xTWEAKABLE U32 num_ribbons = 32;
    zFXRibbonPoolInit(num_ribbons);

    zGrapple_SceneInit(globals.sceneCur);

    zInteraction_SceneInit(globals.sceneCur);

    zCheckpoint::SceneInit(globals.sceneCur);

    zParticleFXCommon_SceneInit();

    zBulletTime_Init();

    xScrFxLensFlare_SceneEnter();

    zCameraTweakGlobal_Reset();

    zActionLineInit();

    xScrFxLetterboxReset();

    S32 maxPolys, maxCaches = 6;
    switch (globals.sceneCur->sceneID) {
    case IDTAG('B','1','1','1'):
    case IDTAG('B','1','1','2'):
    case IDTAG('B','2','1','1'):
    case IDTAG('B','2','1','2'):
    case IDTAG('B','3','1','1'):
    case IDTAG('B','3','1','2'):
    case IDTAG('C','C','1','1'):
    case IDTAG('C','C','1','2'):
    case IDTAG('D','D','1','1'):
    case IDTAG('D','D','1','2'):
    case IDTAG('D','D','1','3'):
    case IDTAG('M','M','1','2'):
    case IDTAG('M','T','1','3'):
    case IDTAG('R','F','1','1'):
    case IDTAG('R','F','1','3'):
    case IDTAG('U','T','1','1'):
    case IDTAG('U','T','1','2'):
    case IDTAG('U','T','1','3'):
    case IDTAG('U','T','1','4'):
    case IDTAG('U','T','1','5'):
    case IDTAG('U','W','1','1'):
    case IDTAG('U','W','1','2'):
    case IDTAG('U','W','1','3'):
        maxPolys = 0x2000;
        break;
    default:
        maxPolys = 0x100;
        break;
    }

    switch (globals.sceneCur->sceneID) {
    }

    maxCaches = 3;

    xShadowManager_Init(total_npcs + 10, maxPolys, maxCaches);

    iTRC_CHECK();

    xQuickCullInit(xEntGetAllEntsBox());
    zGridInit(s);
    iTRC_CHECK();
    zSpecialTriggersTree::SceneEnter();
    zTransient::scene_enter();
    xLightVolume::scene_enter();
    zSplashSceneEnter();
    zFlameEmitter::scene_enter();
    zSpotlight::scene_enter();

    zCombatInit();
    zCombatSystemReset();
    zNPCCombatReset();

    zReticle_Init();

    S32 lkitCount = xSTAssetCountByType('LKIT');
    void* lkitData;
    for (i = 0; i < lkitCount; i++) {
        lkitData = xSTFindAssetByType('LKIT', i, NULL);
        xLightKit_Prepare(lkitData);
    }

    xFXHighDynamicRangeSetBackgroundDefault(s->parameters->hdrGlow, s->parameters->hdrDarken, true);

    for (i = 0; i < s->baseCount[eBaseTypePlatform]; i++) {
        zPlatform* pobj = (zPlatform*)s->baseList[eBaseTypePlatform];
        zPlatform_ReReset(pobj, s);
    }

    zScene_SetMinVSync();

    globals.sceneCur->enableDrawing = true;

    iSndSuspendCD(FALSE);

    iTRC_CHECK();
    gInSceneResetOrInit = false;

    S32 navMeshCount = xSTAssetCountByType('NGMS');
    for (i = 0; i < navMeshCount; i++) {
        xNavigationMeshAsset* navMesh = (xNavigationMeshAsset*)xSTFindAssetByType('NGMS', i, NULL);
        if (!navMesh) {
        } else {
            navMesh->RegisterAllEntities();
        }
    }

    xNavigationMeshAsset::SceneInit();

    zSceneSwitchPlayersConfig(theSceneID);

    zEntTriggerSceneEnter();

    zNPCProjectileGrub::GetSystem();
    zNPCProjectileTrackingGrub::GetSystem();
    zNPCProjectileExplodingGrub::GetSystem();
    zNPCProjectileMetalSheet::GetSystem();

    zDestructibleAsset_Reset_HACK();
}

void zScene_SetMinVSync()
{
    if (zGameIsPaused()) {
        globals.minVSyncCnt = 1;
        return;
    }

    switch (globals.sceneCur->sceneID) {
    case IDTAG('B','M','0','1'):
    case IDTAG('C','I','0','3'):
    case IDTAG('F','T','0','1'):
    case IDTAG('F','T','0','3'):
    case IDTAG('F','T','0','4'):
    case IDTAG('H','S','0','1'):
    case IDTAG('L','D','0','1'):
    case IDTAG('L','D','0','4'):
    case IDTAG('N','I','0','1'):
    case IDTAG('N','I','0','3'):
    case IDTAG('N','J','0','1'):
    case IDTAG('N','J','0','2'):
    case IDTAG('N','J','0','3'):
    case IDTAG('O','M','0','1'):
    case IDTAG('O','M','0','3'):
    case IDTAG('O','M','0','4'):
    case IDTAG('R','S','0','1'):
        globals.minVSyncCnt = 2;
        break;
    default:
        globals.minVSyncCnt = 1;
        break;
    }
}

void zSceneExit(S32 beginReload)
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->SceneExit(globals.sceneCur);
    }

    gMriOnTheLeft = CURPLAYERS.GetMrI()->IsUsingLeftHUD();
    pUICustomGenericHUDManager->ResetUVs();

    zNPCMgr_sceneExit();

    if (globals.cmgr) {
        zCutsceneMgrFinishExit(globals.cmgr);
    }

    xLightKit_Enable(NULL, xglobals->currWorld);

    xLightSceneExit();

    zLaserBeam::additional_lasers = NULL;
    zScene* s = globals.sceneCur;

    zGridExit(s);

    zSceneForAllBase(zSceneExitSoundIteratorCB, (void*)NULL);

    zLightweightManager::Exit();

    iFMVSceneExit();

    xSndMgrSceneExit();

    iSndSuspendCD(TRUE);

    iFuncProfileDump();

    RpWorld* world = s->env->geom->world;

    xModel_SceneExit(world);
    zFX_SceneExit(world);
    zFXRibbonPool_SceneReset();

    xFXHighDynamicRangeSceneExit();
    zNavigationMesh::SceneEnd();

    zEntEventAll(NULL, 0, eEventRoomEnd, NULL);

    zEntEventAll(NULL, 0, eEventSceneEnd, NULL);

    zSceneForAllBase(xParSysExit, eBaseTypeParticleSystem);

    if (globals.sceneCur->pendingPortal) {
        char nextScene[8], curScene[8];

        strcpy(nextScene, xUtil_idtag2string(globals.sceneCur->pendingPortal->passet->sceneID));
        strcpy(curScene, xUtil_idtag2string(globals.sceneCur->sceneID));
        if (curScene[0] == nextScene[3]) {
            DECOMP_FORCEVREGS(0);
        }
    }

    gOccludeCount = 0;

    if (globals.sceneCur->sceneID != SCENE_ID_MNU_START) {
        zSceneSave(s);
    }

    zSurfaceExit();
    xEntSceneExit();

    zUIMgrExit(s);

    zSceneObjHashtableExit();

    xModelBucket_Deinit();

    zHud::hud_system::instance().destroy();
    zAnimListExit();

    zGooExit();

    zNPCMgr_sceneFinish();

    zDispatcher_sceneFinish();
    zFlameEmitter::scene_exit();
    zSpotlight::scene_exit();

    zLaserBeam::scene_exit();
    zFrozoneIceSceneExit();
    zSmashRingSceneExit();
    zShrapnelEmitterSceneExit();
    zTransientModelSceneExit();
    xModelWarpSceneExit();
    xModelBlur::scene_exit();
    zSplashSceneExit();
    zSmokeSceneExit();
    xLightVolume::scene_exit();
    zSparkSceneExit();
    zGrass::scene_exit();
    zWaterhoseMgr::Remove();
    zFlameThrowerMgr::Remove();
    timehandler_mgr.clear();

    zPickup::SceneExit();

    iWaterSceneExit();

    zTransient::scene_exit();

    xDecalDestroy();
    xDecal::scene_exit();

    xScreenWarp::scene_exit();

    xScrFxLensFlare_SceneExit();

    zParticleSceneExit();
    xParticleBatchSceneExit();
    xPTankPoolSceneExit();

    xRenderSceneExit();

    xDebugGraphSceneExit();

    if (beginReload) {
        xSTUnLoadSceneMany(globals.sceneCur->sceneID, 5);
        xMemPopBase(sMemDepthJustHIPStart);

        sMemDepthJustHIPStart = -1;
    } else {
        xSTUnLoadSceneMany(globals.sceneCur->sceneID, 7);

        globals.screen = NULL;

        xMemPopBase(sMemDepthSceneStart);

        sMemDepthSceneStart = -1;
        sMemDepthJustHIPStart = -1;
    }

    zPlayerSceneExit();

    zAnimCustomClear();

    xSndMgrSceneExit();

    ZSCENE_PRINT(xUtil_idtag2string(globals.sceneCur->sceneID));

    globals.sceneCur = NULL;

    xSceneExit(s);

    zEntTriggerSceneExit();
    xNavigationMeshAsset::SceneExit();

    zPadsReleaseDebugAndDual();
}

void zSceneSwitch(zPortal* p, S32 forceSameScene, bool sameScene, S32 playerNum)
{
    globals.sceneCur->pendingPortal = p;

    globals.sceneFirst = 0;

    xPortalAsset* passet = globals.sceneCur->pendingPortal->passet;

    if (!sameScene && (globals.sceneCur->sceneID != globals.sceneCur->pendingPortal->passet->sceneID || forceSameScene)) {
        pUICustomHUDManager->HideHUD();
        zUIIncrediblesSetPauseType(PAUSE_STATS);
        zUISetActivePlayersAtInitiatedPause(xTRCPadCountWereActiveTotal());

        if (globals.enableHUD && !zGameIsPaused()) {
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPauseGame);
        }

        zGamePause();
    }

    if (!sameScene && zSceneLeavingLevel()) {
        gLevelChanged = TRUE;
    } else {
        gLevelChanged = FALSE;
    }

    U32 nextSceneID = passet->sceneID;
    if ((!forceSameScene && nextSceneID == globals.sceneCur->sceneID) || sameScene) {
        U32 PlayerMarkerStartID = passet->assetMarkerID;
        U32 PlayerMarkerStartCamID = passet->assetCameraID;
        F32 PlayerStartAngle = passet->ang;
        if (!sameScene) {
            globals.checkPoint.initCamID = PlayerMarkerStartCamID;
        }

        bool teleportPlayer = !CURPLAYERS[playerNum]->IsDead();

        if (PlayerStartAngle >= 1000.0f) {
            if (teleportPlayer) {
                pointer_asset* pointer = (pointer_asset*)xSTFindAsset(PlayerMarkerStartID, NULL);
                if (pointer && pointer->valid()) {
                    CURPLAYERS[playerNum]->frame->mat.pos = pointer->loc;
                } else {
                    xMarkerAsset* marker = (xMarkerAsset*)xSTFindAsset(PlayerMarkerStartID, NULL);
                    if (marker) {
                        xEnt& player = *CURPLAYERS[playerNum];
                        xVec3& loc = *(xVec3*)&player.model->Mat->pos;
                        loc = player.frame->mat.pos = marker->pos;
                    }
                }
            }
        } else {
            pointer_asset* pointer = (pointer_asset*)xSTFindAsset(PlayerMarkerStartID, NULL);
            if (pointer && pointer->valid()) {
                if (teleportPlayer) {
                    xEntFrame* frame = CURPLAYERS[playerNum]->frame;
                    frame->mat.pos = pointer->loc;
                    frame->rot.angle = DEG2RAD(pointer->yaw);
                    frame->rot.axis = xVec3::m_UnitAxisY;
                    xMat3x3Euler(&CURPLAYERS[playerNum]->frame->mat, frame->rot.angle, 0.0f, 0.0f);
                    xMat4x3Copy((xMat4x3*)CURPLAYERS[playerNum]->model->Mat, &frame->mat);
                }

                if (!sameScene) {
                    zCamReset(true);
                }
            } else {
                U32 size;
                xMarkerAsset* m = (xMarkerAsset*)xSTFindAsset(PlayerMarkerStartID, &size);
                if (m) {
                    if (teleportPlayer) {
                        xVec3Copy(&CURPLAYERS[playerNum]->frame->mat.pos, &m->pos);
                        xVec3Copy((xVec3*)&CURPLAYERS[playerNum]->model->Mat->pos, &m->pos);
                    }

                    zCamReset(true);
                }

                if (teleportPlayer) {
                    xEntFrame* frame = CURPLAYERS[playerNum]->frame;
                    frame->rot.angle = DEG2RAD(PlayerStartAngle);
                    frame->rot.axis = xVec3::m_UnitAxisY;
                    xMat3x3Euler(&frame->mat, frame->rot.angle, 0.0f, 0.0f);
                    *(xMat3x3*)CURPLAYERS[playerNum]->model->Mat = frame->mat;
                }

                zCamReset(true);
            }
        }

        globals.sceneCur->pendingPortal = NULL;
    }
}

namespace DBG_Persist
{
    inline void Reset() {}
    inline void IncTypeCount(const xSerial*, S32) {}
    inline void LogEachItem(const xSerial*, U32) {}
    inline void LogFinalStats(const xSerial*, U32, S32) {}
    inline void AddTweaks() {}
} // namespace DBG_Persist

void zSceneSave(zScene* ent)
{
    xSerial xser;
    xSerial* s = &xser;

    DBG_Persist::AddTweaks();
    DBG_Persist::Reset();

    s->setClient(IDTAG('P','L','Y','R'));

    s->Write_b1(1);

    if (CURPLAYERS.GetMrI()) {
        CURPLAYERS.GetMrI()->Save(s);
    }

    if (CURPLAYERS.GetFrozone()) {
        CURPLAYERS.GetFrozone()->Save(s);
    }

    zCutsceneMgrSave(NULL, s);

    s->setClient(IDTAG('C','N','T','R'));

    s->Write_b1(1);

    zUIIncrediblesSave(s);

    zGameExtras_Save(s);

    s->Write(offsetx);
    s->Write(offsety);

    U32 serialSceneID = ent->sceneID;
    s->setClient(serialSceneID);

    s->Write_b1(1);

    xSceneSave(ent, s);

    for (S32 i = 0; i < globals.sceneCur->num_base; i++) {
        xBase* b = globals.sceneCur->base[i];

        if (b) {
            if (b->baseFlags & k_XBASE_IS_PERSISTENT) {
                DBG_Persist::IncTypeCount(s, b->baseType);

                switch (b->baseType) {
                case eBaseTypeTrigger:
                    zEntTriggerSave((zEntTrigger*)b, s);
                    break;
                case eBaseTypePlayer:
                    break;
                case eBaseTypeEnv:
                    zEnvSave((zEnv*)b, s);
                    break;
                case eBaseTypeFog:
                    xFogSave((xFog*)b, s);
                    break;
                case eBaseTypePlatform:
                    zPlatform_Save((zPlatform*)b, s);
                    break;
                case eBaseTypeCamera:
                    zCamMarkerSave((zCamMarker*)b, s);
                    break;
                case eBaseTypeDoor:
                    break;
                case eBaseTypeSavePoint:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeItem:
                    break;
                case eBaseTypeStatic:
                    zEntSimpleObj_Save((zEntSimpleObj*)b, s);
                    break;
                case eBaseTypeDynamic:
                    break;
                case eBaseTypeMovePoint:
                    zMovePointSave((zMovePoint*)b, s);
                    break;
                case eBaseTypeTimer:
                    xTimerSave((xTimer*)b, s);
                    break;
                case eBaseTypeBubble:
                    break;
                case eBaseTypePortal:
                    zPortalSave((zPortal*)b, s);
                    break;
                case eBaseTypeGroup:
                    xGroupSave((xGroup*)b, s);
                    break;
                case eBaseTypePendulum:
                    zPendulum_Save((zPendulum*)b, s);
                    break;
                case eBaseTypeFFX:
                case eBaseTypeVFX:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeCounter:
                    xCounterSave((xCounter*)b, s);
                    break;
                case eBaseTypeButton:
                    zEntButton_Save((zEntButton*)b, s);
                    break;
                case eBaseTypeProj:
                    break;
                case eBaseTypeSurface:
                    zSurfaceSave((xSurface*)b, s);
                    break;
                case eBaseTypeDestructObj:
                    break;
                case eBaseTypeScript:
                    zScriptSave((zScript*)b, s);
                    break;
                case eBaseTypeProgressScript:
                    zProgressScript_Save((zProgressScript*)b, s);
                    break;
                case eBaseTypeVolume:
                    ((xVolume*)b)->Save(s);
                    break;
                case eBaseTypeDispatcher:
                    zDispatcher_Save((st_ZDISPATCH_DATA*)b, s);
                    break;
                case eBaseTypeCond:
                    zConditionalSave((zConditional*)b, s);
                    break;
                case eBaseTypeProjectileType:
                case eBaseTypeNPC:
                    break;
                case eBaseTypeLobMaster:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeEGenerator:
                    zEGenerator_Save((zEGenerator*)b, s);
                    break;
                case eBaseTypeTaskBox:
                    ((ztaskbox*)b)->write(*s);
                    break;
                case eBaseTypeCameraFly:
                    zCameraFly_Save((zCameraFly*)b, s);
                    break;
                case eBaseTypeCameraTweak:
                    zCameraTweak_Save((zCameraTweak*)b, s);
                    break;
                case eBaseTypeCutsceneMgr:
                    DECOMP_FORCEVREGS(0);
                    break;
                default:
                    break;
                }

                DBG_Persist::LogEachItem(s, b->id);
            }
        }
    }

    DBG_Persist::LogFinalStats(s, serialSceneID, 1);
}

void zSceneLoad(zScene* ent)
{
    xSerial xser;
    xSerial* s = &xser;

    s->setClient(IDTAG('P','L','Y','R'));

    DBG_Persist::AddTweaks();
    DBG_Persist::Reset();

    S32 sceneExist = 0;
    s->Read_b1(&sceneExist);
    if (sceneExist) {
        if (CURPLAYERS.GetMrI()) {
            CURPLAYERS.GetMrI()->Load(s);
        }

        if (CURPLAYERS.GetFrozone()) {
            CURPLAYERS.GetFrozone()->Load(s);
        }

        zCutsceneMgrLoad(NULL, s);
    }

    s->setClient(IDTAG('C','N','T','R'));

    sceneExist = 0;
    s->Read_b1(&sceneExist);

    if (sceneExist) {
        zUIIncrediblesLoad(s);

        zGameExtras_Load(s);
    }

    if (globals.autoSaveFeature) {
        s->Read(&offsetx);
        s->Read(&offsety);
    }

    oldOffsetx = offsetx;
    oldOffsety = offsety;

    U32 serialSceneID = ent->sceneID;
    s->setClient(serialSceneID);

    sceneExist = 0;
    s->Read_b1(&sceneExist);

    if (sceneExist) {
        xSceneLoad(ent, s);

        for (U16 i = 0; i < globals.sceneCur->num_base; i++) {
            xBase* b = globals.sceneCur->base[i];

            if (b->baseFlags & k_XBASE_IS_PERSISTENT) {
                DBG_Persist::IncTypeCount(s, b->baseType);

                switch (b->baseType) {
                case eBaseTypeTrigger:
                    zEntTriggerLoad((zEntTrigger*)b, s);
                    break;
                case eBaseTypePlayer:
                    break;
                case eBaseTypePickup:
                    break;
                case eBaseTypeEnv:
                    zEnvLoad((zEnv*)b, s);
                    break;
                case eBaseTypeFog:
                    xFogLoad((xFog*)b, s);
                    break;
                case eBaseTypePlatform:
                    zPlatform_Load((zPlatform*)b, s);
                    break;
                case eBaseTypeCamera:
                    zCamMarkerLoad((zCamMarker*)b, s);
                    break;
                case eBaseTypeDoor:
                    break;
                case eBaseTypeSavePoint:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeItem:
                    break;
                case eBaseTypeStatic:
                    zEntSimpleObj_Load((zEntSimpleObj*)b, s);
                    break;
                case eBaseTypeDynamic:
                    break;
                case eBaseTypeMovePoint:
                    zMovePointLoad((zMovePoint*)b, s);
                    break;
                case eBaseTypeTimer:
                    xTimerLoad((xTimer*)b, s);
                    break;
                case eBaseTypeBubble:
                    break;
                case eBaseTypePortal:
                    zPortalLoad((zPortal*)b, s);
                    break;
                case eBaseTypeGroup:
                    xGroupLoad((xGroup*)b, s);
                    break;
                case eBaseTypePendulum:
                    zPendulum_Load((zPendulum*)b, s);
                    break;
                case eBaseTypeFFX:
                case eBaseTypeVFX:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeCounter:
                    xCounterLoad((xCounter*)b, s);
                    break;
                case eBaseTypeButton:
                    zEntButton_Load((zEntButton*)b, s);
                    break;
                case eBaseTypeProj:
                    break;
                case eBaseTypeSurface:
                    zSurfaceLoad((xSurface*)b, s);
                    break;
                case eBaseTypeDestructObj:
                    break;
                case eBaseTypeScript:
                    zScriptLoad((zScript*)b, s);
                    break;
                case eBaseTypeProgressScript:
                    zProgressScript_Load((zProgressScript*)b, s);
                    break;
                case eBaseTypeVolume:
                    ((xVolume*)b)->Load(s);
                    break;
                case eBaseTypeDispatcher:
                    zDispatcher_Load((st_ZDISPATCH_DATA*)b, s);
                    break;
                case eBaseTypeCond:
                    zConditionalLoad((zConditional*)b, s);
                    break;
                case eBaseTypeProjectileType:
                case eBaseTypeNPC:
                    break;
                case eBaseTypeLobMaster:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeEGenerator:
                    zEGenerator_Load((zEGenerator*)b, s);
                    break;
                case eBaseTypeTaskBox:
                    ((ztaskbox*)b)->read(*s);
                    break;
                case eBaseTypeCameraFly:
                    zCameraFly_Load((zCameraFly*)b, s);
                    break;
                case eBaseTypeCameraTweak:
                    zCameraTweak_Load((zCameraTweak*)b, s);
                    break;
                case eBaseTypeCutsceneMgr:
                    DECOMP_FORCEVREGS(0);
                    break;
                default:
                    break;
                }

                DBG_Persist::LogEachItem(s, b->id);
            }
        }
    }

    DBG_Persist::LogFinalStats(s, serialSceneID, 0);
}

void zSceneBlastDoorReset()
{
    xBase* loseScript = zSceneFindObject(HASH_BLASTDOORS_CLOSE_SCRIPT);
    zEntEvent(loseScript, eEventRun);
}

void zSceneReset()
{
    xModelPoolStressTestDisable(eModelPoolStressor_SceneReset);
    gInSceneResetOrInit = true;
    zPadsReleaseDebugAndDual();

    zScene* s = globals.sceneCur;

    zDestructibleAsset_Reset_HACK();

    gMriOnTheLeft = CURPLAYERS.GetMrI()->IsUsingLeftHUD();
    zSceneSwitchPlayersConfig(s->sceneID);

    zLaserBeam::additional_lasers = NULL;

    gOccludeCount = 0;

    if (globals.timeMultiplierTarget > 1.0f)
        globals.timeMultiplier = 0.0f;
    else if (globals.timeMultiplierTarget < 1.0f)
        globals.timeMultiplier = 2.0f;
    else
        globals.timeMultiplierTarget = 1.0f;

    if (!zHud::hud_system::instance().is_shown()) {
        zHud::hud_system::instance().show();
    }

    pUICustomGenericHUDManager->ResetUVs();

    xFXHighDynamicRangeReset();
    xScrFX_PulseGlaresReset();
    zScreenWarp::ResetAll();
    xScreenWarp::reset();

    xLightSceneReset();

    xDecal::reset();

    xScrFxLetterboxReset();

    zParticleReset();
    xParticleBatchReset();

    zFXRibbonPool_SceneReset();
    zFX_SceneReset();

    zMusicKill();

    xModelBlur::reset_all();

    zPickup::ResetAll();
    zThrowableSystemReset();
    zSmashRingReset();

    zShrapnel_Reset();

    zShrapnelEmitterReset();
    zTransientModelReset();
    zAnimCustomReset();

    ztalkbox::reset_all();

    zLightweightManager::Reset();

    zCameraTweakGlobal_Reset();

    zCamMarkerReset();

    zTransient::reset();

    zFrozoneIceSceneReset();

    zNavigationMesh::SceneReset();

    if (globals.cmgr) {
        zCutsceneMgrReset(globals.cmgr);
    }
    globals.cmgr = NULL;

    zEntEventAll(NULL, 0, eEventRoomEnd);

    zEntEventAll(NULL, 0, eEventSceneEnd);

    zSceneSave(s);

    xSndMgrStopSounds(-3, false, false);
    xSndMgrUpdate(0.0f);

    xRumble::Manager::Get().Reset();

    zCommonPlayer::WalkOnEnable(true);

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zPlayerReset(CURPLAYERS[i]);
    }

    pUICustomHUDManager->HandleEvent(NULL, eEventSceneEnter, NULL, NULL, 0);

    zCamReset(true);

    for (S32 i = 0; i < s->num_base; i++)
        if (s->base[i]) {
            switch (s->base[i]->baseType) {
            default:
                zEntEvent(NULL, 0, s->base[i], eEventReset, NULL, NULL, 0, FE_YES);
                break;
            case eBaseTypeGroup:
                break;
            case eBaseTypeCounter:
                xCounterReset(s->base[i]);
                break;
            case eBaseTypePlatform:
                zPlatform_Reset((zPlatform*)s->base[i], globals.sceneCur);
                break;
            case eBaseTypePendulum:
                zPendulum_Reset((zPendulum*)s->base[i], globals.sceneCur);
                break;
            case eBaseTypeLobMaster:
                zEntEvent(s->base[i], eEventReset);
                break;
            case eBaseTypeEGenerator:
                zEGenerator_Reset((zEGenerator*)s->base[i], globals.sceneCur);
                break;
            case eBaseTypeEnv: {
                zEnv* env = (zEnv*)s->base[i];
                if (env)
                break;
            }
            }
        }

    zSceneResetLightKits();

    zReactiveReset();

    zSpotlight::reset_all();
    zLaserBeam::reset_all();
    zGrass::reset();

    iWaterReset();

    zDustReset();

    zInteraction_SceneReset(globals.sceneCur);
    zIcon_Reset();
    zCheatReset();
    zHangable_Reset();
    zGrapple_Reset();

    zFlameThrowerMgr::Reset();
    zIncrediSlamMgr::Reset();
    zWaterhoseMgr::Reset();
    zFrozoneBlast::Reset();

    zOneLinerSystemReset();

    xLightVolume::reset_all();

    zLightningReset();

    xOneLiner::SceneReset();

    zNPCMgr_sceneReset();

    zSceneLoad(globals.sceneCur);

    zSceneEnableVisited(s);

    xSerialTraverse(zSceneSetup_serialTraverseCB);

    xUpdateCull_Reset(globals.updateMgr);
    xUpdateCull_Update(globals.updateMgr, 100);

    zGridReset(s);

    zRubbleGeneratorReset(s);

    zEntEventAll(NULL, 0, eEventSceneBegin);

    zEntEventAll(NULL, 0, eEventRoomBegin);

    zEntEventAll(NULL, 0, eEventSceneReset);

    xUpdateCull_Update(globals.updateMgr, 100);

    zLOD_Update(100);

    zGameExtras_SceneReset();

    xEntLoadCheckPoint();
    zCamPreset::apply_on_reset();

    gInSceneResetOrInit = false;
    globals.cameraAIFocus = 0;
    zCheckpoint::SceneReset(s);
    zJSPExtraData::ShowAllAssociatedGroups(false);
    zCamSceneSetup();
    xModelPoolStressTestEnable(eModelPoolStressor_SceneReset);
}

void zSceneStoreCheckPoint(U32 initialCameraID)
{
    zPlayerCheckPoint checkPoints[2];

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        xVec3Copy(&checkPoints[i].position, &CURPLAYERS[i]->frame->mat.pos);
        checkPoints[i].rotation = xatan2(CURPLAYERS[i]->frame->mat.at.x, CURPLAYERS[i]->frame->mat.at.z);
    }
    zSceneStoreCheckPoint(checkPoints, initialCameraID);
}

void zSceneStoreCheckPoint(zPlayerCheckPoint* checkPoints, U32 initialCameraID)
{
    zPlayer_StoreCheckPoint(checkPoints, initialCameraID);

    xEntStoreCheckPoint();
}

static void ActivateCB(xBase* base)
{
    base->baseFlags &= (U8)~k_XBASE_IS_UPDATE_CULLED;
    if (base->baseType == eBaseTypeNPC) {
        ((zNPC::zNPCCommon*)base)->culling_changed();
    }
}

static void DeactivateCB(xBase* base)
{
    base->baseFlags |= k_XBASE_IS_UPDATE_CULLED;

    if (base->baseType == eBaseTypeNPC) {
        ((zNPC::zNPCCommon*)base)->culling_changed();
    }
}

void zSceneSetup()
{
    zScene* s = globals.sceneCur;

    globals.cmgr = NULL;

    xSceneSetup(s);

    xModelInstStaticAlloc = TRUE;

    zThrowableSystemStartScenePrepare();
    zNPCDodgeListInit();

    zCheatReset();

    zUIMgrInit(s);

    if (globals.dumpCutscene) {
        zEntEvent(HASH__LOSE_CHANCE_LOWER_BOX, eEventInvisible);
        zEntEvent(HASH__LOSE_CHANCE_UPPER_BOX, eEventInvisible);
    }

    s->gravity = -50.0f;
    s->drag = 0.08f;
    s->flags = 5;

    zNPCMgr_scenePostInit();

    if (s->baseCount[eBaseTypeVolume]) {
        zVolumeSetup();
    }

    iFMVScenePostInit();

    xCutscene_InitBegin();

    U32 dontcaresize;
    S32 CutsceneTocCount = xSTAssetCountByType('CTOC');
    for (S32 i = 0; i < CutsceneTocCount; i++) {
        xCutscene_InitTOC(xSTFindAssetByType('CTOC', i, &dontcaresize));
    }
    xCutscene_InitEnd();

    gCurEnv = NULL;
    for (S32 i = 0; i < s->num_base; i++) {
        xBase* b = s->base[i];
        if (b) {
            switch (b->baseType) {
            case eBaseTypeEnv:
                gCurEnv = (zEnv*)b;
                zEnvSetup(gCurEnv);
                break;
            case eBaseTypePlatform:
                zPlatform_Reset((zPlatform*)b, s);
                zPlatform_Setup((zPlatform*)b, s);
                break;
            case eBaseTypeMovePoint:
                zMovePointSetup((zMovePoint*)b, s);
                break;
            case eBaseTypePendulum:
                zPendulum_Reset((zPendulum*)b, s);
                zPendulum_Setup((zPendulum*)b, s);
                break;
            case eBaseTypeButton:
                zEntButton_Reset((zEntButton*)b, s);
                zEntButton_Setup((zEntButton*)b, s);
                break;
            case eBaseTypeStatic:
                zEntSimpleObj_Setup((zEntSimpleObj*)b);
                break;
            case eBaseTypeTrackPhysics:
                zEntSimpleObj_Setup((zEntSimpleObj*)b);
                break;
            case eBaseTypeDispatcher:
                zDispatcher_InitDep((st_ZDISPATCH_DATA*)b, s);
                break;
            case eBaseTypeEGenerator:
                zEGenerator_Setup((zEGenerator*)b, s);
                zEGenerator_Reset((zEGenerator*)b, s);
                break;
            case eBaseTypeParticleSystem:
                xParSysSetup((xParSys*)b);
                break;
            case eBaseTypeSurface:
                zSurfaceSetup((xSurface*)b);
                break;
            case eBaseTypeParticleEmitter:
                xParEmitterSetup((xParEmitter*)b);
                break;
            case eBaseTypeGroup:
                xGroupSetup((xGroup*)b);
                break;
            case eBaseTypeCameraFly:
                zCameraFly_Setup((zCameraFly*)b);
                break;
            case eBaseTypeDestructObj:
                break;
            case eBaseTypeBoulder:
                xEntBoulder_Setup((xEntBoulder*)b);
                break;
            case eBaseTypeZipLine:
                zZipLineSetup((zZipLine*)b, s);
                break;
            case eBaseTypeFreezableObject:
                ((zFreezableObject*)b)->Setup();
                break;
            case eBaseTypeBossBrain:
                ((zFXBossBrain*)b)->Setup();
                break;
            case eBaseTypeUnknown:
            case eBaseTypePickup:
            case eBaseTypeNPC:
            case eBaseTypeTeleportBox:
            case eBaseTypeBusStop:
            case eBaseTypeDiscoFloor:
            case eBaseTypeTaxi:
            case eBaseTypeHUD_text:
            case eBaseTypeVolume:
            case eBaseTypeHangable:
                break;
            }
        }
    }

    zTransient::setup();
    zFlameEmitter::setup_all();
    zSpotlight::setup_all();

    zLaserBeam::setup_all();
    zGrass::setup();
    zVent::setupAll();
    zForceFieldEffect::SceneSetup();

    zThrowableSystemAddBasicTypes();

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->SceneSetup();
    }

    for (S32 i = 0; i < s->num_base; i++) {
        if (s->base[i]) {
            switch (s->base[i]->baseType) {
            case eBaseTypeMovePoint:
                xMovePointSplineSetup((xMovePoint*)s->base[i]);
                break;
            }
        }
    }
    zLightweightManager::SceneSetup();

    zCineFXSceneSetup();

    iWaterSceneEnter(globals.currWorld);

    zParticleSetup();

    zSceneEnableVisited(s);

    xSerialTraverse(zSceneSetup_serialTraverseCB);

    zUIIncrediblesInit();

    enableScreenAdj = 0;

    zLOD_Setup(s->parameters->lodFadeDistance);

    zNPCMgr_sceneSetup();

    zHangable_SceneInit(globals.sceneCur);

    zOneLinerSystemSetup();

    S32 max_drivensort_iters = 256;
    U32 driven_swapped = 0, i, j;
    do {
        driven_swapped = 0;
        for (i = 0; i < s->num_update_base; i++) {
            xEnt* bdriven = (xEnt*)s->update_base[i];
            if ((bdriven->baseFlags & k_XBASE_IS_ENTITY) && bdriven->driver) {
                for (j = i + 1; j < s->num_update_base; j++) {
                    if (bdriven->driver == s->update_base[j]) {
                        xBase* btmp = s->update_base[i];
                        s->update_base[i] = s->update_base[j];
                        s->update_base[j] = btmp;
                        driven_swapped = 1;
                    }
                }
            }
        }

        max_drivensort_iters--;
        if (!max_drivensort_iters) {
            break;
        }
    } while (driven_swapped);

    zSceneResetLightKits();

    zEntSimpleObj** entList = (zEntSimpleObj**)&s->actEnts[s->baseCount[eBaseTypeTrigger] + s->baseCount[eBaseTypePickup]];
    U32 entCount = s->baseCount[eBaseTypeStatic];
    zReactiveSceneEnter();
    zRubbleGeneratorSceneSetup(s);
    zEntSimpleObj_MgrInit(entList, entCount);

    {
        xEnt** entList = &s->actEnts[s->baseCount[eBaseTypeTrigger] + s->baseCount[eBaseTypePickup]];
        S32 entCount = s->numActEnts - s->baseCount[eBaseTypeTrigger] - s->baseCount[eBaseTypePickup];
        S32 i, j;
        U32 k, numPrimeMovers = 0, numDriven = 0;

        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* ent = (xEnt*)s->base[i];
                ent->isCulled = 0;
            }
        }

        S32 driverCount = 0;
        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* ent = (xEnt*)s->base[i];
                if (ent->driver) {
                    if (!ent->isCulled) {
                        ent->isCulled = 2;
                        numDriven++;
                    }

                    driverCount = 0;
                    while (ent->driver) {
                        ent = ent->driver;
                        if (driverCount > 100) {
                            U32 id = ((xEnt*)s->base[i])->asset->id;
                        }
                        driverCount++;
                    }

                    if (!ent->isCulled) {
                        ent->isCulled = 1;
                        numPrimeMovers++;
                    }
                }
            }
        }

        U32 numGroups = 0;
        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && s->base[i]->baseType == eBaseTypeGroup) {
                xGroup* grp = (xGroup*)s->base[i];
                for (j = 0; j < grp->linkCount; j++) {
                    if (grp->link->srcEvent == eEventSceneBegin && grp->link->dstEvent == eEventGroupUpdateTogether) {
                        numGroups++;
                        U32 gcnt = xGroupGetCount(grp);
                        for (k = 0; k < gcnt; k++) {
                            xBase* gbase = xGroupGetItemPtr(grp, k);
                            if (gbase && (gbase->baseFlags & k_XBASE_IS_ENTITY)) {
                                xEnt* gent = (xEnt*)gbase;
                                if (gent->isCulled) {
                                    if (gent->isCulled == 1) {
                                        numPrimeMovers--;
                                    } else {
                                        numDriven--;
                                    }
                                    gent->isCulled = 0;
                                }
                            }
                        }
                    }
                }
            }
        }

        xGroup* driveGroupList = NULL;
        if (numPrimeMovers) {
            U32 currMover = 0;
            U32 allocsize = numPrimeMovers * sizeof(xGroup) + numPrimeMovers * sizeof(xGroupAsset) +
                            (numPrimeMovers + numDriven) * sizeof(xBase*);
            driveGroupList = (xGroup*)RwMallocL(allocsize, rwMEMHINTDUR_NADURATION, 4442);
            memset(driveGroupList, 0, allocsize);
            xGroupAsset* grpAssetList = (xGroupAsset*)&driveGroupList[numPrimeMovers];
            xBase** grpBaseList = (xBase**)&grpAssetList[numPrimeMovers];
            for (U32 i = 0; i < numPrimeMovers; i++) {
                driveGroupList[i].baseType = eBaseTypeGroup;
                driveGroupList[i].asset = &grpAssetList[i];
                driveGroupList[i].flg_group |= 1;
            }
            for (S32 i = 0; i < s->num_base; i++) {
                if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                    xEnt* ent = (xEnt*)s->base[i];
                    if (ent->isCulled == 1) {
                        xGroupAsset* gasset = driveGroupList[currMover].asset;
                        driveGroupList[currMover].item = grpBaseList;
                        *grpBaseList = ent;
                        grpBaseList++;
                        gasset->itemCount++;

                        for (j = 0; j < s->num_base; j++) {
                            if (s->base[j] && (s->base[j]->baseFlags & k_XBASE_IS_ENTITY)) {
                                xEnt* other = (xEnt*)s->base[j];
                                if (other->isCulled == 2) {
                                    while (other->driver) {
                                        other = other->driver;
                                    }
                                    if (ent == other) {
                                        *grpBaseList = s->base[j];
                                        grpBaseList++;
                                        gasset->itemCount++;
                                    }
                                }
                            }
                        }

                        if (gasset->itemCount > 1) {
                            numGroups++;
                        }

                        currMover++;
                    }
                }
            }

        }

        xGroup** tempGrpList = NULL;
        if (numGroups) {
            tempGrpList = (xGroup**)RwMallocL(numGroups * sizeof(xGroup*), rwMEMHINTDUR_NADURATION, 4508);
            xGroup** tempGrpCurr = tempGrpList;
            for (i = 0; i < s->num_base; i++) {
                if (s->base[i] && s->base[i]->baseType == eBaseTypeGroup) {
                    xGroup* grp = (xGroup*)s->base[i];
                    for (j = 0; j < grp->linkCount; j++) {
                        if (grp->link->srcEvent == eEventSceneBegin && grp->link->dstEvent == eEventGroupUpdateTogether) {
                            *tempGrpCurr = grp;
                            tempGrpCurr++;
                        }
                    }
                }
            }

            for (U32 i = 0; i < numPrimeMovers; i++) {
                if (driveGroupList[i].asset->itemCount > 1) {
                    *tempGrpCurr = &driveGroupList[i];
                    tempGrpCurr++;
                }
            }
        }

        globals.updateMgr = xUpdateCull_Init((void**)entList, entCount, tempGrpList, numGroups);
        globals.updateMgr->activateCB = (xUpdateCullMgrCallback)ActivateCB;
        globals.updateMgr->deactivateCB = (xUpdateCullMgrCallback)DeactivateCB;

        FloatAndVoid defaultDist, lodDist;
        defaultDist.f = xsqr(70.0f), lodDist.f = 0.0f;
        for (i = 0; i < entCount; i++) {
            zLODTable* lod = zLOD_Get(entList[i]);
            if (lod) {
                if (0.0f == lod->noRenderDist) {
                    lod = NULL;
                } else {
                    lodDist.f = xsqr(10.0f + xsqrt(lod->noRenderDist));
                }
            }
            xUpdateCull_SetCB(globals.updateMgr, entList[i], xUpdateCull_DistanceSquaredCB, lod ? lodDist.v : defaultDist.v);
        }

        if (tempGrpList) {
            RwFree(tempGrpList);
        }

        if (driveGroupList) {
            RwFree(driveGroupList);
        }

        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* ent = (xEnt*)s->base[i];
                ent->isCulled = 0;
            }
        }
    }

    xScrFxFade(&g_BLACK, &g_CLEAR, 1.0f, 0);

    zThrowableSystemFinishScenePrepare();

    xModelInstStaticAlloc = FALSE;

    zUIMgrEnableHDR(false);

    globals.cameraAIFocus = 0;

    zCheckpoint::SceneReset(s);
}

void zSceneSetObjectLightKit(xLightKit* objLightKit)
{
    if (objLightKit) {
        S32 f;
        zScene* zsc = globals.sceneCur;
        for (f = 0; f < zsc->num_base; f++) {
            if (zsc->base[f] && (zsc->base[f]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* tgtent = (xEnt*)zsc->base[f];
                if (tgtent->model) {
                    xModelSetLightKit(tgtent->model, objLightKit, 0.0f);
                }
            }
        }
    }
}

void zSceneResetLightKits()
{
    S32 i;
    zEnv* zen = globals.sceneCur->zen;
    xEnvAsset* easset = zen->easset;
    if (easset->bspLightKit) {
        globals.sceneCur->env->lightKit = (xLightKit*)xSTFindAsset(easset->bspLightKit, NULL);
    }

    if (easset->objectLightKit) {
        xLightKit* objLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit, NULL);
        zSceneSetObjectLightKit(objLightKit);
    }
    S32 lkitCount = xSTAssetCountByType('LKIT');
    for (i = 0; i < lkitCount; i++) {
        xLightKit* lkit = (xLightKit*)xSTFindAssetByType('LKIT', i, NULL);
        if (lkit->groupID) {
            xGroup* group = (xGroup*)zSceneFindObject(lkit->groupID);
            if (group) {
                U32 j;
                U32 nitam = xGroupGetCount(group);
                for (j = 0; j < nitam; j++) {
                    xBase* itamz = xGroupGetItemPtr(group, j);
                    if (itamz && (itamz->baseFlags & k_XBASE_IS_ENTITY)) {
                        xEnt* entitam = (xEnt*)itamz;
                        if (entitam->model) {
                            xModelSetLightKit(entitam->model, lkit, 0.0f);
                        }
                    }
                }
            }
        }
    }
}

S32 zSceneSetup_serialTraverseCB(U32 clientID, xSerial* xser)
{
    char uiName[16];
    S32 val = 0;

    xser->Read_b1(&val);
    if (!val) {
        return 1;
    }

    sprintf(uiName, "%s", xUtil_idtag2string(clientID));
    uiName[1] = ' ';
    strcat(uiName, " VISITED");

    xBase* UIptr = zSceneFindObject(xStrHash(uiName));
    if (UIptr) {
        UIptr->baseFlags |= k_XBASE_IS_ENABLED;
    }

    return 1;
}

#define NUM_PAUSE_TIMERS 10

F32 gSceneUpdateTime;
static xVec3 sOldPosPlayer;
static xVec3 sOldPosCamera;
static U32 sSuddenMove;

void zSceneUpdate(F32 elapsedSec)
{
    if (0.0f == elapsedSec) {
        return;
    }

    S32 i;

    S32 isPaused = zGameIsPaused();

    gSceneUpdateTime = elapsedSec;

    zScene_SetMinVSync();

    for (i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->SetEnemyIsNear(false);
    }
    zCombatSystemFrameStart();

    xOneLiner::UpdateSounds();

    if (globals.cmgr) {
        zCutsceneMgrUpdate(globals.cmgr, globals.sceneCur, elapsedSec);
    } else {
        zHud::hud_system::instance().update(elapsedSec);
    }

    if (globals.DisabledCutsceneDoneMgr) {
        zEntEvent(globals.DisabledCutsceneDoneMgr, globals.DisabledCutsceneDoneMgr, eEventDone);
        globals.DisabledCutsceneDoneMgr = NULL;
    }

    F32 apadx = 0.0f, apady = 0.0f;

    if (enableScreenAdj) {
        for (S32 i = 0; i < k_XPAD_MAX; i++) {
            if (xTRCPadIsPort(i, TRC_PadActive)) {
#if PAL
                xRegion region = xSTGetLocalizationEnum();
#endif
                if (mPad[i].pressed & k_XPAD_C) {
                    offsetx = oldOffsetx;
                    offsety = oldOffsety;
                }

                if (mPad[i].pressed & k_XPAD_B) {
                    offsetx = 0.0f;
                    offsety = 0.0f;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].analog1.x > 45.0f) {
                    apadx = mPad[i].analog1.x - 45.0f;
                    apadx = apadx > 90.0f ? 90.0f : apadx;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].analog1.x < -45.0f) {
                    apadx = 45.0f + mPad[i].analog1.x;
                    apadx = apadx < -90.0f ? -90.0f : apadx;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].analog1.y > 45.0f) {
                    apady = mPad[i].analog1.y - 45.0f;
                    apady = apady > 90.0f ? 90.0f : apady;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].analog1.y < -45.0f) {
                    apady = 45.0f + mPad[i].analog1.y;
                    apady = apady < -90.0f ? -90.0f : apady;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].on & k_XPAD_UP) {
                    offsety -= 0.001f;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].on & k_XPAD_DOWN) {
                    offsety += 0.001f;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].on & k_XPAD_LEFT) {
                    offsetx -= 0.001f;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].on & k_XPAD_RIGHT) {
                    offsetx += 0.001f;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].pressed & (k_XPAD_UP | k_XPAD_RIGHT | k_XPAD_DOWN | k_XPAD_LEFT)) {
                    xSndMgrPlay(xSndMgrGetSoundGroup("mnu4_dial_click"), 0, NULL);
                }

                offsetx += 0.00006f * apadx;
                offsety += 0.00006f * apady;

                if (offsetx > 0.2f) {
                    offsetx = 0.2f;
                }

                if (offsetx < -0.2f) {
                    offsetx = -0.2f;
                }

                if (offsety > 0.2f) {
                    offsety = 0.2f;
                }

                if (offsety < -0.2f) {
                    offsety = -0.2f;
                }
            }
        }
    }

    zScene* pScene = globals.sceneCur;
    xBase** ppBaseObjs = pScene->update_base;

    ztextbox::update_all(*pScene, elapsedSec);
    ztalkbox::update_all(*pScene, elapsedSec);
    zUIMgrUpdate(elapsedSec);

    if (!isPaused) {
        zCheatUpdate(elapsedSec);

        zInteraction_Update(elapsedSec);

        zIcon_Update(elapsedSec);

        zRubbleGeneratorUpdate(pScene, elapsedSec);
    } else {
        zCombo_Paused();
    }

    if (CURPLAYERS[0]->model) {
        if (xVec3Dist(&sOldPosPlayer, (xVec3*)&CURPLAYERS[0]->model->Mat->pos) > 5.0f ||
            xVec3Dist(&sOldPosCamera, &globals.cam->mat.pos) > 5.0f) {
            sSuddenMove = TRUE;
        } else {
            sSuddenMove = FALSE;
        }
    }

    sOldPosPlayer = *(xVec3*)&CURPLAYERS[0]->model->Mat->pos;
    sOldPosCamera = globals.cam->mat.pos;

    xUpdateCull_Update(globals.updateMgr, sSuddenMove ? 100 : 5);

    for (i = 0; i < (S32)pScene->num_update_base; i++) {
        xBase* bob = ppBaseObjs[i];

        if (!(bob->baseFlags & k_XBASE_IS_ENABLED)) {
            continue;
        }

        if (bob->baseFlags & k_XBASE_IS_UPDATE_CULLED) {
            continue;
        }

        switch (bob->baseType) {
        case eBaseTypeUIFont:
            if (((xEnt*)bob)->update) {
                ((xEnt*)bob)->update((xEnt*)bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeTrigger:
        case eBaseTypePickup:
        case eBaseTypePlatform:
        case eBaseTypeDoor:
        case eBaseTypeSavePoint:
        case eBaseTypeItem:
        case eBaseTypeStatic:
        case eBaseTypeDynamic:
        case eBaseTypePendulum:
        case eBaseTypeHangable:
        case eBaseTypeButton:
        case eBaseTypeDestructObj:
        case eBaseTypeEGenerator:
        case eBaseTypeNPC:
        case eBaseTypeBoulder:
        case eBaseTypeTeleportBox:
        case eBaseTypeFreezableObject:
            if (((xEnt*)bob)->update && !isPaused)
                ((xEnt*)bob)->update((xEnt*)bob, pScene, elapsedSec);
            break;
        case eBaseTypeTrainCar:
        {
            xEnt* ent = (xEnt*)bob;
            if (ent->update && !isPaused) {
                ent->update(ent, pScene, elapsedSec);
            }
            break;
        }
        case eBaseTypeTimer:
            if (isPaused) {
                static U32 sUITimers[NUM_PAUSE_TIMERS];
                static U32 init = FALSE;
                if (!init) {
                    for (S32 timer = 0; timer < NUM_PAUSE_TIMERS; timer++) {
                        char str[32];
                        sprintf(str, "pause_timer%d", timer);
                        sUITimers[timer] = xStrHash(str);
                    }
                    init = TRUE;
                }

                for (S32 timer = 0; timer < NUM_PAUSE_TIMERS; timer++)
                    if (bob->id == sUITimers[timer]) {
                        xTimerUpdate(bob, pScene, elapsedSec);
                        break;
                    }
            } else {
                xTimerUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeScript:
            if (!isPaused) {
                zScriptUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeFog:
            if (!isPaused) {
                xFogUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeParticleEmitter:
            if (!isPaused) {
                xParEmitterUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeParticleSystem:
            if (!isPaused && !zGameIsPaused()) {
                xParSysUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeSparkEmitter:
            if (!isPaused)
                ((zSparkEmitter*)bob)->Update(elapsedSec);
            break;
        case eBaseTypeSurface:
            if (!isPaused || ((xSurface*)bob)->type == 3)
                zSurfaceUpdate(bob, pScene, elapsedSec);
            break;
        case eBaseTypeCameraFly:
            if (!isPaused)
                zCameraFly_Update(bob, pScene, elapsedSec);
            break;
        case eBaseTypeFunctionGenerator:
            if (!isPaused) {
                xFunctionGenerator* fg = (xFunctionGenerator*)bob;
                fg->Update(elapsedSec);
            }
            break;
        }
    }

    if (CURPLAYERS[0]->Get_nearEnemy()) {
        zBulletTime_Stop();
    }

    if (!isPaused) {
        zNPCMgr_sceneTimestep(pScene, elapsedSec);
    }

    if (!isPaused) {
        zEntSimpleObj_MgrCustomUpdate(pScene, elapsedSec);
    }

    xCMupdate(elapsedSec);

    if (!isPaused) {
        xFXHighDynamicRangeUpdate(elapsedSec);

        zReactiveUpdate(elapsedSec);
        zSpotlight::update_all(elapsedSec);
        xLightUpdateAll(elapsedSec);

        zFrozoneIceUpdate(elapsedSec);
        zSmashRingUpdate(elapsedSec);
        zShrapnelEmitterUpdate(elapsedSec);
        zTransientModelUpdate(elapsedSec);
        zLaserBeam::update_all(elapsedSec);
        zHangable_Update(elapsedSec);
        zFlameEmitter::update_all(elapsedSec);
        zFrostEffect::Update(elapsedSec);
        zFrozoneBlast::Update(elapsedSec);
        zFXFreezeNPC::Update(elapsedSec);

        zSmokeUpdate(elapsedSec);
        zSplashUpdate(elapsedSec);
        zGrass::update(elapsedSec);
        zDustUpdate(elapsedSec);

        zPickup::UpdateAll(elapsedSec);
        zVent::updateAll(elapsedSec);

        iWaterUpdate(elapsedSec);

        zActionLineUpdate(elapsedSec);

        zLightningUpdate(elapsedSec);

        zShrapnel_Update(elapsedSec);

        zTransient::update(elapsedSec);

        zFXUpdate(elapsedSec);

        zLOD_Update(sSuddenMove ? 100 : 5);

        zParticleUpdate(elapsedSec);
        zParticleCustomUpdate(elapsedSec);

        xDecal::update(elapsedSec);
        xDecalUpdate(elapsedSec);

        zWaterhoseMgr::Update(elapsedSec);
        zFlameThrowerMgr::Update(elapsedSec);
        zIncrediSlamMgr::Update(elapsedSec);

        timehandler_mgr.update(elapsedSec);
        zScreenWarp::UpdateAll(elapsedSec);
        xScreenWarp::update(elapsedSec);

        xScreenFade::update_all(elapsedSec);

        zFXBossBrain::UpdateAll(elapsedSec);

        zLightweightManager::Update(elapsedSec);

        zAnimCustomUpdate();

        if (pScene->pendingPortal) {
            if (pScene->pendingPortal->passet->sceneID == SCENE_ID_MNU_START) {
                zGameStateSwitch(eGameState_Exit);
            } else {
                zGameStateSwitch(eGameState_SceneSwitch);
            }
        }
    }
}

#define NUM_CALLBACKS 2

static void (*zSceneSpecialRender_curFunc[NUM_CALLBACKS])() = { NULL, NULL };
static S32 zSceneSpecialRender_numFuncs;

static void zSceneSpecialRenderGo()
{
    if (zSceneSpecialRender_numFuncs >= 1) {
        for (S32 i = 0; i < zSceneSpecialRender_numFuncs; i++) {
            zSceneSpecialRender_curFunc[i]();
        }

        zSceneSpecialRender_numFuncs = 0;
    }
}

void zSceneRenderPreFX()
{
    zScene* s = globals.sceneCur;
    globals.currWorld = s->env->geom->world;

    if (!s->enableDrawing) {
        return;
    }

    xLightKit_Enable(NULL, globals.currWorld);

    xShadowManager_PreRender();

    if (!gGCwaterDisable) {
        zRenderState(eRenderStateGCWaterBumpGen);
        iWaterBumpGen();
    }

    zRenderState(eRenderStateSkyDomeBack);
    xSkyDome_Render();

    zRenderState(eRenderStateEnvironment);

    xLightAddLocalEnv(s->env);

    zEnvRender(s->env);
    xLightRemoveLocalEnv(s->env);

    xScene* sc = s;

    zRenderState(eRenderStateOpaqueModels);

    xLightPrepLocal();

    U32 shadowHackCase = 0;
    xEnt** entptr = &sc->actEnts[sc->numActEnts - 1];
    xEnt** entlast = &sc->actEnts[s->baseCount[eBaseTypeTrigger] + s->baseCount[eBaseTypePickup] + s->baseCount[eBaseTypeStatic]];

    xModelBucket_Begin();

    zEntSimpleObj_MgrUpdateRender(globals.currWorld, sTimeElapsed);

    zEntSimpleObj_MgrCustomRender();

    zReactiveRender();

    while (entptr >= entlast) {
        xEnt* ent = *entptr;

        if (ent->collType != k_XENT_COLLTYPE_TRIG) {
            if (ent->collType == k_XENT_COLLTYPE_PC) {
                shadowHackCase = 1;
            }
            else if (ent->render) {
                ent->render(ent);
            }
        }

        entptr--;
    }

    zNPCMgr_sceneRender();

    zRubbleGeneratorRender();
    zShrapnelEmitterRender();
    zTransientModelRender();
    zFXModelRender();
    zFXFrozoneSkis::Render();
    zFXBossBrain::EarlyRenderAll();

    zLightweightManager::Render();

    zShrapnel_Render();

    if (shadowHackCase == 1) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            CURPLAYERS[i]->render(CURPLAYERS[i]);
        }

        xLightKit_Enable(NULL, globals.currWorld);
    }

    zInteraction_RenderModels();

    xModelBucket_RenderOpaqueBegin();
    xModelBucket_RenderOpaque(-1);

    zGrass::render();
    zDustRender();

    zFXPostModelRender();

    zPickup::RenderAll();

    xModelBucket_RenderAlphaBegin();

    if (xModelBucket_RenderAny(eLAYER_PREPICKUP)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PREPICKUP);
    }

    xLightKit_Enable(NULL, globals.currWorld);

    if (xModelBucket_RenderAny(eLAYER_PRECUTSCENE)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PRECUTSCENE);
    }

    if (globals.cmgr && globals.cmgr->csn->Ready) {
        if (!globals.sceneCur->env->lightKit) {
            xLightKit* objLightKit = NULL;
            zEnv* zen = globals.sceneCur->zen;
            xEnvAsset* easset = zen->easset;
            if (easset->objectLightKit) {
                objLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit, NULL);
            }
            if (objLightKit) {
                xLightKit_Enable(objLightKit, globals.currWorld);
            }
        } else {
            xLightKit_Enable(globals.sceneCur->env->lightKit, globals.currWorld);
        }

        xCutscene_Render(globals.cmgr->csn, NULL, NULL, NULL);

        xLightKit_Enable(NULL, globals.currWorld);
    }

    if (xModelBucket_RenderAny(eLAYER_PRESHADOW)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PRESHADOW);
    }

    zSpotlight::early_render();

    xShadowManager_Render();

    xShadowSimple_Render();

    if (xModelBucket_RenderAny(eLAYER_POSTSHADOW)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_POSTSHADOW);
    }

    zRenderState(eRenderStateHDRBeginRender);
    xFXHighDynamicRangeStartRender();

    zRenderStateSetDirty(k_ZRENDERSTATE_TEXTUREADDRESS);

    zRenderState(eRenderStateSpotlight);
    xLightVolume::render_all();

    if (xModelBucket_RenderAny(eLAYER_PREDECAL)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PREDECAL);
    }

    zRenderState(eRenderStateDecal);
    xDecal::render_all();
    xDecalRender();

    if (xModelBucket_RenderAny(eLAYER_PREFX)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PREFX);
    }

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);
    zFrozoneIceRender();
    zFrostEffect::Render();

    zRenderState(eRenderStateLightning);
    zLightningRender();

    zActionLineRender();

    zRenderState(eRenderStateRibbon);
    xFXRibbon::render_all();

    zCombatSystemRenderEffects();

    xLightRenderAll();
    zSpotlight::render_all();
    zSplashRender();

    zRenderState(eRenderStateFreezingNPCs);
    zNPCMgr_sceneRenderFreezing();

    zRenderState(eRenderStateAlphaModelsExplicit);
    zFXFreezeNPC::Render();

    if (globals.cmgr && globals.cmgr->csn->Ready) {
        xModelBucket_RenderAlphaBegin();
    }

    if (xModelBucket_RenderAny(eLAYER_PREPARTICLES)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PREPARTICLES);
    }

    zRenderState(eRenderStateAlphaModels);

    zRenderState(eRenderStateEnvironment);

    xLightKit_Enable(s->env->lightKit, globals.currWorld);
    xEnvRender(s->env, true);
    xLightKit_Enable(NULL, globals.currWorld);

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    zRenderState(eRenderStateAlphaModels);
    xModelBucket_RenderAlphaLayer(eLAYER_POSTNORMAL4);

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    xLightKit_Enable(NULL, globals.currWorld);

    zInteraction_RenderIcons();

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    zRenderState(eRenderStateLaserBeam);
    zLaserBeam::render_all();
    zFlameEmitter::render_all();
    zVent::renderAll();

    zTransient::render();
    zScreenWarp::RenderAll();

    if (xModelBucket_RenderAny(eLAYER_PREPTANK)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PREPTANK);
    }

    zRenderState(eRenderStatePlayerEffects);
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->RenderEffects();
    }

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    zParticleRender();

    xPTankPoolRender();

    if (xModelBucket_RenderAny(eLAYER_PRELASTFX)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PRELASTFX);
    }

    zNPCMgr_scenePostRender();

    zRenderState(eRenderStateWaterHose);
    zWaterhoseMgr::Render();

    zRenderState(eRenderStateIncrediSlam);
    zIncrediSlamMgr::Render();
    zSmashRingRender();
    xModelBlur::render_all();
    zFXBossBrain::RenderAll();

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    if (xModelBucket_RenderAny(eLAYER_LAST)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_LAST);
    }

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    zLightweightManager::PostRender3d();
    zLightweightManager::PostRender2d();

    zSceneSpecialRenderGo();

    xModelBucket_RenderAlphaEnd();

    zForceFieldEffect::RenderAll();

    zReticle_Render();

    zRenderState(eRenderStateGlare);
    xScrFXGlareRender(globals.cam->mat);
    xScrFX_PulseGlaresRender(globals.cam->mat);
    xScrFXFullScreenGlareRender();

    zRenderState(eRenderStateScrFX);
    xScrFxRender(globals.screen->icam);
    zFXScreenRender();

    zNPCMgr_scenePostRenderCleanup();
}

static void zSceneRenderPlayerAgain()
{
    if (globals.draw_player_after_fx) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++)
            CURPLAYERS[i]->Set_wasUpdated(true);

        zRenderState(eRenderStateOpaqueModels);

        for (S32 i = 0; i < CURPLAYERS.size(); i++)
            CURPLAYERS[i]->Render();
        xLightKit_Enable(NULL, globals.currWorld);
    }
}

static void zSceneRenderPostFX()
{
    if (zGameModeGet() == eGameMode_Intro) {
        if (zGameStateGet() == eIntroState_Sony || zGameStateGet() == eIntroState_Publisher) {
            render_mem_card_no_space(bytesNeeded, availOnDisk, neededFiles, zGameStateGet() == eIntroState_Sony);
        }
    }

    if (globals.sceneCur->enableDrawing) {
        xScreenWarp::render(globals.screen->icam);

        xFXHighDynamicRangeRender(globals.screen->icam);

        zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

        xScrFxLensFlare_Render(globals.screen->icam);
    }

    zRenderState(eRenderStateScrFX);
    iScrFxBegin();

    xScrFxRenderLetterBox(globals.screen->icam);
    iScrFxEnd();

    RwCameraEndUpdate(globals.screen->icam);

    if (gGameMode != eGameMode_Game) {
        RwCameraClear(globals.screen->icam, NULL, rwCAMERACLEARZ);
    }

    RwCameraBeginUpdateWrapper(globals.screen->icam);
    zRenderState(eRenderStateFont);
    ztextbox::render_all();
    xDrawTextRender();
    ztalkbox::render_all();
    xScreenFade::render_all();

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->RenderCustomUI();
    }

    zUIMgrRender();

    eGameMode mode = (eGameMode)zGameModeGet();

    switch (mode) {
    case eGameMode_Load:
        break;
    case eGameMode_Options:
    case eGameMode_Save:
    case eGameMode_Pause:
    case eGameMode_MonsterGallery:
    case eGameMode_Game:
        zRenderState(eRenderStateHUD);

        zHud::hud_system::instance().render();
        break;
    }

    if (zGameModeGet() == eGameMode_Intro) {
        if (zGameStateGet() == eIntroState_Sony || zGameStateGet() == eIntroState_Publisher) {
            render_mem_card_no_space(bytesNeeded, availOnDisk, neededFiles, zGameStateGet() == eIntroState_Sony);
        }
    }

    xCMrender();
    xTRCRender();

    if (zGameModeGet() == eGameMode_Intro) {
        if (zGameStateGet() == eIntroState_License) {
            xScrFxDrawScreenSizeRectangle();
        }
    }

    model_poly_count_helper();
}

void zSceneRender()
{
    xDebugRenderLoopStart();

    zRenderStateBegin();

    if (globals.sceneCur->enableDrawing) {
        zSceneRenderPreFX();
    }

    iDrawSetDisplayOffset(offsetx, offsety);

    if (globals.sceneCur->enableDrawing) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            if (CURPLAYERS[i]->Get_wasRendered()) {
                zSceneRenderPlayerAgain();
                break;
            }
        }
    }

    zSceneRenderPostFX();

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i]->WasRendered()) {
            CURPLAYERS[i]->PostRenderCleanup();
        }
    }

    xDebugRenderLoopEnd();
}

struct IDBasePair
{
    U32 id;
    xBase* base;
};

static IDBasePair* scobj_idbps;
static S32 scobj_size = -1;
static S32 nidbps = -1;

static void zSceneObjHashtableInit(S32 nobj)
{
    scobj_idbps = (IDBasePair*)xMEMALLOC(nobj * sizeof(IDBasePair), 0);
    memset(scobj_idbps, 0, nobj * 8);

    scobj_size = nobj;
    nidbps = 0;
}

static void zSceneObjHashtableExit()
{
    scobj_idbps = NULL;
    scobj_size = -1;
    nidbps = -1;
}

static S32 zSceneObjHashtableUsage() { return nidbps; }

void zSceneObjHashtableAdd(U32 id, xBase* base)
{
    S32 k = id & (scobj_size - 1);
    S32 chkd = 0;
    while (chkd < scobj_size) {
        IDBasePair* idbp = &scobj_idbps[k];
        if (!idbp->id) {
            idbp->id = id;
            idbp->base = base;
            nidbps++;
            return;
        }

        if (++k == scobj_size) {
            k = 0;
        }

        chkd++;
    }

}

static xBase* zSceneObjHashtableGet(U32 id)
{
    S32 k = id & (scobj_size - 1);
    S32 chkd = 0;
    while (chkd < scobj_size) {
        IDBasePair* idbp = &scobj_idbps[k];
        if (idbp->id == id) {
            return idbp->base;
        }
        if (!idbp->id) {
            return NULL;
        }

        if (++k == scobj_size) {
            k = 0;
        }

        chkd++;
    }

    return NULL;
}

xBase* zSceneFindObject(U32 gameID)
{
    return zSceneObjHashtableGet(gameID);
}

char* zSceneGetName(U32 gameID)
{
    xBase* b = zSceneFindObject(gameID);
    if (b) {
        return zSceneGetName(b);
    }

    const char* n = xSTAssetName(gameID);
    if (n) {
        return (char*)n;
    }

    return "";
}

char* zSceneGetName(xBase* b)
{
    if (b) {
        const char* n = xSTAssetName(b->id);
        if (n) {
            return (char*)n;
        }
    }

    return "";
}

void zSceneForAllBase(zSceneCallback func, void* data)
{
    zScene* s = globals.sceneCur;

    if (s) {
        for (U16 i = 0; i < s->num_base; i++) {
            if (!func(s->base[i], s, data)) {
                break;
            }
        }
    }
}

void zSceneForAllBase(zSceneCallback func, S32 baseType, void* data)
{
    zScene* s = globals.sceneCur;
    if (s) {
        for (U16 i = 0; i < s->num_base; i++) {
            if (baseType == s->base[i]->baseType) {
                if (!func(s->base[i], s, data)) {
                    break;
                }
            }
        }
    }
}

static xBase* zSceneExitSoundIteratorCB(xBase* b, zScene*, void*)
{
    xSndMgrStopChildren((xEnt*)b);
    return b;
}

void zSceneMemLvlChkCB()
{
}

U32 zSceneLeavingLevel()
{
    char c;
    char d;
    char current[4] = { 0 };
    char dest[4] = { 0 };
    strncpy(current, xStrupr(xUtil_idtag2string(globals.sceneCur->sceneID, 0)), 4);
    strncpy(dest, xStrupr(xUtil_idtag2string(globals.sceneCur->pendingPortal->passet->sceneID, 0)), 4);
    c = current[0];
    d = dest[0];
    if (c == d) {
        return FALSE;
    }

    return TRUE;
}

const char* zSceneGetLevelName(U32 sceneID)
{
    S32 world, task;

    zDispatcher_FindWorldTask(sceneID, world, task);

    char c1 = sceneID >> 24;
    char c2 = (sceneID >> 16) & 0xFF;
    char c3 = (sceneID >> 8) & 0xFF;
    char c4 = sceneID & 0xFF;
    char name[32];
    sprintf(name, "UI TXT SCENE %c%c%c%c", c1, c2, c3, c4);
    const char* text = xTextFindString(name, NULL);
    if (text)
        return text;
    return "????";
}

const char* zSceneGetAreaName(U32 sceneID)
{
    S32 world, task;

    zDispatcher_FindWorldTask(sceneID, world, task);

    if (world > 0 && task > 0) {
        char name[32];

        sprintf(name, "TASK TXT %d-%d", world, task);
        const char* text = xTextFindString(name, NULL);
        if (text)
            return text;
    }

    return "????";
}

U32 zSceneGetLevelIndex()
{
    S32 world, task;

    zDispatcher_FindWorldTask(globals.sceneCur->sceneID, world, task);
    return world > 0 ? world - 1 : 0;
}

U32 zSceneCalcProgress()
{
    return zUIIncrediblesGetGameProgress();
}

void zScene_UpdateFlyToInterface(F32 dt)
{
    zPickup::UpdateFlyToInterfaceAll(dt);
}

void zSceneCardCheckStartup_set(S32 needed, S32 available, S32 files)
{
    bytesNeeded = needed;
    availOnDisk = available;
    neededFiles = files;
}

void zSceneEnableVisited(zScene* s)
{
    U32 uiNameID;
    char uiName[64];
    const char* sceneName;

    sceneName = xUtil_idtag2string(s->sceneID, 0);
    strcpy(uiName, sceneName);

    uiName[1] = ' ';
    strcat(uiName, " VISITED");
    uiNameID = xStrHash(uiName);
    for (S32 i = 0; i < s->num_base; i++)
        if (s->base[i] && s->base[i]->baseType == eBaseTypeUI) {
            if (uiNameID == s->base[i]->id)
                s->base[i]->baseFlags |= k_XBASE_IS_ENABLED;
        }
}

void zSceneEnableScreenAdj(U32 enable)
{
    enableScreenAdj = enable;
}

void zSceneSetOldScreenAdj()
{
    oldOffsetx = offsetx;
    oldOffsety = offsety;
}

void zScene_ScreenAdjustMode_SetMenuOffset()
{
    menuOldOffsetx = offsetx;
    menuOldOffsety = offsety;
}

bool zScene_ScreenAdjustMode_WasAdjusted()
{
    return !(menuOldOffsetx == offsetx && menuOldOffsety == offsety);
}

void zScene_ScreenAdjustMode_GetMenuOffset()
{
    offsetx = menuOldOffsetx;
    offsety = menuOldOffsety;
}

void zSceneResetScreenAdj()
{
    zScene_ScreenAdjustMode_GetMenuOffset();
}

U32 zScene_ScreenAdjustMode() { return enableScreenAdj; }

#define HIP_ASSET_VERSION 0xA000F

bool zSceneLoadPackFile(U32 id, S32 options, bool noLocalized, const char* filename)
{
    sLoadingPackFile = true;

    S32 versionNumber;
    if (filename)
        versionNumber = xSTPreLoadScene(id, NULL, options, 0x10, filename);
    else
        versionNumber = xSTPreLoadScene(id, NULL, options, 0, NULL);

    if (!versionNumber && (options & XST_OPTS_MASKHH)) {
        sLoadingPackFile = false;
        return false;
    }

    xSTQueueSceneAssets(id, options);

    F32 pdone;

    while ((pdone = xSTLoadStep(id)) < 1.0f) {
    }

    xSTDisconnect(id, options);

    if (!noLocalized && (options & XST_OPTS_MASKHH) == XST_OPTS_HIP) {
        S32 versionNumber;
        char buffer[256];
        if (filename) {
            char* token = strtok((char*)filename, ".");
            if (token)
                sprintf(buffer, "%s%s.HIP", token, xSTGetLocalizationCode());
            else
                sprintf(buffer, "%s%s.HIP", filename, xSTGetLocalizationCode());
            versionNumber = xSTPreLoadScene(id, NULL, XST_OPTS_LOCAL, 0x10, buffer);
        } else {
            versionNumber = xSTPreLoadScene(id, NULL, XST_OPTS_LOCAL, 0, NULL);
        }

        if (versionNumber >= HIP_ASSET_VERSION) {
            xSTQueueSceneAssets(id, XST_OPTS_LOCAL);

            F32 pdone;

            while ((pdone = xSTLoadStep(id)) < 1.0f) {
            }

            xSTDisconnect(id, XST_OPTS_LOCAL);
        }
    }

    sLoadingPackFile = false;
    return true;
}
