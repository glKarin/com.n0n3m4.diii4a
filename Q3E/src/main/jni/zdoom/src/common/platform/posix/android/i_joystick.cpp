/*
** i_joystick.cpp
**
** Handles sdl joysticks and gamepads
**
**---------------------------------------------------------------------------
**
** Copyright 2005-2016 Marisa Heit
** Copyright 2017-2025 GZDoom Maintainers and Contributors
** Copyright 2025-2026 UZDoom Maintainers and Contributors
**
** SPDX-License-Identifier: GPL-3.0-or-later
**
**---------------------------------------------------------------------------
**
** Code written prior to 2026 is also licensed under:
**
** SPDX-License-Identifier: BSD-3-Clause
**
**---------------------------------------------------------------------------
**
*/

#include <cmath>
#include <stdio.h>

#include "basics.h"
#include "c_cvars.h"
#include "cmdlib.h"
#include "d_eventbase.h"
#include "i_input.h"
#include "keydef.h"
#include "m_joy.h"
#include "tarray.h"
#include "zstring.h"

static const EAxisCodes ControllerAxisCodes[][2] =
        {
                { AXIS_CODE_PAD_LTHUMB_RIGHT, AXIS_CODE_PAD_LTHUMB_LEFT },
                { AXIS_CODE_PAD_LTHUMB_DOWN, AXIS_CODE_PAD_LTHUMB_UP },
                { AXIS_CODE_PAD_RTHUMB_RIGHT, AXIS_CODE_PAD_RTHUMB_LEFT },
                { AXIS_CODE_PAD_RTHUMB_DOWN, AXIS_CODE_PAD_RTHUMB_UP },
                { AXIS_CODE_PAD_LTRIGGER, AXIS_CODE_NULL },
                { AXIS_CODE_PAD_RTRIGGER, AXIS_CODE_NULL }
        };

#define HAPTICS          0b0001
#define HAPTICS_TRIGGERS 0b0010

EXTERN_CVAR(Bool, use_joystick)

class SDLInputJoystick: public IJoystickConfig
{
public:
    SDLInputJoystick(int DeviceIndex)
    {
    }
    ~SDLInputJoystick()
    {
    }

    bool IsValid() const
    {
        return false;
    }

    FString GetName()
    {
        return "";
    }
    float GetSensitivity()
    {
        return 1;
    }
    void SetSensitivity(float scale)
    {
    }

    bool HasHaptics()
    {
        return false;
    }

    float GetHapticsStrength()
    {
        return 0;
    }

    void SetHapticsStrength(float strength)
    {
    }

    int GetNumAxes()
    {
        return 0;
    }
    float GetAxisDeadZone(int axis)
    {
        return 0;
    }
    const char *GetAxisName(int axis)
    {
        return "";
    }
    float GetAxisScale(int axis)
    {
        return 0;
    }
    float GetAxisDigitalThreshold(int axis)
    {
        return 0;
    }
    EJoyCurve GetAxisResponseCurve(int axis)
    {
        return JOYCURVE_CUSTOM;
    }
    float GetAxisResponseCurvePoint(int axis, int point)
    {
        return 0;
    };

    void SetAxisDeadZone(int axis, float zone)
    {
    }
    void SetAxisScale(int axis, float scale)
    {
    }
    void SetAxisDigitalThreshold(int axis, float threshold)
    {
    }
    void SetAxisResponseCurve(int axis, EJoyCurve preset)
    {
    }
    void SetAxisResponseCurvePoint(int axis, int point, float value)
    {
    }

    // Used by the saver to not save properties that are at their defaults.
    bool IsSensitivityDefault()
    {
        return false;
    }
    bool IsHapticsStrengthDefault()
    {
        return false;
    }
    bool IsAxisDeadZoneDefault(int axis)
    {
        return false;
    }
    bool IsAxisScaleDefault(int axis)
    {
        return false;
    }
    bool IsAxisDigitalThresholdDefault(int axis)
    {
        return false;
    }
    bool IsAxisResponseCurveDefault(int axis)
    {
        return false;
    }

    void Rumble(float high_freq, float low_freq, float left_trig, float right_trig)
    {
    }

    void SetDefaultConfig()
    {
    }

    bool GetEnabled()
    {
        return false;
    }

    void SetEnabled(bool enabled)
    {
    }

    bool AllowsEnabledInBackground() { return false; }
    bool GetEnabledInBackground() { return false; }
    void SetEnabledInBackground(bool enabled) {}

    FString GetIdentifier()
    {
        return "";
    }

    void AddAxes(float joyaxes[NUM_AXIS_CODES])
    {
    }

    void ProcessGameControllerThumbstick(int index1, int index2, int base)
    {
    }

    void ProcessGameControllerTrigger(int index, int base)
    {
    }

    void ProcessGameControllerAxes()
    {
    }

    void ProcessOldJoystickAxes()
    {
    }

    void ProcessInput()
    {
    }

protected:

    friend class SDLInputJoystickManager;
};


class SDLInputJoystickManager
{
public:
    SDLInputJoystickManager()
    {
        UpdateDeviceList();
    }

    void UpdateDeviceList()
    {
    }

    void AddAxes(float axes[NUM_AXIS_CODES])
    {
    }

    void GetDevices(TArray<IJoystickConfig *> &sticks)
    {
    }

    void Rumble(float high_freq, float low_freq, float left_trig, float right_trig)
    {
    }

    void ProcessInput() const
    {
    }

    bool IsJoystickEnabled(int instanceID)
    {
        return false;
    }

protected:
    TDeletingArray<SDLInputJoystick *> Joysticks;
};
static SDLInputJoystickManager *JoystickManager;

void I_StartupJoysticks()
{
}
void I_ShutdownInput()
{
}

void I_GetJoysticks(TArray<IJoystickConfig *> &sticks)
{
    sticks.Clear();
}

void I_GetAxes(float axes[NUM_AXIS_CODES])
{
    for (int i = 0; i < NUM_AXIS_CODES; ++i)
    {
        axes[i] = 0.0f;
    }
}

void I_Rumble(double high_freq, double low_freq, double left_trig, double right_trig)
{
}

void I_ProcessJoysticks()
{
}

void I_JoyConsumeEvent(int instanceID, event_t * event)
{
}

IJoystickConfig *I_UpdateDeviceList()
{
    return NULL;
}
