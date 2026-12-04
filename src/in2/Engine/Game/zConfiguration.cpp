#include "xCommon.h"
#include "zConfiguration.h"

#include "xString.h"
#include "xutil.h"

#define COUNT_MAX_SCENES 128

namespace {

char* player_model_info[PLAYER_COUNT] = {
    "mr_i_bind.MINF",
    "frozone_bind.MINF"
};

char* player_lorez_model[PLAYER_COUNT] = {
    "mr_i_lorez_bind",
    "frozone_lorez_bind"
};

const U32 player_tag[PLAYER_COUNT] = {
    IDTAG('P','L','M','1'),
    IDTAG('P','L','F','1')
};

struct zConfig_ScenePlayer_MapEntry
{
    U32 scene_tag;
    U32 scene_mask;
    PLAYER_ENUM player_enum[2];
    U32 pointerToPlayer[10];
    S32 playerCount;
    S32 pointerCount;
};

zConfig_ScenePlayer_MapEntry scene_player_map[COUNT_MAX_SCENES] = { 0 };

S32 scene_player_map_max;

} // namespace

void zConfigSwitchPlayers(U32 sceneID)
{
    for (S32 i = 0; i < scene_player_map_max; i++) {
        if (sceneID == scene_player_map[i].scene_tag) {
            PLAYER_ENUM player = scene_player_map[i].player_enum[0];
            scene_player_map[i].player_enum[0] = scene_player_map[i].player_enum[1];
            scene_player_map[i].player_enum[1] = player;
            return;
        }
    }
}

U8 zConfigIsMRIOnLeft(U32 sceneID)
{
    for (S32 i = 0; i < scene_player_map_max; i++) {
        if (sceneID == scene_player_map[i].scene_tag) {
            return scene_player_map[i].player_enum[0] == MR_INCREDIBLE_OLD_FIT;
        }
    }

    return 0;
}

U32 zConfig_getPlayerEnumIdx(U32 _player_tag)
{
    for (U32 i = 0; i < PLAYER_COUNT; i++) {
        if (_player_tag == player_tag[i])
            return i;
    }

    return 0;
}

U32 zConfig_getPlayerTagFromEnum(PLAYER_ENUM player)
{
    return player_tag[player];
}

void zConfig_setScenePlayer_MapEntry(U32 sceneID, U32 _player_tag)
{
    for (S32 i = 0; i < scene_player_map_max; i++) {
        if (sceneID == scene_player_map[i].scene_tag) {
            scene_player_map[i].player_enum[scene_player_map[i].playerCount] = (PLAYER_ENUM)zConfig_getPlayerEnumIdx(_player_tag);
            scene_player_map[i].playerCount++;
            return;
        }
    }

    U32 sceneMask = 0xFFFFFFFF;
    for (S32 i = 0; i < 4; i++)
        if (((sceneID >> (i * 8)) & 0xFF) == '?')
            sceneMask &= ~(0xFF << (i * 8));

    scene_player_map[scene_player_map_max].scene_tag = sceneID;
    scene_player_map[scene_player_map_max].scene_mask = sceneMask;
    scene_player_map[scene_player_map_max].player_enum[scene_player_map[scene_player_map_max].playerCount] = (PLAYER_ENUM)zConfig_getPlayerEnumIdx(_player_tag);
    scene_player_map[scene_player_map_max].playerCount++;
    scene_player_map_max++;
}

const char* zConfig_getPlayerModelInfoString(U32 _tag)
{
    for (S32 i = 0; i < PLAYER_COUNT; i++) {
        if (_tag == player_tag[i])
            return player_model_info[i];
    }

    return player_model_info[MR_INCREDIBLE_OLD_FIT];
}

U32 zConfig_getPlayerLorezModelID(U32 _tag)
{
    for (S32 i = 0; i < PLAYER_COUNT; i++) {
        if (_tag == player_tag[i]) {
            if (player_lorez_model[i])
                return xStrHash(player_lorez_model[i]);
            else
                return 0;
        }
    }

    return 0;
}

PLAYER_ENUM zConfig_getPlayerEnum(U32 sceneID, S32 playerIdx)
{
    for (S32 i = 0; i < scene_player_map_max; i++) {
        if (sceneID == scene_player_map[i].scene_tag) {
            // BUG: always false, && instead of ||
            if (playerIdx < 0 && playerIdx >= scene_player_map[i].playerCount) {
                break;
            }

            return scene_player_map[i].player_enum[playerIdx];
        }
    }

    return MR_INCREDIBLE_OLD_FIT;
}
