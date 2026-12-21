#include "xCommon.h"
#include "zAssetTypes.h"

#include "iAsync.h"
#include "iModel.h"
#include "xAnim.h"
#include "xAnimAsset.h"
#include "xFX.h"
#include "xGlobals.h"
#include "xHud.h"
#include "xJSP.h"
#include "xLightKit.h"
#include "xMorph.h"
#include "xMovePoint.h"
#include "xNavigationMeshAsset.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "xSplineAsset.h"
#include "xstransvc.h"
#include "xString.h"
#include "xSubTitles.h"
#include "zAnimFx.h"
#include "zBase.h"
#include "zCutsceneMgr.h"
#include "zEnv.h"
#include "zGlobals.h"
#include "zNPC.h"
#include "zNPCCommon.h"
#include "zNPCMgr.h"
#include "zNPCMgrpv.h"
#include "zNPCTypes.h"
#include "zPlatform.h"
#include "zPlayer.h"
#include "zScene.h"

#include "decomp.h"

#include <stdio.h>
#include <string.h>

struct BrainTableEntry
{
    const char* name;
    en_npctyp type;
    U32 id;
};

typedef xAnimTable*(*AnimTableConstructor)(); // GUESSED NAME

static void* Model_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
static void* Navigation_Mesh_Read(void*, U32, void* indata, U32 insize, U32* outsize);
static void Model_Unload(void* userdata, U32);
static void* BSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
static void BSP_Unload(void* userdata, U32);
static void* JSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
static void JSP_Unload(void* userdata, U32);
static void* ATBL_Read(void*, U32 assetid, void* indata, U32, U32* outsize);
static void Anim_Unload(void* userdata, U32);
static void LightKit_Unload(void* userdata, U32);
static xAnimTable* Anim_ATBL_getTable(AnimTableConstructor func);
static void MovePoint_Unload(void* userdata, U32);

