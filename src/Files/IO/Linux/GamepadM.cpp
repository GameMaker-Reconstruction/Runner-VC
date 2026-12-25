// ============================================================================
// Files/IO/Linux/GamepadM.cpp
// Linux evdev (/dev/input/eventN) gamepad enumeration, SDL2-style GUID
// generation, axis calibration, hat decoding, and mapping database updates.
// ============================================================================

#include <alloca.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/joystick.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/IO/Gamepad_Class.h"

// ============================================================================
// Bit-test helper macros matching Linux evdev / SDL2 conventions
// ============================================================================

#define NBITS(x)          ((((x) - 1) / (sizeof(unsigned long) * 8)) + 1)
#define OFF(x)            ((x) % (sizeof(unsigned long) * 8))
#define LONG(x)           ((x) / (sizeof(unsigned long) * 8))
#define test_bit(bit, arr) (((arr)[LONG(bit)] >> OFF(bit)) & 1)

#ifndef SYN_DROPPED
#define SYN_DROPPED 3
#endif

// ============================================================================
// Local evdev structures (Files/IO/Linux/GamepadM.cpp:63-110)
// ============================================================================

typedef struct
{
    uint8 data[16];
} JoystickGUID;

YY_LAYOUT_ASSERT(sizeof(JoystickGUID) == 16, "JoystickGUID size mismatch");

struct hwdata_hat
{
    int axis[2];
};

YY_LAYOUT_ASSERT(sizeof(hwdata_hat) == 8, "hwdata_hat size mismatch");

struct hwdata_ball
{
    int axis[2];
};

YY_LAYOUT_ASSERT(sizeof(hwdata_ball) == 8, "hwdata_ball size mismatch");

struct axis_correct
{
    int used;
    int coef[3];
};

YY_LAYOUT_ASSERT(sizeof(axis_correct) == 16, "axis_correct size mismatch");

struct linuxGamepad;
typedef int (*translateGamepadButton)(int, linuxGamepad*);
typedef int (*translateGamepadAxis)(int, linuxGamepad*);

struct linuxGamepad
{
    /* +0x0000 */ int                    fd;
    /* +0x0004 */ const char*            pFilename;
    /* +0x0008 */ const char*            pDeviceName;
    /* +0x000c */ SGamepadMapping*       pMapping;
    /* +0x0010 */ JoystickGUID           guid;
    /* +0x0020 */ bool                   initialised;
    /* +0x0021 */ uint8                  nbuttons;
    /* +0x0022 */ uint8                  naxes;
    /* +0x0023 */ uint8                  nhats;
    /* +0x0024 */ uint8                  nballs;
    /* +0x0028 */ hwdata_hat*            hats;
    /* +0x002c */ hwdata_ball*           balls;
    /* +0x0030 */ uint8                  key_map[KEY_MAX];
    /* +0x032f */ uint8                  abs_map[ABS_MAX];
    /* +0x0370 */ axis_correct           abs_correct[ABS_MAX];
    /* +0x0760 */ uint8*                 hwButtonValues;
    /* +0x0764 */ int16*                 hwAxesValues;
    /* +0x0768 */ uint8*                 hwHatValues;
    /* +0x076c */ float*                 buttonValues;
    /* +0x0770 */ float*                 axisValues;
    /* +0x0774 */ translateGamepadButton pTranslateButtonFn;
    /* +0x0778 */ translateGamepadAxis   pTranslateAxisFn;
};

