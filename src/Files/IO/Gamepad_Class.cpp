// ============================================================================
// Files/IO/Gamepad_Class.cpp
// Cross-platform GMGamePad device state container, deadzone/threshold logic,
// and async gamepad discovery/disconnect notification dispatch.
// ============================================================================

#include <math.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/IO/LoadSave.h"
#include "Files/IO/Gamepad_Class.h"

// External dependencies owned by later layers
extern int CreateDsMap(int _num, ...);

class DummyConsole : public IConsole
{
public:
    DummyConsole() {}
    virtual ~DummyConsole() {}
    virtual bool Create(const wchar_t* szTitle, bool bNoClose = true)
    {
        (void)szTitle;
        (void)bNoClose;
        return true;
    }
    virtual void Output(const char* szOutput, ...)
    {
        (void)szOutput;
    }
};

YY_LAYOUT_ASSERT(sizeof(DummyConsole) == 4, "DummyConsole size mismatch");

extern DummyConsole g_dummyConsole;

// System async event number for gamepad discovery / loss (ev_system_event)
static const int EVENT_OTHER_SYSTEM_EVENT = 75;

// ============================================================================
// Static members
// ============================================================================

int         GMGamePad::msGamePadCount = 0;
GMGamePad** GMGamePad::ms_ppGamePads  = NULL;

// ============================================================================
// Global lifecycle helpers
// ============================================================================

GMGamePad** GMGamePad::SetGamePadCount(int _gamePadCount)
{
    dbg_csol.Output("Attempting to set gamepadcount to %d\n", _gamePadCount);
    if (msGamePadCount != _gamePadCount)
    {
        ms_ppGamePads = (GMGamePad**)MemoryManager::ReAlloc(ms_ppGamePads, (size_t)_gamePadCount * sizeof(GMGamePad*));
        for (int i = msGamePadCount; i < _gamePadCount; ++i)
        {
            ms_ppGamePads[i] = NULL;
        }
        msGamePadCount = _gamePadCount;
    }
    return ms_ppGamePads;
}

void ForgetAllGamePads()
{
    for (int i = 0; i < GMGamePad::GamePadCount(); ++i)
    {
        GMGamePad* pPad = GMGamePad::GamePads()[i];
        if (pPad != NULL)
        {
            pPad->SetConnected(false);
        }
    }
}

void GamePadRestart()
{
    for (int i = 0; i < GMGamePad::GamePadCount(); ++i)
    {
        GMGamePad* pPad = GMGamePad::GamePads()[i];
        if ((pPad != NULL) && pPad->Connected())
        {
            int dsMap = CreateDsMap(
                2,
                "event_type", 0.0, "gamepad discovered",
                "pad_index", (double)i, NULL);
            CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_SYSTEM_EVENT);
        }
    }
}

// ============================================================================
// GMGamePad constructors, destructor, and configuration
// ============================================================================

GMGamePad::GMGamePad()
    : m_connected(false)
    , m_buttonCount(0)
    , m_axisCount(0)
    , m_lastButtonValues(NULL)
    , m_buttonValues(NULL)
    , m_axisValues(NULL)
    , m_lastAxisValues(NULL)
    , m_buttonThreshold(0.5f)
    , m_axisDeadZone(0.0f)
{
    m_motorSpeeds[0] = 0.0f;
    m_motorSpeeds[1] = 0.0f;
    if (m_deviceDescription[0] != '\0')
    {
        memset(m_deviceDescription, 0, sizeof(m_deviceDescription));
    }
}

GMGamePad::GMGamePad(int _buttonCount, int _axisCount)
    : m_connected(false)
    , m_buttonCount(_buttonCount)
    , m_axisCount(_axisCount)
    , m_lastButtonValues(NULL)
    , m_buttonValues(NULL)
    , m_axisValues(NULL)
    , m_lastAxisValues(NULL)
    , m_buttonThreshold(0.5f)
    , m_axisDeadZone(0.0f)
{
    m_lastButtonValues = (float*)MemoryManager::Alloc((size_t)_buttonCount * sizeof(float), __FILE__, __LINE__, true);
    m_buttonValues     = (float*)MemoryManager::Alloc((size_t)_buttonCount * sizeof(float), __FILE__, __LINE__, true);
    m_axisValues       = (float*)MemoryManager::Alloc((size_t)_axisCount * sizeof(float), __FILE__, __LINE__, true);
    m_lastAxisValues   = (float*)MemoryManager::Alloc((size_t)_axisCount * sizeof(float), __FILE__, __LINE__, true);

    g_dummyConsole.Output("GAMEPAD: %d axis values (last) at 0x%x\n", _axisCount, m_lastAxisValues);

    Clear();

    m_motorSpeeds[0] = 0.0f;
    m_motorSpeeds[1] = 0.0f;
    if (m_deviceDescription[0] != '\0')
    {
        memset(m_deviceDescription, 0, sizeof(m_deviceDescription));
    }
}

