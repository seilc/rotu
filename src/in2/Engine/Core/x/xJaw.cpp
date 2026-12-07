#include "xCommon.h"
#include "xJaw.h"

#include "xstransvc.h"
#include "xDebug.h"

#include <cmath>

struct xJawDataTable
{
    U32 soundHashID;
    U32 dataStart;
    U32 dataLength;
};

xJawData* xJawData::Find(U32 soundID)
{
    S32 i;
    S32 numJawTables = xSTAssetCountByType('JAW ');
    for (i = 0; i < numJawTables; i++) {
        U32 j;
        void* data = xSTFindAssetByType('JAW ', i, NULL);
        U32 jawcount = *(U32*)data;
        xJawDataTable* tbl = (xJawDataTable*)((U8*)data + sizeof(U32));
        void* rawdata = (void*)((U8*)tbl + jawcount * sizeof(xJawDataTable));

        for (j = 0; j < jawcount; j++) {
            if (soundID == tbl[j].soundHashID) {
                return (xJawData*)((U8*)rawdata + tbl[j].dataStart);
            }
        }
    }

    iprintf("Missing JAW data for %08X (%s)!\n", soundID, xSTAssetName(soundID));
    return NULL;
}

xJawSpeaker xJawData::GetIndex(S32 index, F32& value)
{
    value = (F32)(samples[index] & 63) / 63;
    return (xJawSpeaker)(samples[index] >> 6);
}

xJawSpeaker xJawData::Eval(F32 time, F32& jawValue)
{
    F32 lerp;
    U32 idx;

    time *= 60.0f;
    idx = std::floorf(time);
    lerp = time - std::floorf(time);

    if (idx < 0) {
        jawValue = 0.0f;
        return exJawSpeaker_MrIncredible;
    }

    if (idx >= header.numSamples - 1) {
        jawValue = 0.0f;
        return exJawSpeaker_MrIncredible;
    }

    F32 thisFrameValue, nextFrameValue;
    xJawSpeaker thisFrameSpeaker = GetIndex(idx, thisFrameValue);

    if (thisFrameSpeaker != GetIndex(idx + 1, nextFrameValue)) {
        nextFrameValue = 0.0f;
    }

    jawValue = thisFrameValue * (1.0f - lerp) + nextFrameValue * lerp;

    return thisFrameSpeaker;
}
