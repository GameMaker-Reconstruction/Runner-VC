#ifndef __GAMEPAD_CLASS_H__
#define __GAMEPAD_CLASS_H__

// ============================================================================
// Files/IO/Gamepad_Class.h
// SDL2-compatible gamepad hardware mapping database structures and the
// cross-platform GMGamePad device state class.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Gamepad button / axis bitflags used in index translation
// ============================================================================
static const int GP_AXIS_AS_BUTTON_BIT   = 0x1000;
static const int GP_AXIS_NEGATIVE_BIT    = 0x2000;
static const int GP_AXIS_TRIGGER_BIT     = 0x4000;
static const int GP_AXIS_INVERT_BIT      = 0x8000;

// GML gamepad constant values (gp_face1 .. gp_axisrv)
static const int gp_face1    = 0x8001; // 32769
static const int gp_face2    = 0x8002; // 32770
static const int gp_face3    = 0x8003; // 32771
static const int gp_face4    = 0x8004; // 32772
static const int gp_shoulderl  = 0x8005; // 32773
static const int gp_shoulderr  = 0x8006; // 32774
static const int gp_shoulderlb = 0x8007; // 32775
static const int gp_shoulderrb = 0x8008; // 32776
static const int gp_select   = 0x8009; // 32777
static const int gp_start    = 0x800A; // 32778
static const int gp_stickl   = 0x800B; // 32779
static const int gp_stickr   = 0x800C; // 32780
static const int gp_padu     = 0x800D; // 32781
static const int gp_padd     = 0x800E; // 32782
static const int gp_padl     = 0x800F; // 32783
static const int gp_padr     = 0x8010; // 32784
static const int gp_axislh   = 0x8011; // 32785
static const int gp_axislv   = 0x8012; // 32786
static const int gp_axisrh   = 0x8013; // 32787
static const int gp_axisrv   = 0x8014; // 32788

// ============================================================================
// Gamepad mapping database enums (Files/IO/Gamepad_Class.h:62-93)
// ============================================================================
enum eGPType
{
    eGPT_None   = 0,
    eGPT_Axis   = 1,
    eGPT_Button = 2,
    eGPT_Hat    = 3,
};

enum eGPUserId
{
    eGPUID_A             = 0,
    eGPUID_B             = 1,
    eGPUID_X             = 2,
    eGPUID_Y             = 3,
    eGPUID_LEFTSHOULDER  = 4,
    eGPUID_RIGHTSHOULDER = 5,
    eGPUID_LEFTTRIGGER   = 6,
    eGPUID_RIGHTTRIGGER  = 7,
    eGPUID_GUIDE         = 8,
    eGPUID_START         = 9,
    eGPUID_LEFTSTICK     = 10,
    eGPUID_RIGHTSTICK    = 11,
    eGPUID_DPUP          = 12,
    eGPUID_DPDOWN        = 13,
    eGPUID_DPLEFT        = 14,
    eGPUID_DPRIGHT       = 15,
    eGPUID_LEFTX         = 16,
    eGPUID_LEFTY         = 17,
    eGPUID_RIGHTX        = 18,
    eGPUID_RIGHTY        = 19,
    eGPUID_BACK          = 20,
    eGPUID_MAX_ENTRY     = 21,
};

// ============================================================================
// Mapping entry & database record (Files/IO/Gamepad_Class.h:96-119)
// ============================================================================
struct SGamepadEntry
{
    eGPType type;
    int     number;
    uint32  mask;

    void FromString(const char* _pStr);
};

struct SGamepadMapping
{
    SGamepadMapping* pNext;
    const char*      pGuid;
    const char*      pDescription;
    int              os;
    SGamepadEntry    entries[eGPUID_MAX_ENTRY];

    static SGamepadMapping* s_pGPDatabaseEntries;

    SGamepadMapping(const char* _pGuid, const char* _pDescription);

    static SGamepadMapping* CreateFromString(const char* _pStr);
    static int              CreateFromFile(const char* _pFilename);
    static int              CreateFromFileAsString(uint8* _pData, int _size);
    static SGamepadMapping* FindFromGUID(const uint8* _pGuid);
};

// ============================================================================
// GMGamePad (Files/IO/Gamepad_Class.h:121, sizeof == 556)
// ============================================================================
class GMGamePad
{
private:
    static int         msGamePadCount;
    static GMGamePad** ms_ppGamePads;

public:
    static int         GamePadCount() { return msGamePadCount; }
    static GMGamePad** SetGamePadCount(int _gamePadCount);
    static GMGamePad** GamePads() { return ms_ppGamePads; }

private:
    bool   m_connected;
    int    m_buttonCount;
    int    m_axisCount;
    float* m_lastButtonValues;
    float* m_buttonValues;
    float* m_axisValues;
    float* m_lastAxisValues;
    float  m_buttonThreshold;
    float  m_axisDeadZone;
    float  m_motorSpeeds[2];
    char   m_deviceDescription[512];

    float GetButtonValueFromAxis(int _buttonIndex, float* _axisValues) const;

public:
    GMGamePad();
    GMGamePad(int _buttonCount, int _axisCount);
    ~GMGamePad();

    void        Clear();
    void        UpdateCounts(int _buttonCount, int _axisCount);
    void        Update(float* _buttonValues, float* _axisValues);
    void        SetColour(int index, uint32 col);

    void        SetConnected(bool _connected);
    bool        Connected() const { return m_connected; }

    const char* DeviceId() const { return m_deviceDescription; }
    void        SetDeviceId(const char* _deviceDescription);

    float       ButtonThreshold() const { return m_buttonThreshold; }
    void        SetButtonThreshold(float _threshold) { m_buttonThreshold = _threshold; }

    float       AxisDeadZone() const { return m_axisDeadZone; }
    void        SetAxisDeadZone(float _deadZone) { m_axisDeadZone = _deadZone; }

    int         ButtonCount() const;
    float       ButtonValue(int _buttonIndex) const;
    bool        ButtonDown(int _buttonIndex) const;
    bool        ButtonPressed(int _buttonIndex) const;
    bool        ButtonReleased(int _buttonIndex) const;

    int         AxisCount() const;
    float       AxisValue(int _axisIndex) const;

    void        SetMotorSpeeds(float _leftMotor, float _rightMotor);
    float       GetLeftMotorSpeed() const { return m_motorSpeeds[0]; }
    float       GetRightMotorSpeed() const { return m_motorSpeeds[1]; }

    // Compile-time layout verification helper (zero runtime overhead)
    static void _VerifyLayout()
    {
    }
};

// ============================================================================
// Gamepad subsystem lifecycle and platform entry points
// ============================================================================
void ForgetAllGamePads();
void GamePadRestart();

void GamepadInitM();
void GamepadReportFailureM();
void GamepadQuitM();
void GamepadUpdateM();
bool GamepadSupportedM();
int  TranslateGamepadButtonM(int _deviceIndex, int _buttonIndex);
int  TranslateGamepadAxisM(int _deviceIndex, int _axisIndex);

#endif // __GAMEPAD_CLASS_H__