YY_LAYOUT_ASSERT(sizeof(linuxGamepad) == 1916,                          "linuxGamepad size mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, fd) == 0,                       "linuxGamepad::fd offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, pFilename) == 4,                "linuxGamepad::pFilename offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, pDeviceName) == 8,              "linuxGamepad::pDeviceName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, pMapping) == 12,                "linuxGamepad::pMapping offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, guid) == 16,                    "linuxGamepad::guid offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, initialised) == 32,             "linuxGamepad::initialised offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, nbuttons) == 33,                "linuxGamepad::nbuttons offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, naxes) == 34,                   "linuxGamepad::naxes offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, nhats) == 35,                   "linuxGamepad::nhats offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, nballs) == 36,                  "linuxGamepad::nballs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, hats) == 40,                    "linuxGamepad::hats offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, balls) == 44,                   "linuxGamepad::balls offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, key_map) == 48,                 "linuxGamepad::key_map offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, abs_map) == 815,                "linuxGamepad::abs_map offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, abs_correct) == 880,            "linuxGamepad::abs_correct offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, hwButtonValues) == 1888,        "linuxGamepad::hwButtonValues offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, hwAxesValues) == 1892,          "linuxGamepad::hwAxesValues offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, hwHatValues) == 1896,           "linuxGamepad::hwHatValues offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, buttonValues) == 1900,          "linuxGamepad::buttonValues offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, axisValues) == 1904,            "linuxGamepad::axisValues offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, pTranslateButtonFn) == 1908,    "linuxGamepad::pTranslateButtonFn offset mismatch");
YY_LAYOUT_ASSERT(offsetof(linuxGamepad, pTranslateAxisFn) == 1912,      "linuxGamepad::pTranslateAxisFn offset mismatch");

// ============================================================================
// Globals & static state (Files/IO/Linux/GamepadM.cpp:119-125, 775)
// ============================================================================

static linuxGamepad sLinuxGamepads[32];
static long int     snGamepadDetect = 0;

int64 g_CurrentOSQuitTime = -1;
int64 g_StartOSQuitTime   = -1;

// SDL2-compatible hat direction lookup table [y+1][x+1]
// Bits: 1=UP, 2=RIGHT, 4=DOWN, 8=LEFT
static const uint8 position_map[3][3] = {
    { 9,  1, 3 },
    { 8,  0, 2 },
    { 12, 4, 6 },
};

// ============================================================================
// Device identification & evdev configuration helpers
// ============================================================================

static int IsJoystick(int fd, char* namebuf, const size_t namebuflen, JoystickGUID* guid)
{
    static const uint32 joystick_blacklist[] = {
        0x045e009d, 0x045e00b0, 0x045e00b4, 0x045e0730,
        0x045e0745, 0x045e0748, 0x045e0750, 0x045e0768,
        0x045e0773, 0x045e07a5, 0x045e07b2, 0x045e0800,
        0x056a0010, 0x056a0011, 0x056a0012, 0x056a0013,
        0x056a0014, 0x056a0015, 0x056a0016, 0x056a0017,
        0x056a0016, 0x056a0017, 0x056a0018, 0x056a0019,
        0x056a00d1, 0x09da054f, 0x09da3043, 0x09da31b5,
        0x09da3997, 0x09da3f8b, 0x09da51f4, 0x09da5589,
        0x09da7b22, 0x09da7f2d, 0x09da8090, 0x09da9066,
        0x09da9090, 0x09da90c0, 0x09daf012, 0x09daf32a,
        0x09daf613, 0x09daf624, 0x1d57ad03, 0x1e7d2e4a,
        0x20a0422d, 0x2516001f, 0x25160028,
    };

    struct input_id inpid;
    uint32          id;
    uint16*         guid16 = (uint16*)guid->data;

    unsigned long evbit[NBITS(EV_MAX)]   = { 0 };
    unsigned long keybit[NBITS(KEY_MAX)] = { 0 };
    unsigned long absbit[NBITS(ABS_MAX)] = { 0 };

    int nEVBIT  = ioctl(fd, EVIOCGBIT(0, sizeof(evbit)), evbit);
    int nKEYBIT = ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keybit)), keybit);
    int nABSBIT = ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absbit)), absbit);

    if ((nEVBIT < 0) || (nKEYBIT < 0) || (nABSBIT < 0))
    {
        dbg_csol.Output("Something not big enough 1 : nEVBIT=%d, nKEYBIT=%d, nABSBIT=%d\n", nEVBIT, nKEYBIT, nABSBIT);
        return 0;
    }

    if (!(test_bit(EV_KEY, evbit) && test_bit(EV_ABS, evbit) &&
          test_bit(ABS_X, absbit) && test_bit(ABS_Y, absbit)))
    {
        dbg_csol.Output("Something not big enough 2\n");
        return 0;
    }

    if (ioctl(fd, EVIOCGNAME(namebuflen), namebuf) < 0)
    {
        dbg_csol.Output("Nae name\n");
        return 0;
    }

    memset(&inpid, 0, sizeof(inpid));
    if (ioctl(fd, EVIOCGID, &inpid) < 0)
    {
        dbg_csol.Output("no EBIOCGID\n");
        return 0;
    }

    id = ((uint32)inpid.vendor << 16) | (uint32)inpid.product;
    for (size_t i = 0; i < (sizeof(joystick_blacklist) / sizeof(joystick_blacklist[0])); ++i)
    {
        if (id == joystick_blacklist[i])
        {
            return 0;
        }
    }

    printf("Joystick: %s, bustype = %d, vendor = 0x%.4x, product = 0x%.4x, version = %d\n",
           namebuf, inpid.bustype, inpid.vendor, inpid.product, inpid.version);

    memset(guid->data, 0, sizeof(guid->data));
    *guid16++ = inpid.bustype;
    *guid16++ = 0;

    if ((inpid.vendor != 0) && (inpid.product != 0))
    {
        *guid16++ = inpid.vendor;
        *guid16++ = 0;
        *guid16++ = inpid.product;
        *guid16++ = 0;
        *guid16++ = inpid.version;
        *guid16++ = 0;
    }
    else
    {
        strncpy((char*)guid16, namebuf, sizeof(guid->data) - 4);
    }

    return 1;
}

