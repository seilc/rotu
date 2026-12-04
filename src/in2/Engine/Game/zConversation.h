#ifndef ZCONVERSATION_H
#define ZCONVERSATION_H

#include "xBase.h"
#include "xJaw.h"
#include "xSnd.h"
#include "zConversationAsset.h"

class zConversation : public xBase
{
public:
    zConversation(const zConversationAsset& myAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void HandleEvent(xBase*, U32 toEvent, const F32*, xBase* toParamWidget, U32);
    xSndGroupHandle GetSoundGroup() { return soundGroup; }

protected:
    const zConversationAsset& asset;
    xSndGroupHandle soundGroup;
};

void zConversationInit();
F32 zConversationGetJaw(xJawSpeaker speaker);
bool zConversationIsConversing();
void zConversationPlay(xSndGroupHandle soundGroup, const xBase* otherSpeakerBase);

#endif