static PKRAssetType assetTypeHandlers[] = {
    { 'BSP ', 0, 0, BSP_Read, NULL, NULL, NULL, NULL, BSP_Unload, NULL },
    { 'JSP ', 0, 0, JSP_Read, NULL, NULL, NULL, NULL, JSP_Unload, NULL },
    { 'TXD ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MODL', 0, 0, Model_Read, NULL, NULL, NULL, NULL, Model_Unload, NULL },
    { 'ANIM', 0, 0, NULL, NULL, NULL, NULL, NULL, Anim_Unload, NULL },
    { 'RWTX', 0, 0, RWTX_Read, NULL, NULL, NULL, NULL, TextureRW3_Unload, NULL },
    { 'LKIT', 0, 0, NULL, NULL, NULL, NULL, NULL, LightKit_Unload, NULL },
    { 'CAM ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CCRV', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PLYR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'NPC ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ITEM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PKUP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TRIG', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SDF ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TEX ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TXT ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ENV ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ATBL', 0, 0, ATBL_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MINF', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PICK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PLAT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PEND', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MRKR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MVPT', 0, 0, NULL, NULL, NULL, NULL, NULL, MovePoint_Unload, NULL },
    { 'TIMR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CNTR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PORT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SND ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SNDS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'GRUP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MPHT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SFX ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SNDI', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'HANG', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SIMP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'BUTN', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SURF', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DSTR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'BOUL', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MAPR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'GUST', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'VOLU', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'UI  ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'UIFT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TEXT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'COND', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DPAT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PRJT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'LOBM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'FOG ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'LITE', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PARE', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PARS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CSN ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CTOC', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CSNM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'EGEN', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ALST', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'RAW ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'LODT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SHDW', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DYNA', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'VIL ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'VILP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'COLL', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PARP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PIPT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DSCO', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'JAW ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SHRP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'FLY ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TRCK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ZLIN', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DUPC', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SLID', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'NGMS', 0, 0, Navigation_Mesh_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ARNA', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CRDT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ATKT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ONEL', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SGRP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SPLN', 0, 0, Spline_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'NPCS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SDFX', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'UIM ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DEST', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SSET', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SCRP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PGRS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TEXS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CSSS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SPLP', 0, 0, zAsset::spline_path::init, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SUBT', 0, 0, xSubTitlesRead, NULL, NULL, NULL, NULL, xSubTitlesUnloaded, NULL },
    { 'GRSM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TRWT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'RANM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TPIK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'WIRE', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'BINK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 0 }
};

BrainTableEntry g_brainTable[] = {
    { "NPC_TYPE_UNKNOWN", NPC_TYPE_UNKNOWN, 0 },
    { "NPC_TYPE_HUMANOID", NPC_TYPE_HUMANOID, 0 },
    { "NPC_TYPE_RAT", NPC_TYPE_RAT, 0 },
    { "NPC_TYPE_CHICKEN", NPC_TYPE_CHICKEN, 0 },
    { "NPC_TYPE_DRILLER", NPC_TYPE_DRILLER, 0 },
    { "NPC_TYPE_SHOOTER", NPC_TYPE_SHOOTER, 0 },
    { "NPC_TYPE_BOMBER", NPC_TYPE_BOMBER, 0 },
    { "NPC_TYPE_ROBOTTANK", NPC_TYPE_ROBOTTANK, 0 },
    { "NPC_TYPE_ENFORCER", NPC_TYPE_ENFORCER, 0 },
    { "NPC_TYPE_SCIENTIST", NPC_TYPE_SCIENTIST, 0 },
    { "NPC_TYPE_BOSSUNDERMINERDRILL", NPC_TYPE_BOSSUNDERMINERDRILL, 0 },
    { "NPC_TYPE_BOSSUNDERMINERUM", NPC_TYPE_BOSSUNDERMINERUM, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT", PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT, 0 },
    { "PLAYER_TYPE_FROZONE", PLAYER_TYPE_FROZONE, 0 }
};

en_npctyp GetBrainID(U32 brainNameHash, U32 assetid)
{
    static bool initialized = false;
    if (!initialized) {
        initialized = true;
        for (S32 i = 0; i < (S32)ARRAY_LENGTH(g_brainTable); i++)
            g_brainTable[i].id = xStrHash(g_brainTable[i].name);
    }

    for (S32 i = 0; i < (S32)ARRAY_LENGTH(g_brainTable); i++) {
        if (brainNameHash == g_brainTable[i].id) {
            return g_brainTable[i].type;
        }
    }

    return NPC_TYPE_UNKNOWN;
}

DECOMP_FORCEACTIVE("<unknown>")

void zAssetStartup()
{
    xSTStartup(assetTypeHandlers);
}
void zAssetShutdown()
{
    xSTShutdown();
}

static void* Model_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    if (!indata) {
        return NULL;
    }

    RpAtomic* model = iModelFileNew(indata, insize);
    *outsize = sizeof(RpAtomic);

    iAsyncLockRW();
    RpClump* pClump = RpAtomicGetClump(model);
    RwFrame* pRootFrame = RpClumpGetFrame(pClump);
    RwFrameSetIdentity(pRootFrame);
    iAsyncUnlockRW();

    return model;
}

void* Spline_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    xNurbs* nurbs = (xNurbs*)indata;
    *outsize = insize;
    nurbs->control = (xVec3*)(nurbs + 1);
    nurbs->knot = (F32*)(nurbs->control + nurbs->controlMaxIndex + 1);
    return nurbs;
}

template <int align>
inline void advance_to_type_size(void*& packed_mem_addr)
{
    packed_mem_addr = (void*)(((U32)packed_mem_addr + align - 1) & ~(align - 1));
}

template <class T, int align>
inline T* get_next_packed_mem(void*& packed_mem_addr, S32 array_len)
{
    if (array_len == 0) {
        return NULL;
    }

    advance_to_type_size<align>(packed_mem_addr);
    T* ret = (T*)packed_mem_addr;
    packed_mem_addr = ret + array_len;
    return ret;
}

static void* Navigation_Mesh_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    xNavigationMeshAsset* meshAsset = get_next_packed_mem<xNavigationMeshAsset, 4>(indata, 1);

    meshAsset->subMeshes = get_next_packed_mem<xNavigationMeshAssetSubMesh, 4>(indata,
                                                                               meshAsset->numSubMeshes);

    for (S32 m = 0; m < meshAsset->numSubMeshes; m++) {
        xNavigationMeshAssetSubMesh* sub_mesh = &meshAsset->subMeshes[m];
        S32 portal_lookup_size = (xsqr(sub_mesh->numTriangles) + 3) >> 2;
        sub_mesh->portalLookup = get_next_packed_mem<U8, 1>(indata, portal_lookup_size);
        sub_mesh->portal = get_next_packed_mem<U8, 1>(indata, sub_mesh->numTriangles * 3);
        sub_mesh->edgeShift = get_next_packed_mem<F32, 4>(indata, sub_mesh->numTriangles * 3);
        sub_mesh->exits = get_next_packed_mem<xNavigationMeshAssetSubMesh::Exit, 4>(indata,
                                                                                    sub_mesh->numExits);
        sub_mesh->vertices = get_next_packed_mem<xVec3, 4>(indata, sub_mesh->numVertices);
        sub_mesh->triangles = get_next_packed_mem<xNavigationMeshAssetSubMesh::Triangle, 4>(indata,
                                                                                            sub_mesh->numTriangles);
        sub_mesh->objects = get_next_packed_mem<U32, 4>(indata, sub_mesh->numObjects);
        sub_mesh->levelTwoRouteExits = get_next_packed_mem<U8, 1>(indata, meshAsset->numSubMeshes);
    }

    meshAsset->Init();
    *outsize = insize;
    return meshAsset;
}