int translate360GamepadButton(int _button, linuxGamepad* _linuxGamepad)
{
    (void)_linuxGamepad;
    switch (_button)
    {
        case gp_face1:      return 0;
        case gp_face2:      return 1;
        case gp_face3:      return 2;
        case gp_face4:      return 3;
        case gp_shoulderl:  return 4;
        case gp_shoulderr:  return 5;
        case gp_shoulderlb: return 0x5002; // 20482: trigger axis 2
        case gp_shoulderrb: return 0x5005; // 20485: trigger axis 5
        case gp_select:     return 6;
        case gp_start:      return 7;
        case gp_stickl:     return 9;
        case gp_stickr:     return 10;
        case gp_padu:       return 0x3007; // 12295: negative axis 7
        case gp_padd:       return 0x1007; // 4103:  positive axis 7
        case gp_padl:       return 0x3006; // 12294: negative axis 6
        case gp_padr:       return 0x1006; // 4102:  positive axis 6
        default:            return _button;
    }
}

int translate360GamepadAxis(int _axis, linuxGamepad* _linuxGamepad)
{
    (void)_linuxGamepad;
    switch (_axis)
    {
        case gp_axislh: return 0;
        case gp_axislv: return 1;
        case gp_axisrh: return 3;
        case gp_axisrv: return 4;
        default:        return _axis;
    }
}

bool read_joystick_event(int _jd, js_event* _jse)
{
    return read(_jd, _jse, sizeof(js_event)) == (ssize_t)sizeof(js_event);
}

static bool allocate_hatdata(linuxGamepad* joystick)
{
    joystick->hats = (hwdata_hat*)malloc((size_t)joystick->nhats * sizeof(hwdata_hat));
    if (joystick->hats == NULL)
    {
        return false;
    }
    for (int i = 0; i < (int)joystick->nhats; ++i)
    {
        joystick->hats[i].axis[0] = 1;
        joystick->hats[i].axis[1] = 1;
    }
    return true;
}

static bool allocate_balldata(linuxGamepad* joystick)
{
    joystick->balls = (hwdata_ball*)malloc((size_t)joystick->nballs * sizeof(hwdata_ball));
    if (joystick->balls == NULL)
    {
        return false;
    }
    for (int i = 0; i < (int)joystick->nballs; ++i)
    {
        joystick->balls[i].axis[0] = 0;
        joystick->balls[i].axis[1] = 0;
    }
    return true;
}

