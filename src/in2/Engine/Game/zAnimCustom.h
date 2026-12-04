#ifndef ZANIMCUSTOM_H
#define ZANIMCUSTOM_H

#include "types.h"

struct xAnimFile;
struct xModelInstance;

void zAnimCustomAdd(U32 id, xAnimFile* data, bool hasPhysics);
void zAnimCustomPlay(U32 id, xModelInstance* model, U32 outStateID, bool loopAnim, F32 inBlend, F32 outBlend,
                     F32 speed);

#endif
