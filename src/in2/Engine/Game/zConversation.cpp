#include "xCommon.h"
#include "zConversation.h"

#include "xSndMgr.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zLightWeight.h"
#include "zNPC.h"
#include "zPlayer.h"
#include "zScene.h"

namespace {

enum zConversationManagerState
{
    eConversationNone,
    eConversationFadeIn,
    eConversationPlaying,
    eConversationFadeOut,
    eConversationDone
};

xTWEAKABLE F32 dampValue = 0.1f;
xTWEAKABLE F32 dampFadeInVel = dampValue / 0.2f;
xTWEAKABLE F32 dampFadeOutVel = dampValue / 0.3f;

void EventHandlerWrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                         U32 toParamWidgetID)
{
    ((zConversation*)to)->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

class zConversationManager : public zLightweightSystemBase
{
protected:
    bool asserted;
    U32 badSoundID;
    const xBase* queuedOtherSpeaker;
    zConversation* queuedConversation;
    zConversation* currentConversation;
    xJawData* currentJawData;
    xSndHandle soundHandle;
    xVec3* currentVoicePosition;
    const xBase* otherSpeaker;
    F32 jawValue;
    F32 conversationTime;
    xJawSpeaker currentSpeaker;
    zConversationManagerState state;
    F32 curVolumeDamp;

public:
    F32 GetJaw(xJawSpeaker speaker);
    void Init();
    void Reset();
    void ClearConversation();
    bool IsConversing() { return soundHandle != XSNDMGR_INVALID_SND_HANDLE; }
    void Play(zConversation* conversation, const xBase* otherSpeakerBase);
    bool Play(xSndGroupHandle groupHandle, const xBase* otherSpeakerBase);
    void UpdateConversation();
    void Update(F32 dt);
    void Stop(zConversation* conversation);
    void Exit();
};

zConversationManager manager;

F32 zConversationManager::GetJaw(xJawSpeaker speaker)
{
    if (!currentJawData)
        return 0.0f;
    return currentSpeaker == speaker ? jawValue : 0.0f;
}

void zConversationManager::Init()
{
    zLightweightManager::RegisterLightweight(this);
    soundHandle = XSNDMGR_INVALID_SND_HANDLE;
    state = eConversationNone;
    Reset();
}

void zConversationManager::Reset()
{
    queuedConversation = NULL;
    queuedOtherSpeaker = NULL;
    ClearConversation();
    jawValue = 0.0f;
    currentSpeaker = exJawSpeaker_Count;
}

void zConversationManager::ClearConversation()
{
    if (IsConversing()) {
        xSndMgrStop(soundHandle);
    }
    soundHandle = XSNDMGR_INVALID_SND_HANDLE;
    state = eConversationNone;
    currentConversation = NULL;
    currentJawData = NULL;
    otherSpeaker = NULL;
    if (queuedConversation) {
        Play(queuedConversation, queuedOtherSpeaker);
        queuedConversation = NULL;
        queuedOtherSpeaker = NULL;
    }
}

void zConversationManager::Play(zConversation* conversation, const xBase* otherSpeakerBase)
{
    if (globals.stopCurrentConversation) {
        queuedConversation = NULL;
        queuedOtherSpeaker = NULL;
        ClearConversation();
    }

    if (IsConversing()) {
        queuedConversation = conversation;
        queuedOtherSpeaker = otherSpeakerBase;
    }
    else if (Play(conversation->GetSoundGroup(), otherSpeakerBase)) {
        currentConversation = conversation;
    }
}

bool zConversationManager::Play(xSndGroupHandle groupHandle, const xBase* otherSpeakerBase)
{
    if (groupHandle == ISND_INVALID_SND_GROUP_HANDLE) {
        return false;
    }

    currentVoicePosition = &gSnd.pos;
    soundHandle = xSndMgrPlay(groupHandle, xSnd_FOLLOW, currentVoicePosition);
    if (soundHandle != XSNDMGR_INVALID_SND_HANDLE) {
        U32 soundID = xSndMgrGetSoundId(soundHandle);
        currentJawData = xJawData::Find(soundID);
        asserted = false;
        badSoundID = soundID;
        otherSpeaker = otherSpeakerBase;

        conversationTime = 0.0f;
        curVolumeDamp = 0.0f;
        state = eConversationFadeIn;
        UpdateConversation();
        return true;
    } else {
        return false;
    }
}

void zConversationManager::UpdateConversation()
{
    if (currentJawData) {
        currentSpeaker = currentJawData->Eval(conversationTime, jawValue);
    }

    if (currentSpeaker == exJawSpeaker_Other) {
        if (!otherSpeaker) {
            if (!asserted) {
                asserted = true;
            }
        } else {
            if (xBaseIsEntity(otherSpeaker)) {
                currentVoicePosition = xEntGetPos((const xEnt*)otherSpeaker);
                if (soundHandle != XSNDMGR_INVALID_SND_HANDLE) {
                    xSndMgrChangeAttachedPosition(soundHandle, currentVoicePosition);
                }
            } else {
                currentVoicePosition = ((zNPC::zNPCInstance*)otherSpeaker)->get_last_pos_ptr();
                if (soundHandle != XSNDMGR_INVALID_SND_HANDLE) {
                    xSndMgrChangeAttachedPosition(soundHandle, currentVoicePosition);
                }
            }
        }
    }
    else if (currentSpeaker == exJawSpeaker_Count) {
        if (!asserted) {
            asserted = true;
        }
    } else {
        currentVoicePosition = &CURPLAYERS[currentSpeaker]->frame->mat.pos;
        if (soundHandle != XSNDMGR_INVALID_SND_HANDLE)
            xSndMgrChangeAttachedPosition(soundHandle, currentVoicePosition);
    }
}

void zConversationManager::Update(F32 dt)
{
    if (soundHandle == XSNDMGR_INVALID_SND_HANDLE) {
        return;
    }

    switch (state) {
    case eConversationNone:
        break;
    case eConversationFadeIn:
        if (xSndMgrIsPlaying(soundHandle)) {
            conversationTime += dt;
            UpdateConversation();
        } else {
            state = eConversationFadeOut;
        }

        curVolumeDamp += dt * dampFadeInVel;
        if (curVolumeDamp > dampValue) {
            curVolumeDamp = dampValue;
            state = eConversationPlaying;
        }

        xSndMixerSetDampVolume(xSndMixerFader_GAME_3D, curVolumeDamp);
        break;
    case eConversationPlaying:
        if (xSndMgrIsPlaying(soundHandle)) {
            conversationTime += dt;
            UpdateConversation();
        } else {
            state = eConversationFadeOut;
        }
        break;
    case eConversationFadeOut:
        curVolumeDamp -= dt * dampFadeOutVel;
        if (curVolumeDamp < 0.0f) {
            curVolumeDamp = 0.0f;
            state = eConversationDone;
        }

        xSndMixerSetDampVolume(xSndMixerFader_GAME_3D, curVolumeDamp);
        break;
    case eConversationDone:
        ClearConversation();
        xSndMixerResetDampVolumes();
        break;
    }
}

void zConversationManager::Stop(zConversation* conversation)
{
    if (conversation == currentConversation) {
        ClearConversation();
    }
}

void zConversationManager::Exit()
{
}

} // namespace

void zConversationInit()
{
    manager.Init();
}

F32 zConversationGetJaw(xJawSpeaker speaker)
{
    return manager.GetJaw(speaker);
}

bool zConversationIsConversing()
{
    return manager.IsConversing();
}

void zConversationPlay(xSndGroupHandle soundGroup, const xBase* otherSpeakerBase)
{
    manager.Play(soundGroup, otherSpeakerBase);
}

zConversation::zConversation(const zConversationAsset& myAsset) : asset(myAsset)
{
    xBaseInit(this, &asset);
    eventFunc = EventHandlerWrapper;
    soundGroup = xSndMgrGetSoundGroup(myAsset.soundGroupID);

    if (linkCount) {
        const zConversationAsset* assetPtr = &myAsset;
        link = (const xLinkAsset*)(assetPtr + 1);
    } else {
        link = NULL;
    }
}

void zConversation::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    new (&data) zConversation((zConversationAsset&)asset);
}

void zConversation::HandleEvent(xBase*, U32 toEvent, const F32*, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventPlay:
        manager.Play(this, toParamWidget);
        break;
    case eEventStop:
        manager.Stop(this);
        break;
    default:
        break;
    }
}