static void ConfigJoystick(linuxGamepad* joystick, int fd)
{
    int i;
    int t;
    unsigned long keybit[NBITS(KEY_MAX)] = { 0 };
    unsigned long absbit[NBITS(ABS_MAX)] = { 0 };
    unsigned long relbit[NBITS(REL_MAX)] = { 0 };

    joystick->nbuttons = 0;
    joystick->naxes    = 0;
    joystick->nhats    = 0;
    joystick->nballs   = 0;

    if ((ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keybit)), keybit) >= 0) &&
        (ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absbit)), absbit) >= 0) &&
        (ioctl(fd, EVIOCGBIT(EV_REL, sizeof(relbit)), relbit) >= 0))
    {
        for (i = BTN_JOYSTICK; i < KEY_MAX; ++i)
        {
            if (test_bit(i, keybit))
            {
                printf("Joystick has button: 0x%x\n", i);
                joystick->key_map[i] = joystick->nbuttons;
                ++joystick->nbuttons;
            }
        }
        for (i = 0; i < BTN_JOYSTICK; ++i)
        {
            if (test_bit(i, keybit))
            {
                printf("Joystick has button: 0x%x\n", i);
                joystick->key_map[i] = joystick->nbuttons;
                ++joystick->nbuttons;
            }
        }

        for (i = 0; i < ABS_MAX; ++i)
        {
            if (i == ABS_HAT0X)
            {
                i = ABS_HAT3Y;
                continue;
            }

            if (test_bit(i, absbit))
            {
                struct input_absinfo absinfo;
                if (ioctl(fd, EVIOCGABS(i), &absinfo) < 0)
                {
                    continue;
                }

                printf("Joystick has absolute axis: 0x%.2x\n", i);
                printf("Values = { %d, %d, %d, %d, %d }\n",
                       absinfo.value, absinfo.minimum, absinfo.maximum, absinfo.fuzz, absinfo.flat);

                joystick->abs_map[i] = joystick->naxes;
                if (absinfo.minimum == absinfo.maximum)
                {
                    joystick->abs_correct[i].used = 0;
                }
                else
                {
                    joystick->abs_correct[i].used    = 1;
                    joystick->abs_correct[i].coef[0] = (absinfo.maximum + absinfo.minimum) - (2 * absinfo.flat);
                    joystick->abs_correct[i].coef[1] = (absinfo.maximum + absinfo.minimum) + (2 * absinfo.flat);
                    t = ((absinfo.maximum - absinfo.minimum) - (4 * absinfo.flat));
                    if (t != 0)
                    {
                        joystick->abs_correct[i].coef[2] = (1 << 28) / t;
                    }
                    else
                    {
                        joystick->abs_correct[i].coef[2] = 0;
                    }
                }
                ++joystick->naxes;
            }
        }

        for (i = ABS_HAT0X; i <= ABS_HAT3Y; i += 2)
        {
            if (test_bit(i, absbit) || test_bit(i + 1, absbit))
            {
                struct input_absinfo absinfo;
                if (ioctl(fd, EVIOCGABS(i), &absinfo) < 0)
                {
                    continue;
                }

                printf("Joystick has hat %d\n", (i - ABS_HAT0X) / 2);
                printf("Values = { %d, %d, %d, %d, %d }\n",
                       absinfo.value, absinfo.minimum, absinfo.maximum, absinfo.fuzz, absinfo.flat);
                ++joystick->nhats;
            }
        }

        if (test_bit(REL_X, relbit) || test_bit(REL_Y, relbit))
        {
            ++joystick->nballs;
        }

        if (joystick->nhats > 0)
        {
            if (!allocate_hatdata(joystick))
            {
                joystick->nhats = 0;
            }
        }
        if (joystick->nballs > 0)
        {
            if (!allocate_balldata(joystick))
            {
                joystick->nballs = 0;
            }
        }

        joystick->hwButtonValues = (uint8*)MemoryManager::Alloc(joystick->nbuttons, __FILE__, __LINE__, true);
        joystick->hwAxesValues   = (int16*)MemoryManager::Alloc((size_t)joystick->naxes * sizeof(int16), __FILE__, __LINE__, true);
        joystick->hwHatValues    = (uint8*)MemoryManager::Alloc(joystick->nhats, __FILE__, __LINE__, true);
    }
}

