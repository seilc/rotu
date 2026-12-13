#ifndef ZPLAYERINPUT_H
#define ZPLAYERINPUT_H

#include "xDebug.h"
#include "zPad.h"

class zHelperAI;

class zPlayerInput
{
public:
    struct AnalogStick
    {
        F32 x;
        F32 y;
    };

    struct Buttons
    {
        bool jump : 1;
        bool actionMove : 1;
        bool contextMove : 1;
        bool otherMove : 1;
        // GUESSED NAMES
        bool interact : 1;
        bool bothTriggers : 1;
        bool leftTrigger : 1;
        bool dpadUp : 1;
        bool dpadLeft : 1;
        bool dpadDown : 1;
        bool dpadRight : 1;
        bool zLeftTrigger : 1;
    };

    zPlayerInput();
    ~zPlayerInput();
    void Clear();
    void Release();
    void SetPad(zPad* pad);
    void SetHumanControl(bool humanControl, zPad* pad, zHelperAI* helperAI);
    bool IsHumanControlled() const;
    void Update(F32 dt);
    void HumanPlayerUpdate(F32 dt);
    void HelperAIUpdate(F32 dt);
    void GetAnalog2(F32& x, F32& y, F32& angle, F32& mag) const;
    zPad* GetPad() const;
    F32 GetActionTimer() { return mActionTimer; }

    AnalogStick stick1;
    AnalogStick stick2;
    Buttons on;
    Buttons pressed;
    Buttons released;

private:
    // GUESSED NAMES, except mPad, mActionTimer
    void (zPlayerInput::*mUpdateFunc)(F32 dt);
    bool mHumanControl;
    U8 mReserved;
    zPad* mPad;
    zPad mHelperAIPad;
    zHelperAI* mHelperAI;
    F32 mActionTimer;
};

extern xTWEAKABLE U32 BUTTON_JUMP;
extern xTWEAKABLE U32 BUTTON_ACTION_MOVE;
extern xTWEAKABLE U32 BUTTON_CONTEXT_MOVE;
extern xTWEAKABLE U32 BUTTON_OTHER_MOVE;

#endif
