#ifndef ZONELINERSYSTEM_H
#define ZONELINERSYSTEM_H

struct zPlayer;

enum zOneLinerTypes
{
    // GUESSED NAMES
    zOLT_AIGuard = 12,
    zOLT_AIFollow = 13,
    zOLT_AINatural = 14,
    zOLT_Saves = 20,
    zOLT_FreezeEnemy = 48,
    zOLT_FreezeObject,
    zOLT_ShatterObject = 51,
    zOLT_IceBridge = 53,
    zOLT_Total = 55
};

void zOneLinerSystemSetup();
void zOneLinerSystemReset();
void zOneLinerSystemPlay(zPlayer*, zOneLinerTypes);

#endif