GMGamePad::~GMGamePad()
{
    if (m_lastButtonValues != NULL)
    {
        MemoryManager::Free(m_lastButtonValues);
    }
    if (m_buttonValues != NULL)
    {
        MemoryManager::Free(m_buttonValues);
    }
    if (m_axisValues != NULL)
    {
        MemoryManager::Free(m_axisValues);
    }
    if (m_lastAxisValues != NULL)
    {
        MemoryManager::Free(m_lastAxisValues);
    }
}

void GMGamePad::Clear()
{
    if (m_lastButtonValues != NULL)
    {
        memset(m_lastButtonValues, 0, (size_t)m_buttonCount * sizeof(float));
    }
    if (m_buttonValues != NULL)
    {
        memset(m_buttonValues, 0, (size_t)m_buttonCount * sizeof(float));
    }
    if (m_axisValues != NULL)
    {
        memset(m_axisValues, 0, (size_t)m_axisCount * sizeof(float));
    }
    if (m_lastAxisValues != NULL)
    {
        memset(m_lastAxisValues, 0, (size_t)m_axisCount * sizeof(float));
    }
}

void GMGamePad::UpdateCounts(int _buttonCount, int _axisCount)
{
    if (m_buttonCount != _buttonCount)
    {
        m_buttonCount      = _buttonCount;
        m_lastButtonValues = (float*)MemoryManager::ReAlloc(m_lastButtonValues, (size_t)_buttonCount * sizeof(float));
        m_buttonValues     = (float*)MemoryManager::ReAlloc(m_buttonValues, (size_t)_buttonCount * sizeof(float));
    }

    if (m_axisCount != _axisCount)
    {
        m_axisCount      = _axisCount;
        m_axisValues     = (float*)MemoryManager::ReAlloc(m_axisValues, (size_t)_axisCount * sizeof(float));
        m_lastAxisValues = (float*)MemoryManager::ReAlloc(m_lastAxisValues, (size_t)_axisCount * sizeof(float));
    }
}

void GMGamePad::Update(float* _buttonValues, float* _axisValues)
{
    memcpy(m_lastButtonValues, m_buttonValues, (size_t)m_buttonCount * sizeof(float));
    if (m_axisCount > 0)
    {
        memcpy(m_lastAxisValues, m_axisValues, (size_t)m_axisCount * sizeof(float));
    }
    memcpy(m_buttonValues, _buttonValues, (size_t)m_buttonCount * sizeof(float));
    if (m_axisCount > 0)
    {
        memcpy(m_axisValues, _axisValues, (size_t)m_axisCount * sizeof(float));
    }
}

void GMGamePad::SetColour(int index, uint32 col)
{
    (void)index;
    (void)col;
}

void GMGamePad::SetConnected(bool _connected)
{
    bool prevConnected = m_connected;
    m_connected = _connected;

    if (prevConnected != _connected)
    {
        int padIndex = -1;
        for (int i = 0; i < msGamePadCount; ++i)
        {
            if (ms_ppGamePads[i] == this)
            {
                padIndex = i;
                break;
            }
        }

        int dsMap = CreateDsMap(
            2,
            "event_type", 0.0, _connected ? "gamepad discovered" : "gamepad lost",
            "pad_index", (double)padIndex, NULL);
        CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_SYSTEM_EVENT);
    }

    if (!m_connected)
    {
        Clear();
    }
}

void GMGamePad::SetDeviceId(const char* _deviceDescription)
{
    if ((_deviceDescription != NULL) &&
        (strncmp(m_deviceDescription, _deviceDescription, sizeof(m_deviceDescription)) != 0))
    {
        strncpy(m_deviceDescription, _deviceDescription, sizeof(m_deviceDescription));
    }
}

// ============================================================================
// Button & axis query methods
// ============================================================================

int GMGamePad::ButtonCount() const
{
    if (!m_connected)
    {
        return 0;
    }
    return m_buttonCount;
}

float GMGamePad::GetButtonValueFromAxis(int _buttonIndex, float* _axisValues) const
{
    float axisValue = 0.0f;
    int   axisIndex = _buttonIndex & ~GP_AXIS_AS_BUTTON_BIT;

    if ((axisIndex & GP_AXIS_TRIGGER_BIT) != 0)
    {
        axisIndex &= ~GP_AXIS_TRIGGER_BIT;
    }

    if ((_buttonIndex & GP_AXIS_NEGATIVE_BIT) != 0)
    {
        axisIndex &= ~(GP_AXIS_AS_BUTTON_BIT | GP_AXIS_NEGATIVE_BIT);
        float val = _axisValues[axisIndex];
        if (val < -m_axisDeadZone)
        {
            axisValue = fabsf(val);
        }
    }
    else
    {
        // Note: Matches original binary (0x00686947), which compares against -m_axisDeadZone
        float val = _axisValues[axisIndex];
        if (val > -m_axisDeadZone)
        {
            axisValue = val;
        }
    }

    return axisValue;
}

