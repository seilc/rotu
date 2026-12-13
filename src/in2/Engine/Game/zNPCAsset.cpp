#include "xCommon.h"
#include "zNPCAsset.h"

#include "xordarray.h"
#include "xPad.h"
#include "xstransvc.h"
#include "xString.h"
#include "zNPC.h"
#include "zNPCAssetBomber.h"
#include "zNPCAssetBossUnderminerDrill.h"
#include "zNPCAssetBossUnderminerUM.h"
#include "zNPCAssetChicken.h"
#include "zNPCAssetDriller.h"
#include "zNPCAssetEnforcer.h"
#include "zNPCAssetGroundShooter.h"
#include "zNPCAssetMelee.h"
#include "zNPCAssetRat.h"
#include "zNPCAssetRobotTank.h"
#include "zNPCAssetScientist.h"
#include "zNPCMgr.h"
#include "zNPCTypes.h"
#include "zScene.h"

#include <stdio.h>

struct DynNPCInfo
{
    en_npctyp npcType;
    const char* nam_npcAssetType;
    S32 (*fun_dynAssetValidate)(const xDynAsset*, U32);
    xBase* (*fun_npcCreate)(const xDynAsset*, U32);
    U32 hash_npcAssetType;
};

// GUESSED NAME
#define NPC_VALIDATOR(name, T)                                                                    \
static S32 Valid##name(const xDynAsset* dynAsset, U32 dynAssetSize)                               \
{                                                                                                 \
    char fullName[256];                                                                           \
    sprintf(fullName, "Enemy:IN2:%s", #name);                                                     \
    return dynAsset->version == T::VERSION;                                                       \
}

NPC_VALIDATOR(Chicken, zNPCAssetChicken)
NPC_VALIDATOR(Rat, zNPCAssetRat)
NPC_VALIDATOR(Humanoid, zNPCAssetMelee)
NPC_VALIDATOR(Driller, zNPCAssetDriller)
NPC_VALIDATOR(Enforcer, zNPCAssetEnforcer)
NPC_VALIDATOR(Shooter, zNPCAssetGroundShooter)
NPC_VALIDATOR(RobotTank, zNPCAssetRobotTank)
NPC_VALIDATOR(Bomber, zNPCAssetBomber)
NPC_VALIDATOR(Scientist, zNPCAssetScientist)
NPC_VALIDATOR(BossUnderminerDrill, zNPCAssetBossUnderminerDrill)
NPC_VALIDATOR(BossUnderminerUM, zNPCAssetBossUnderminerUM)

static xBase* MakeNPCGeneric(const xDynAsset* dynAsset, U32 dynAssetSize);

static DynNPCInfo g_DynNPCInfo[] = {
    { NPC_TYPE_HUMANOID, "Enemy:IN2:Humanoid", ValidHumanoid, MakeNPCGeneric, 0 },
    { NPC_TYPE_RAT, "Enemy:IN2:Rat", ValidRat, MakeNPCGeneric, 0 },
    { NPC_TYPE_CHICKEN, "Enemy:IN2:Chicken", ValidChicken, MakeNPCGeneric, 0 },
    { NPC_TYPE_DRILLER, "Enemy:IN2:Driller", ValidDriller, MakeNPCGeneric, 0 },
    { NPC_TYPE_SHOOTER, "Enemy:IN2:Shooter", ValidShooter, MakeNPCGeneric, 0 },
    { NPC_TYPE_BOMBER, "Enemy:IN2:Bomber", ValidBomber, MakeNPCGeneric, 0 },
    { NPC_TYPE_ROBOTTANK, "Enemy:IN2:RobotTank", ValidRobotTank, MakeNPCGeneric, 0 },
    { NPC_TYPE_ENFORCER, "Enemy:IN2:Enforcer", ValidEnforcer, MakeNPCGeneric, 0 },
    { NPC_TYPE_SCIENTIST, "Enemy:IN2:Scientist", ValidScientist, MakeNPCGeneric, 0 },
    { NPC_TYPE_BOSSUNDERMINERDRILL, "Enemy:IN2:BossUnderminerDrill", ValidBossUnderminerDrill, MakeNPCGeneric, 0 },
    { NPC_TYPE_BOSSUNDERMINERUM, "Enemy:IN2:BossUnderminerUM", ValidBossUnderminerUM, MakeNPCGeneric, 0 },
    { NPC_TYPE_UNKNOWN, NULL, NULL, NULL, 0 },
};

static xBase* MakeNPCGeneric(const xDynAsset* dynAsset, U32 dynAssetSize)
{
    size_t size_expected = 0;
    zNPCAsset* npcass = (zNPCAsset*)dynAsset;
    xEntAsset* entass = &npcass->ent_asset;
    xBaseAsset* baseass = &npcass->ent_asset;

    entass->id = dynAsset->id;
    entass->linkCount = dynAsset->linkCount;
    entass->baseType = eBaseTypeNPC;

    xBase* npc = zNPCMgr_createDynNPCInst(entass, dynAsset, dynAssetSize);

    return npc;
}

void zNPCAsset_Startup()
{
    static S32 needToHash = TRUE;
    if (!needToHash) return;
    needToHash = FALSE;

    DynNPCInfo* npcinf_next = g_DynNPCInfo;
    while (npcinf_next->nam_npcAssetType) {
        DynNPCInfo* npcinf = npcinf_next++;
        npcinf->hash_npcAssetType = xStrHash(npcinf->nam_npcAssetType);
    }
}

S32 zNPCAsset_CountNPCs(S32* typeCount)
{
    zNPCAsset_Startup();

    S32 count_NPC = 0;
    S32 num_alldyn = xSTAssetCountByType('DYNA');
    for (S32 i = 0; i < num_alldyn; i++) {
        U32 dynAssetSize;
        const xDynAsset* dynAsset = (const xDynAsset*)xSTFindAssetByType('DYNA', i, &dynAssetSize);

        S32 isOurs = FALSE;
        DynNPCInfo* npcinf_next = g_DynNPCInfo;
        while (npcinf_next->nam_npcAssetType) {
            DynNPCInfo* npcinf = npcinf_next++;
            if (npcinf->hash_npcAssetType != dynAsset->type)
                continue;

            if (typeCount) {
                typeCount[npcinf->npcType]++;
            }

            isOurs = TRUE;
            break;
        }

        if (!isOurs) {
            continue;
        }

        count_NPC++;
    }

    S32 sum_total = count_NPC;

    return sum_total;
}

void zNPCAsset_CreateNPCs()
{
    S32 num_alldyn = xSTAssetCountByType('DYNA');
    for (S32 i = 0; i < num_alldyn; i++) {
        U32 dynAssetSize;
        const xDynAsset* dynAsset = (const xDynAsset*)xSTFindAssetByType('DYNA', i, &dynAssetSize);
        if (!dynAsset) {
            continue;
        }

        DynNPCInfo* npcinf_next = g_DynNPCInfo;
        while (npcinf_next->nam_npcAssetType) {
            DynNPCInfo* npcinf = npcinf_next++;
            if (npcinf->hash_npcAssetType != dynAsset->type) {
                continue;
            }

            xBase* npc = npcinf->fun_npcCreate(dynAsset, dynAssetSize);
            break;
        }
    }
}

void zNPCAsset_RegisterNPCs(zScene*, S32* base_idx)
{
    st_XORDEREDARRAY* npclist = zNPCMgr_GetNPCList();

    S32 num_npc = npclist->cnt;
    for (S32 i = 0; i < num_npc; i++) {
        zNPC::zNPCBase* npc = (zNPC::zNPCBase*)npclist->list[i];

        zSceneSet(npc, *base_idx);

        zSceneObjHashtableAdd(npc->id, npc);

        (*base_idx)++;
    }
}