void* zAsset::spline_path::init(void*, U32, void* indata, U32 insize, U32* outsize)
{
    *outsize = insize;
    spline_path* path = (spline_path*)indata;
    path->spline = (xNurbs*)xSTFindAsset(path->spline_id);
    path->used = 0;

    U32* forward_ids = (U32*)(path + 1);
    U32* backward_ids = forward_ids + path->forwards_count;
    path->forward_paths = (spline_path**)(path + 1);
    path->backward_paths = path->forward_paths + path->forwards_count;

    for (S32 i = 0; i < path->forwards_count; i++) {
        path->forward_paths[i] = (spline_path*)xSTFindAsset(forward_ids[i]);
    }

    for (S32 i = 0; i < path->backwards_count; i++) {
        path->backward_paths[i] = (spline_path*)xSTFindAsset(backward_ids[i]);
    }

    return path;
}

static void Model_Unload(void* userdata, U32)
{
    if (userdata)
        iModelUnload((RpAtomic*)userdata);
}

static void* BSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    printf("BSP_Read BEGIN\n");

    RwStream* stream;
    RwMemory rwmem = { 0 };

    rwmem.start = (RwUInt8*)indata;
    rwmem.length = insize;

    stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &rwmem);
    if (!stream) {
        printf("BSP_Read RwStreamOpen failed\n");
    }

    if (!RwStreamFindChunk(stream, rwID_WORLD, NULL, NULL)) {
        printf("BSP_Read RwStreamFindChunk failed\n");
        RwChunkHeaderInfo chunkHeaderInfo;
        RwStreamReadChunkHeaderInfo(stream, &chunkHeaderInfo);
        *outsize = 0;
        return NULL;
    }

    RpWorld* bsp = RpWorldStreamRead(stream);
    if (!bsp) {
        printf("BSP_Read RpWorldStreamRead failed\n");
    }

    RwStreamClose(stream, NULL);
    *outsize = sizeof(RpWorld*);

    printf("BSP_Read END %d\n", *outsize);
    return bsp;
}

static void BSP_Unload(void* userdata, U32)
{
    xEnvFree(globals.sceneCur->env);
}

static xJSPHeader sDummyEmptyJSP;
static xJSPHeader* sTempJSP;

static void* JSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    xJSPHeader* retjsp = &sDummyEmptyJSP;
    *outsize = sizeof(xJSPHeader);

    xJSP_MultiStreamRead(indata, insize, &sTempJSP, assetid);
    if (sTempJSP->jspNodeList) {
        retjsp = sTempJSP;
        sTempJSP = NULL;
        *outsize = sizeof(xJSPHeader*);
    }

    return retjsp;
}

static void JSP_Unload(void* userdata, U32)
{
    if (userdata != &sDummyEmptyJSP)
        xJSP_Destroy((xJSPHeader*)userdata);
}

static RwTexture* TexCB(RwTexture* texture, void* data)
{
    RwTexture** texFound = (RwTexture**)data;
    if (!*texFound) {
        *texFound = texture;
    }
    return texture;
}

void* RWTX_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    RwTexDictionary* txd;
    RwMemory rwmem;
    RwStream* stream;
    RwTexture* tex = NULL;

    iAsyncLockRWSentry rw_sentry;

    if (insize) {
        rwmem.start = (RwUInt8*)indata;
        rwmem.length = insize;
        stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &rwmem);
        if (!stream) {
            goto failed;
        }

        if (!RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
            RwError error;
            RwErrorGet(&error);
            RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL);
            RwStreamClose(stream, NULL);
            goto failed;
        }

        txd = RwTexDictionaryStreamRead(stream);
        RwStreamClose(stream, NULL);
        if (!txd) {
            goto failed;
        }

        RwTexDictionaryForAllTextures(txd, TexCB, &tex);
        if (!tex) {
            RwTexDictionaryDestroy(txd);
            goto failed;
        }

        RwTexDictionaryRemoveTexture(tex);
        RwTexDictionaryDestroy(txd);
        RwTextureAddRef(tex);
        RwTextureSetFilterMode(tex, rwFILTERLINEARMIPLINEAR);
        *outsize = sizeof(RwTexture);
        return tex;
    }