void EnumerateGamepad(linuxGamepad* _linuxGamepad, GMGamePad* _gamepad)
{
    dbg_csol.Output("GAMEPAD: Enumerating %d\n", _linuxGamepad->fd);

    _linuxGamepad->pTranslateButtonFn = NULL;
    _linuxGamepad->pTranslateAxisFn   = NULL;

    char         namebuf[128];
    JoystickGUID guid;
    int          fJoystick = IsJoystick(_linuxGamepad->fd, namebuf, sizeof(namebuf), &guid);

    if (!fJoystick)
    {
        dbg_csol.Output("!!!!!Hmmmm we don't think this is a joystick!!!!!\n");
    }
    else
    {
        dbg_csol.Output(
            "looks like a joystick with guid : %02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x\n",
            guid.data[0],  guid.data[1],  guid.data[2],  guid.data[3],
            guid.data[4],  guid.data[5],  guid.data[6],  guid.data[7],
            guid.data[8],  guid.data[9],  guid.data[10], guid.data[11],
            guid.data[12], guid.data[13], guid.data[14], guid.data[15]);
    }

    _linuxGamepad->guid        = guid;
    _linuxGamepad->pDeviceName = strdup(namebuf);
    _linuxGamepad->pMapping    = SGamepadMapping::FindFromGUID(guid.data);

    if (_linuxGamepad->pMapping == NULL)
    {
        dbg_csol.Output("Unable to find mapping for device \"%s\"\n", _linuxGamepad->pDeviceName);
    }

    fcntl(_linuxGamepad->fd, F_SETFL, O_NONBLOCK);
    ConfigJoystick(_linuxGamepad, _linuxGamepad->fd);

    _gamepad->UpdateCounts(_linuxGamepad->nbuttons, _linuxGamepad->naxes);
    if (_linuxGamepad->pMapping != NULL)
    {
        _gamepad->SetDeviceId(_linuxGamepad->pMapping->pDescription);
    }
    else
    {
        _gamepad->SetDeviceId(_linuxGamepad->pDeviceName);
    }
    _gamepad->SetConnected(true);
}

void DetectGamepad(int _index, GMGamePad* _pGamePad)
{
    char deviceName[40];
    sprintf(deviceName, "/dev/input/event%d", _index);

    linuxGamepad* pLinuxGamepad = &sLinuxGamepads[_index];
    pLinuxGamepad->fd        = open(deviceName, O_RDONLY);
    pLinuxGamepad->pFilename = strdup(deviceName);

    if (pLinuxGamepad->fd >= 0)
    {
        EnumerateGamepad(pLinuxGamepad, _pGamePad);
    }
}

void GamepadInitM()
{
    dbg_csol.Output("GAMEPAD: Initialising Ubuntu support\n");
    GMGamePad::SetGamePadCount(32);

    GMGamePad** ppPads = GMGamePad::GamePads();
    for (int i = 0; i < 32; ++i)
    {
        ppPads[i] = new GMGamePad(16, 4);
        sLinuxGamepads[i].buttonValues = NULL;
        sLinuxGamepads[i].axisValues   = NULL;
        DetectGamepad(i, ppPads[i]);
    }
}

void GamepadReportFailureM()
{
}

void GamepadQuitM()
{
    int count = GMGamePad::GamePadCount();
    for (int i = 0; i < count; ++i)
    {
        GMGamePad* pPad = GMGamePad::GamePads()[i];
        if (pPad != NULL)
        {
            delete pPad;
        }
    }
    GMGamePad::SetGamePadCount(0);
}

// ============================================================================
// Runtime polling & mapping updates
// ============================================================================

