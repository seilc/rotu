#ifndef ZUICUSTOMARTWORKMANAGER_H
#define ZUICUSTOMARTWORKMANAGER_H

#include "zUICustom.h"

class zUIImage;
class zUIText;

class zUICustomArtworkManager : public zUICustom
{
public:
    zUICustomArtworkManager(zUI* ui);

    void UnlockAll();
    void LockAll();

    virtual void Init();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void PreUpdate(F32 dt);

private:
    void UpdateImages();
    void AddArtworkIndex(char* buffer, S32 index);

    S32 numItems;
    zUIImage** items;
    zUIImage* control;
    zUIImage* bigControl;
    zUIText* bigTextControl;
    const char* nextDescription;
    S32 activeItem;
    S32 selectedArtwork;
    S32 displayIndex;
    F32 timeBeforeScroll;
    bool lastScrollUp;
    bool delayScroll;
    bool lastDescriptionValid;
};

extern zUICustomArtworkManager* pUICustomArtworkManager;

#endif