failed:
    *outsize = insize;
    return NULL;
}

void TextureRW3_Unload(void* userdata, U32)
{
    RwTexture* tex = (RwTexture*)userdata;
    if (tex) {
        tex->refCount = 1;
        RwTextureDestroy(tex);
    }
}

static AnimTableConstructor tableFuncList[] = { NULL };

static U32 dummyEffectCB(U32, xAnimActiveEffect*, xAnimSingle*, void*)
{
    return 0;
}
static U32 soundEffectCB(U32 cbenum, xAnimActiveEffect* acteffect, xAnimSingle*, void* object)
{
    U32 sndhandle = 0;
    xEnt* ent_tmp = NULL;

    if (cbenum == AnimEffectCB_Start) {
        if (xrand_RandomChoice(100) < acteffect->Effect->Probability) {
            zAnimFxSoundGroup* snd = (zAnimFxSoundGroup*)(acteffect->Effect + 1);
            ent_tmp = (xEnt*)object;
            if (ent_tmp && ent_tmp->baseType == eBaseTypeNPC) {
                zNPC::zNPCBase* npc = (zNPC::zNPCBase*)ent_tmp;
                sndhandle = npc->play_sound(snd);
            } else {
                xEnt* EntObject = (xEnt*)object;
                sndhandle = xSndMgrPlay(xSndMgrGetSoundGroup(snd->ID), xSnd_FOLLOW, NULL, NULL, EntObject);
            }
        }
    }
    if (cbenum == AnimEffectCB_End) {
        xSndMgrStop(acteffect->SndHandle);
    }

    return sndhandle;
}

static xAnimEffectCallback effectFuncList[] = { dummyEffectCB, soundEffectCB, soundEffectCB };

