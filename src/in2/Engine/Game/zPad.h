#ifndef ZPAD_H
#define ZPAD_H

#include "xPad.h"

class zPad;

class zPadAnalogControl
{
public:
    zPadAnalogControl(zPad* owner, S32 analogIndex) : owner(owner), analogIndex(analogIndex) {}

    void Get(F32& x, F32& y);
    F32 GetX();
    F32 GetY();

private:
    zPad* owner;
    S32 analogIndex;
};

class zPad
{
    friend class zPadAnalogControl;

public:
    zPad();

    static zPad* GetDebugPad();
    void Clear();
    bool Pressed(U32 button);
    bool On(U32 button);
    bool Released(U32 button);

    S32 GetPadPort()
    {
        return padPort;
    }

    zPadAnalogControl* GetAnalog1()
    {
        return &analog1;
    }

    zPadAnalogControl* GetAnalog2()
    {
        return &analog2;
    }

private:
    bool used;
    bool enable;
    bool triggered;
    U32 key1;
    U32 key2;
    U32 key3;
    S32 padPort;
    zPadAnalogControl analog1;
    zPadAnalogControl analog2;
};

#endif