static int AxisCorrect(linuxGamepad* joystick, int which, int value)
{
    axis_correct* correct = &joystick->abs_correct[which];
    if (correct->used)
    {
        value *= 2;
        if (value > correct->coef[0])
        {
            if (value < correct->coef[1])
            {
                return 0;
            }
            value -= correct->coef[1];
        }
        else
        {
            value -= correct->coef[0];
        }
        value *= correct->coef[2];
        value >>= 13;
    }

    if (value < -32768)
    {
        value = -32768;
    }
    else if (value > 32767)
    {
        value = 32767;
    }
    return value;
}

static void PollAllValues(linuxGamepad* joystick)
{
    struct input_absinfo absinfo;
    int a = 0;
    for (int b = 0; a < ABS_MAX; ++b)
    {
        if ((b >= ABS_HAT0X) && (b <= ABS_HAT3Y))
        {
            continue;
        }
        if (joystick->abs_correct[a].used)
        {
            if (ioctl(joystick->fd, EVIOCGABS(b), &absinfo) >= 0)
            {
                absinfo.value = AxisCorrect(joystick, a, absinfo.value);
                printf("Joystick : Re-read Axis %d (%d) val= %d\n", joystick->abs_map[a], b, absinfo.value);
                uint8 mapped = joystick->abs_map[a];
                if (mapped < joystick->naxes)
                {
                    joystick->hwAxesValues[mapped] = (int16)absinfo.value;
                }
            }
        }
        ++a;
    }
}

static void HandleHat(linuxGamepad* stick, uint8 hat, int axis, int value)
{
    hwdata_hat* the_hat = &stick->hats[hat];
    if (value < 0)
    {
        value = 0;
    }
    else if (value == 0)
    {
        value = 1;
    }
    else if (value > 0)
    {
        value = 2;
    }

    if (value != the_hat->axis[axis])
    {
        the_hat->axis[axis] = value;
        if (hat < stick->nhats)
        {
            stick->hwHatValues[hat] = position_map[the_hat->axis[1]][the_hat->axis[0]];
        }
    }
}

void UpdateGamepad(linuxGamepad* pPad)
{
    struct input_event events[32];
    int len;
    int i;
    int code;

    if (!pPad->initialised)
    {
        PollAllValues(pPad);
        pPad->initialised = true;
    }

    while ((len = (int)read(pPad->fd, events, sizeof(events))) > 0)
    {
        len /= (int)sizeof(events[0]);
        for (i = 0; i < len; ++i)
        {
            code = events[i].code;
            switch (events[i].type)
            {
                case EV_KEY:
                {
                    uint8 mapped = pPad->key_map[code];
                    if (mapped < pPad->nbuttons)
                    {
                        pPad->hwButtonValues[mapped] = (uint8)events[i].value;
                    }
                    break;
                }
                case EV_ABS:
                {
                    if ((code >= ABS_HAT0X) && (code <= ABS_HAT3Y))
                    {
                        code -= ABS_HAT0X;
                        HandleHat(pPad, (uint8)(code / 2), code % 2, events[i].value);
                    }
                    else
                    {
                        int16 val = (int16)AxisCorrect(pPad, code, events[i].value);
                        uint8 mapped = pPad->abs_map[code];
                        if (mapped < pPad->naxes)
                        {
                            pPad->hwAxesValues[mapped] = val;
                        }
                    }
                    break;
                }
                case EV_SYN:
                {
                    if (code == SYN_DROPPED)
                    {
                        puts("Event SYN_DROPPED detected");
                        PollAllValues(pPad);
                    }
                    break;
                }
                default:
                    break;
            }
        }
    }
}

static float getButtonEntryFromSource(const linuxGamepad* _source, int _entry, bool* pButtons, bool* pAxis)
{
    (void)pAxis;
    const SGamepadEntry* pEntry = &_source->pMapping->entries[_entry];
    float ret = 0.0f;

    switch (pEntry->type)
    {
        case eGPT_Hat:
            ret = ((_source->hwHatValues[pEntry->number] & pEntry->mask) != 0) ? 1.0f : 0.0f;
            break;
        case eGPT_Button:
            ret = (_source->hwButtonValues[pEntry->number] != 0) ? 1.0f : 0.0f;
            pButtons[pEntry->number] = true;
            break;
        case eGPT_Axis:
            ret = ((((float)_source->hwAxesValues[pEntry->number] / 32768.0f) + 1.0f) * 0.5f);
            break;
        default:
            break;
    }

    return ret;
}