static void* FindAssetCB(U32 ID, char*)
{
    U32 size;
    return xSTFindAsset(ID, &size);
}
static void* ATBL_Read(void*, U32 assetid, void* indata, U32, U32* outsize)
{
    U32 i, j, tmpsize;
    xAnimTable* table;
    xAnimState* astate;

    U8* zaBytes = (U8*)indata;
    xAnimAssetTable* zaTbl = (xAnimAssetTable*)indata;
    void** zaRaw = (void**)(zaTbl + 1);
    xAnimAssetFile* zaFile = (xAnimAssetFile*)(zaRaw + zaTbl->NumRaw);
    xAnimAssetState* zaState = (xAnimAssetState*)(zaFile + zaTbl->NumFiles);

    for (i = 0; i < zaTbl->NumRaw; i++) {
        zaRaw[i] = xSTFindAsset((U32)zaRaw[i], &tmpsize);
    }

    for (i = 0; i < zaTbl->NumRaw; i++) {
        if (!zaRaw[i]) {
            for (j = 0; j < zaTbl->NumRaw; j++) {
                if (zaRaw[j]) {
                    zaRaw[i] = zaRaw[j];
                    break;
                }
            }
        }
    }

    for (i = 0; i < zaTbl->NumRaw; i++) {
        if (*(U32*)zaRaw[i] == IDTAG('Q','S','P','M')) {
            xMorphSeqSetup(zaRaw[i], FindAssetCB);
        }
    }

    for (i = 0; i < zaTbl->NumFiles; i++) {
        zaFile[i].RawData = (void**)(zaBytes + (U32)zaFile[i].RawData);
        S32 k;
        S32 num_raw_data = zaFile[i].NumAnims[0] * zaFile[i].NumAnims[1];
        for (k = 0; k < num_raw_data; k++) {
            zaFile[i].RawData[k] = zaRaw[(U32)zaFile[i].RawData[k]];
        }
    }

    xAnimFile** fList = (xAnimFile**)zaFile;
    for (i = 0; i < zaTbl->NumFiles; i++) {
        const char* animation_name = "";
        fList[i] = xAnimFileNewBilinear(zaFile[i].RawData, animation_name, 0,
                                        zaFile[i].FileFlags, NULL, zaFile[i].NumAnims[0], zaFile[i].NumAnims[1]);
        if (zaFile[i].TimeOffset >= 0.0f) {
            xAnimFileSetTime(fList[i], zaFile[i].Duration, zaFile[i].TimeOffset);
        }
    }

    AnimTableConstructor constructor = NULL;
    if (zaTbl->ConstructFunc < ARRAY_LENGTH(tableFuncList)) {
        constructor = tableFuncList[zaTbl->ConstructFunc];
    }

    gxAnimUseGrowAlloc = 1;
    if (!constructor) {
        en_npctyp brainType = GetBrainID(zaTbl->ConstructFunc, assetid);

        static zPlayer* player = NULL;

        switch (brainType) {
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT:
        {
            zPlayer* newPlayer = CURPLAYERS.GetMrI();
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = 0;
            break;
        }
        case PLAYER_TYPE_FROZONE:
        {
            zPlayer* newPlayer = CURPLAYERS.GetFrozone();
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = 1;
            break;
        }
        default:
            table = zNPCMgrSelf()->CreateAnimTable(brainType);
        }
    } else {
        table = Anim_ATBL_getTable(constructor);
    }

    for (i = 0; table && i < zaTbl->NumStates; i++) {
        astate = xAnimTableAddFileID(table, fList[zaState[i].FileIndex], zaState[i].StateID, zaState[i].SubStateID,
                                     zaState[i].SubStateCount);
        if (!astate) {
            continue;
        }

        astate->Speed = zaState[i].Speed;
    }

    if (table) {
        xAnimFile* foundFile = NULL;
        astate = table->StateList;
        while (astate) {
            if (!foundFile && astate->Data)
                foundFile = astate->Data;
            astate = astate->Next;
        }

        astate = table->StateList;
        while (astate) {
            if (!astate->Data) {
                astate->Data = foundFile;
                astate->UserFlags |= 0x40000000;
            }
            astate = astate->Next;
        }
    }

    astate = table ? table->StateList : NULL;
    while (astate) {
        if (astate->MultiFile) {
            xAnimState* endState = NULL;
            xAnimFile* endPose = NULL;
            if (astate->Default) {
                endState = astate->Default->T->Dest;
            }
            for (U32 i = 0; i < astate->MultiFile->Count; i++) {
                endPose = NULL;
                xAnimFile* file = astate->MultiFile->Files[i].File;
                if (endState) {
                    if (endState->MultiFile) {
                        for (U32 j = 0; j < endState->MultiFile->Count; j++) {
                            if (astate->MultiFile->Files[i].ID == endState->MultiFile->Files[j].ID) {
                                endPose = endState->MultiFile->Files[j].File;
                                break;
                            }
                        }
                    } else {
                        endPose = endState->Data;
                    }
                }
                if (file->FileFlags & (AnimFile_PhysicsX | AnimFile_PhysicsY | AnimFile_PhysicsZ | AnimFile_PhysicsYaw)) {
                    xAnimCalcPhysicsData(file, endPose);
                }
            }
        } else if (astate->Data->FileFlags & (AnimFile_PhysicsX | AnimFile_PhysicsY | AnimFile_PhysicsZ | AnimFile_PhysicsYaw)) {
            xAnimFile* endPose = NULL;
            if (astate->Default) {
                endPose = astate->Default->T->Dest->Data;
            }
            xAnimCalcPhysicsData(astate->Data, endPose);
        }

        astate = astate->Next;
    }

    for (i = 0; i < zaTbl->NumStates; i++) {
        if (!zaState[i].EffectCount)
            continue;
        xAnimState* state = xAnimTableGetStateID(table, zaState[i].StateID);
        xAnimAssetEffect* zaEffect = (xAnimAssetEffect*)(zaBytes + zaState[i].EffectOffset);

        if (state)
            for (j = 0; j < zaState[i].EffectCount; j++) {
                xAnimEffect* effect = xAnimStateNewEffect(state, zaEffect->Flags, zaEffect->Probability,
                                                          zaEffect->StartTime, zaEffect->EndTime,
                                                          effectFuncList[zaEffect->EffectType],
                                                          zaEffect->UserDataSize);
                memcpy(effect + 1, zaEffect + 1, zaEffect->UserDataSize);
                zaEffect = (xAnimAssetEffect*)((U8*)zaEffect + zaEffect->UserDataSize + sizeof(xAnimAssetEffect));
            }
    }

    gxAnimUseGrowAlloc = 0;
    *outsize = sizeof(xAnimTable);
    return table;
}

static void Anim_Unload(void* userdata, U32)
{
}

static void LightKit_Unload(void* userdata, U32)
{
    xLightKit* lkit = (xLightKit*)userdata;
    xLightKit_Destroy(lkit);
}

static xAnimTable* Anim_ATBL_getTable(AnimTableConstructor func)
{
    xAnimTable* table = NULL;
    table = func();
    return table;
}

static void MovePoint_Unload(void* userdata, U32)
{
    xMovePointSplineDestroy((xMovePoint*)userdata);
}
