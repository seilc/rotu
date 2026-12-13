#ifndef ZCONFIGURATION_H
#define ZCONFIGURATION_H

#include "types.h"

typedef enum _PLAYER_ENUM
{
    MR_INCREDIBLE_OLD_FIT,
    FROZONE,
    PLAYER_COUNT
} PLAYER_ENUM; // GUESSED NAME

void zConfigSwitchPlayers(U32 sceneID);
U8 zConfigIsMRIOnLeft(U32 sceneID);
U32 zConfig_getPlayerEnumIdx(U32 _player_tag);
U32 zConfig_getPlayerTagFromEnum(PLAYER_ENUM player);
void zConfig_setScenePlayer_MapEntry(U32 sceneID, U32 _player_tag);
const char* zConfig_getPlayerModelInfoString(U32 _tag);
U32 zConfig_getPlayerLorezModelID(U32 _tag);
PLAYER_ENUM zConfig_getPlayerEnum(U32 sceneID, S32 playerIdx);

#endif