static float getAxisEntryFromSource(const linuxGamepad* _source, int _entry, bool* pButtons, bool* pAxis)
{
    (void)pButtons;
    const SGamepadEntry* pEntry = &_source->pMapping->entries[_entry];
    float ret = 0.0f;

    switch (pEntry->type)
    {
        case eGPT_Hat:
            ret = ((_source->hwHatValues[pEntry->number] & pEntry->mask) != 0) ? 1.0f : 0.0f;
            break;
        case eGPT_Button:
            ret = (float)_source->hwButtonValues[pEntry->number];
            break;
        case eGPT_Axis:
            ret = (float)_source->hwAxesValues[pEntry->number] / 32768.0f;
            pAxis[pEntry->number] = true;
            break;
        default:
            break;
    }

    return ret;
}

static void updateFromDBcontroler(GMGamePad* _target, const linuxGamepad* _source)
{
    int numButtons = (int)_source->nbuttons + 17;
    int numAxes    = (int)_source->naxes + 4;

    float* buttons      = (float*)alloca((size_t)numButtons * sizeof(float));
    float* axes         = (float*)alloca((size_t)numAxes * sizeof(float));
    bool*  pButtonsUsed = (bool*)alloca((size_t)numButtons * sizeof(bool));
    bool*  pAxesUsed    = (bool*)alloca((size_t)numAxes * sizeof(bool));

    memset(pButtonsUsed, 0, (size_t)numButtons * sizeof(bool));
    memset(pAxesUsed, 0, (size_t)numAxes * sizeof(bool));
    memset(buttons, 0, (size_t)numButtons * sizeof(float));
    memset(axes, 0, (size_t)numAxes * sizeof(float));

    buttons[0]  = getButtonEntryFromSource(_source, eGPUID_A,             pButtonsUsed, pAxesUsed);
    buttons[1]  = getButtonEntryFromSource(_source, eGPUID_B,             pButtonsUsed, pAxesUsed);
    buttons[2]  = getButtonEntryFromSource(_source, eGPUID_X,             pButtonsUsed, pAxesUsed);
    buttons[3]  = getButtonEntryFromSource(_source, eGPUID_Y,             pButtonsUsed, pAxesUsed);
    buttons[4]  = getButtonEntryFromSource(_source, eGPUID_LEFTSHOULDER,  pButtonsUsed, pAxesUsed);
    buttons[5]  = getButtonEntryFromSource(_source, eGPUID_RIGHTSHOULDER, pButtonsUsed, pAxesUsed);
    buttons[6]  = getButtonEntryFromSource(_source, eGPUID_LEFTTRIGGER,   pButtonsUsed, pAxesUsed);
    buttons[7]  = getButtonEntryFromSource(_source, eGPUID_RIGHTTRIGGER,  pButtonsUsed, pAxesUsed);
    buttons[8]  = getButtonEntryFromSource(_source, eGPUID_GUIDE,         pButtonsUsed, pAxesUsed);
    buttons[9]  = getButtonEntryFromSource(_source, eGPUID_START,         pButtonsUsed, pAxesUsed);
    buttons[10] = getButtonEntryFromSource(_source, eGPUID_LEFTSTICK,     pButtonsUsed, pAxesUsed);
    buttons[11] = getButtonEntryFromSource(_source, eGPUID_RIGHTSTICK,    pButtonsUsed, pAxesUsed);
    buttons[12] = getButtonEntryFromSource(_source, eGPUID_DPUP,          pButtonsUsed, pAxesUsed);
    buttons[13] = getButtonEntryFromSource(_source, eGPUID_DPDOWN,        pButtonsUsed, pAxesUsed);
    buttons[14] = getButtonEntryFromSource(_source, eGPUID_DPLEFT,        pButtonsUsed, pAxesUsed);
    buttons[15] = getButtonEntryFromSource(_source, eGPUID_DPRIGHT,       pButtonsUsed, pAxesUsed);
    buttons[16] = getButtonEntryFromSource(_source, eGPUID_BACK,          pButtonsUsed, pAxesUsed);

    axes[0] = getAxisEntryFromSource(_source, eGPUID_LEFTX,  pButtonsUsed, pAxesUsed);
    axes[1] = getAxisEntryFromSource(_source, eGPUID_LEFTY,  pButtonsUsed, pAxesUsed);
    axes[2] = getAxisEntryFromSource(_source, eGPUID_RIGHTX, pButtonsUsed, pAxesUsed);
    axes[3] = getAxisEntryFromSource(_source, eGPUID_RIGHTY, pButtonsUsed, pAxesUsed);

    float* pB           = &buttons[17];
    float* pE           = &buttons[numButtons];
    const uint8* pOB    = _source->hwButtonValues;
    bool*  pU           = pButtonsUsed;
    int    nButtonsUsed = 0;

    for (int i = 0; i < numButtons; ++i)
    {
        if (!*pU)
        {
            if (pB < pE)
            {
                *pB++ = (float)(*pOB);
            }
        }
        else
        {
            ++nButtonsUsed;
        }
        ++pOB;
        ++pU;
    }

    float* pA        = &axes[4];
    float* pAE       = &axes[numAxes];
    const int16* pOA = _source->hwAxesValues;
    bool*  pAU       = pAxesUsed;
    int    nAxesUsed = 0;

    for (int i = 0; i < numAxes; ++i)
    {
        if (!*pAU)
        {
            if (pA < pAE)
            {
                *pA++ = (float)(*pOA) / 32768.0f;
            }
        }
        else
        {
            ++nAxesUsed;
        }
        ++pOA;
        ++pAU;
    }

    _target->UpdateCounts((int)_source->nbuttons + 17 - nButtonsUsed, (int)_source->naxes + 4 - nAxesUsed);
    _target->Update(buttons, axes);
    _target->SetConnected(true);
}

