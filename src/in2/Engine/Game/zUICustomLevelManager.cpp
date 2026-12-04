#include "xCommon.h"
#include "zUICustomLevelManager.h"

#include "xutil.h"
#include "zGlobals.h"
#include "zScene.h"
#include "zUIIncredibles.h"

namespace {

Scene scenes[Scene::MAX_SCENES];
SceneUnlock scenesUnlock[Scene::MAX_SCENES];
U32 sceneCurrent;

} // namespace

S32 numScenes;
S32 numStoryScenes;
S32 numArenaScenes;
S32 latestScene;
char* allsoaklevels[Scene::MAX_SCENES];

U32 zUIIncrediblesGetNumScenes()
{
    return numScenes;
}

void zUIIncrediblesSetSceneCurrent(U32 value)
{
    sceneCurrent = value;
}

U32 zUIIncrediblesGetSceneCurrent()
{
    return sceneCurrent;
}

void zUIIncrediblesSetLatestSceneFromSave()
{
    for (latestScene = 1; latestScene < numScenes; latestScene++)
        if (!zUIIncrediblesIsSceneCompleted(latestScene))
            return;
}

U32 zUIIncrediblesGetCurrentSceneNumber()
{
    if (globals.sceneCur->sceneID == IDTAG('M','N','U','S'))
        return 1;

    for (S32 i = 1; i < numScenes; i++) {
        U32 sceneID = IDTAG(
            scenes[i].levelCode[0], scenes[i].levelCode[1], scenes[i].levelCode[2], scenes[i].levelCode[3]);
        if (sceneID == globals.sceneCur->sceneID)
            return i;
    }

    return 0;
}

Scene* zUIGetSceneByID(U32 sceneID)
{
    for (S32 i = 1; i < numScenes; i++) {
        U32 id = IDTAG(
            scenes[i].levelCode[0], scenes[i].levelCode[1], scenes[i].levelCode[2], scenes[i].levelCode[3]);
        if (id == sceneID)
            return zUIIncrediblesGetScene(i);
    }
    return NULL;
}

S32 zUIIncrediblesGetNumStoryScenes()
{
    return numStoryScenes;
}

S32 zUIIncrediblesGetNumArenaScenes()
{
    return numArenaScenes;
}

Scene* zUIIncrediblesGetScene(U32 level)
{
    return &scenes[level == 0 ? 1 : level];
}

SceneUnlock* zUIGetSceneUnlock(U32 idx)
{
    return &scenesUnlock[idx];
}

Scene* zUIIncrediblesFindCurrentScene()
{
    return &scenes[zUIIncrediblesGetCurrentSceneNumber()];
}

bool zUIIncrediblesSceneIsCompleted(U32 level)
{
    return scenes[level].flags & SCENEFLAGS_COMPLETED ? true : false;
}

bool zUIIncrediblesSceneIsUnlocked(U32 level)
{
    return scenes[level].flags & SCENEFLAGS_UNLOCKED ? true : false;
}
