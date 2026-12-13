#ifndef ZNPCASSET_H
#define ZNPCASSET_H

#include "xDynAsset.h"
#include "xEntAsset.h"

struct zScene;

struct zNPCAsset : xDynAsset
{
    // GUESSED NAMES
    xEntAsset ent_asset;
    U32 navigation_mesh_id;
    U32 npcFlags;
    U32 respawnCounterID;
    U32 settingsHashID;
    U32 interestPointerGroupID;
    U32 lightKitID;
};

void zNPCAsset_Startup();
S32 zNPCAsset_CountNPCs(S32* typeCount);
void zNPCAsset_CreateNPCs();
void zNPCAsset_RegisterNPCs(zScene*, S32* base_idx);

#endif