float GMGamePad::ButtonValue(int _buttonIndex) const
{
    if (_buttonIndex < 0)
    {
        return 0.0f;
    }
    if ((_buttonIndex & GP_AXIS_AS_BUTTON_BIT) != 0)
    {
        return GetButtonValueFromAxis(_buttonIndex, m_axisValues);
    }
    if (_buttonIndex < m_buttonCount)
    {
        return m_buttonValues[_buttonIndex];
    }
    return 0.0f;
}

bool GMGamePad::ButtonDown(int _buttonIndex) const
{
    if (_buttonIndex < 0)
    {
        return false;
    }

    float val;
    if ((_buttonIndex & GP_AXIS_AS_BUTTON_BIT) != 0)
    {
        val = GetButtonValueFromAxis(_buttonIndex, m_axisValues);
    }
    else
    {
        if (_buttonIndex >= m_buttonCount)
        {
            return false;
        }
        val = m_buttonValues[_buttonIndex];
    }

    return val >= m_buttonThreshold;
}

bool GMGamePad::ButtonPressed(int _buttonIndex) const
{
    if (_buttonIndex < 0)
    {
        return false;
    }

    float currVal;
    float lastVal;
    if ((_buttonIndex & GP_AXIS_AS_BUTTON_BIT) != 0)
    {
        currVal = GetButtonValueFromAxis(_buttonIndex, m_axisValues);
        lastVal = GetButtonValueFromAxis(_buttonIndex, m_lastAxisValues);
    }
    else
    {
        if (_buttonIndex >= m_buttonCount)
        {
            return false;
        }
        currVal = m_buttonValues[_buttonIndex];
        lastVal = m_lastButtonValues[_buttonIndex];
    }

    return (currVal >= m_buttonThreshold) && (lastVal < m_buttonThreshold);
}

bool GMGamePad::ButtonReleased(int _buttonIndex) const
{
    if (_buttonIndex < 0)
    {
        return false;
    }

    float currVal;
    float lastVal;
    if ((_buttonIndex & GP_AXIS_AS_BUTTON_BIT) != 0)
    {
        currVal = GetButtonValueFromAxis(_buttonIndex, m_axisValues);
        lastVal = GetButtonValueFromAxis(_buttonIndex, m_lastAxisValues);
    }
    else
    {
        if (_buttonIndex >= m_buttonCount)
        {
            return false;
        }
        currVal = m_buttonValues[_buttonIndex];
        lastVal = m_lastButtonValues[_buttonIndex];
    }

    return (currVal < m_buttonThreshold) && (lastVal >= m_buttonThreshold);
}

int GMGamePad::AxisCount() const
{
    if (!m_connected)
    {
        return 0;
    }
    return m_axisCount;
}

float GMGamePad::AxisValue(int _axisIndex) const
{
    if (_axisIndex < 0)
    {
        return 0.0f;
    }

    if ((_axisIndex & GP_AXIS_AS_BUTTON_BIT) != 0)
    {
        int btnIndex = _axisIndex & ~GP_AXIS_AS_BUTTON_BIT;
        if ((btnIndex >= 0) && (btnIndex < m_buttonCount))
        {
            return m_buttonValues[btnIndex];
        }
        return 0.0f;
    }

    bool invert = (_axisIndex & GP_AXIS_INVERT_BIT) != 0;
    int  idx    = invert ? (_axisIndex & ~GP_AXIS_INVERT_BIT) : _axisIndex;

    if (idx < m_axisCount)
    {
        float rawVal = m_axisValues[idx];
        float result = 0.0f;

        if (m_axisDeadZone > 0.0f)
        {
            float absVal = fabsf(rawVal);
            if (absVal >= m_axisDeadZone)
            {
                result = (rawVal >= 0.0f) ? 1.0f : -1.0f;
                if (m_axisDeadZone < 1.0f)
                {
                    result *= (absVal - m_axisDeadZone) / (1.0f - m_axisDeadZone);
                }
            }
        }
        else
        {
            result = rawVal;
        }

        return result * (invert ? -1.0f : 1.0f);
    }

    return 0.0f;
}

void GMGamePad::SetMotorSpeeds(float _leftMotor, float _rightMotor)
{
    m_motorSpeeds[0] = fminf(1.0f, fmaxf(0.0f, _leftMotor));
    m_motorSpeeds[1] = fminf(1.0f, fmaxf(0.0f, _rightMotor));
}