void GamepadUpdateM()
{
    ++snGamepadDetect;
    GMGamePad** ppPads = GMGamePad::GamePads();

    for (int i = 0; i < 32; ++i)
    {
        linuxGamepad* pPad = &sLinuxGamepads[i];
        if (pPad->fd >= 0)
        {
            if (access(pPad->pFilename, F_OK) == -1)
            {
                pPad->fd = -1;
                ppPads[i]->SetConnected(false);
            }
            else
            {
                UpdateGamepad(pPad);
                if (pPad->pMapping != NULL)
                {
                    updateFromDBcontroler(ppPads[i], pPad);
                }
            }
        }
        else if (i == (snGamepadDetect % 32))
        {
            DetectGamepad(i, ppPads[i]);
        }
    }
}

bool GamepadSupportedM()
{
    return true;
}

int TranslateGamepadButtonM(int _deviceIndex, int _buttonIndex)
{
    (void)_deviceIndex;
    if (_buttonIndex >= 0x8000)
    {
        switch (_buttonIndex)
        {
            case gp_face1:      return 0;
            case gp_face2:      return 1;
            case gp_face3:      return 2;
            case gp_face4:      return 3;
            case gp_shoulderl:  return 4;
            case gp_shoulderr:  return 5;
            case gp_shoulderlb: return 6;
            case gp_shoulderrb: return 7;
            case gp_select:     return 8;
            case gp_start:      return 9;
            case gp_stickl:     return 10;
            case gp_stickr:     return 11;
            case gp_padu:       return 12;
            case gp_padd:       return 13;
            case gp_padl:       return 14;
            case gp_padr:       return 15;
            default:            return _buttonIndex;
        }
    }
    return _buttonIndex;
}

int TranslateGamepadAxisM(int _deviceIndex, int _axisIndex)
{
    (void)_deviceIndex;
    if (_axisIndex >= 0x8000)
    {
        switch (_axisIndex)
        {
            case gp_axislh: return 0;
            case gp_axislv: return 1;
            case gp_axisrh: return 2;
            case gp_axisrv: return 3;
            default:        return _axisIndex;
        }
    }
    return _axisIndex;
}
