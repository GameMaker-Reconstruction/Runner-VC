// ============================================================================
// Files/Event/Event_Name.cpp
// ============================================================================

#include <stdio.h>
#include "Files/Event/Event_Name.h"

#include "Files/Object/Object_Class.h"


#include "Files/Object/Object_Main.h"


// ============================================================================
// Static formatting scratch buffers (Event_Name.cpp:35-36)
// ============================================================================

static char s_event[512];
static char s_key[64];

// ============================================================================
// Step event subtype name (Event_Name.cpp:49-58)
// ============================================================================

String StepToStr(int val)
{
    String Result = "";
    switch (val)
    {
    case EVENT_STEP_NORMAL:
        Result = "";
        break;
    case EVENT_STEP_BEGIN:
        Result = "Begin";
        break;
    case EVENT_STEP_END:
        Result = "End";
        break;
    }
    return Result;
}

// ============================================================================
// Virtual key code to display string (Event_Name.cpp:71-125)
// ============================================================================

String KeyToStr(int val)
{
    String Result = "<unknown>";
    switch (val)
    {
    case 0:   Result = "<no key>";    break;
    case 1:   Result = "<any key>";   break;
    case 8:   Result = "<Backspace>"; break;
    case 9:   Result = "<Tab>";       break;
    case 13:  Result = "<Enter>";     break;
    case 16:  Result = "<Shift>";     break;
    case 17:  Result = "<Ctrl>";      break;
    case 18:  Result = "<Alt>";       break;
    case 27:  Result = "<Escape>";    break;
    case 32:  Result = "<Space>";     break;
    case 33:  Result = "<Page Up>";   break;
    case 34:  Result = "<Page Down>"; break;
    case 35:  Result = "<End>";       break;
    case 36:  Result = "<Home>";      break;
    case 37:  Result = "<Left>";      break;
    case 38:  Result = "<Up>";        break;
    case 39:  Result = "<Right>";     break;
    case 40:  Result = "<Down>";      break;
    case 45:  Result = "<Insert>";    break;
    case 46:  Result = "<Delete>";    break;
    case 106: Result = "Keypad *";    break;
    case 107: Result = "Keypad +";    break;
    case 109: Result = "Keypad -";    break;
    case 110: Result = "Keypad .";    break;
    case 111: Result = "Keypad /";    break;
    default:
        Result = "<unknown>";
        if ((val >= '0') && (val <= '9'))
        {
            snprintf(s_key, sizeof(s_key), "%c-key", (char)val);
            Result = s_key;
        }
        if ((val >= 'A') && (val <= 'Z'))
        {
            snprintf(s_key, sizeof(s_key), "%c-key", (char)val);
            Result = s_key;
        }
        else if ((val >= 96) && (val <= 105))
        {
            snprintf(s_key, sizeof(s_key), "Keypad-%d", val - 96);
            Result = s_key;
        }
        else if ((val >= 112) && (val <= 123))
        {
            snprintf(s_key, sizeof(s_key), "F%d", val - 111);
            Result = s_key;
        }
        break;
    }
    return Result;
}

// ============================================================================
// Mouse / joystick event subtype name (Event_Name.cpp:138-193)
// ============================================================================

String MouseToStr(int val)
{
    String Result = "<unknown>";
    switch (val)
    {
    case 0:  Result = "Left Button";         break;
    case 1:  Result = "Right Button";        break;
    case 2:  Result = "Middle Button";       break;
    case 3:  Result = "No Button";           break;
    case 4:  Result = "Left Pressed";        break;
    case 5:  Result = "Right Pressed";       break;
    case 6:  Result = "Middle Pressed";      break;
    case 7:  Result = "Left Released";       break;
    case 8:  Result = "Right Released";      break;
    case 9:  Result = "Middle Released";     break;
    case 10: Result = "Mouse Enter";         break;
    case 11: Result = "Mouse Leave";         break;
    case 16: Result = "Joystick 1 Left";     break;
    case 17: Result = "Joystick 1 Right";    break;
    case 18: Result = "Joystick 1 Up";       break;
    case 19: Result = "Joystick 1 Down";     break;
    case 21: Result = "Joystick 1 Button 1"; break;
    case 22: Result = "Joystick 1 Button 2"; break;
    case 23: Result = "Joystick 1 Button 3"; break;
    case 24: Result = "Joystick 1 Button 4"; break;
    case 25: Result = "Joystick 1 Button 5"; break;
    case 26: Result = "Joystick 1 Button 6"; break;
    case 27: Result = "Joystick 1 Button 7"; break;
    case 28: Result = "Joystick 1 Button 8"; break;
    case 31: Result = "Joystick 2 Left";     break;
    case 32: Result = "Joystick 2 Right";    break;
    case 33: Result = "Joystick 2 Up";       break;
    case 34: Result = "Joystick 2 Down";     break;
    case 36: Result = "Joystick 2 Button 1"; break;
    case 37: Result = "Joystick 2 Button 2"; break;
    case 38: Result = "Joystick 2 Button 3"; break;
    case 39: Result = "Joystick 2 Button 4"; break;
    case 40: Result = "Joystick 2 Button 5"; break;
    case 41: Result = "Joystick 2 Button 6"; break;
    case 42: Result = "Joystick 2 Button 7"; break;
    case 43: Result = "Joystick 2 Button 8"; break;
    case 50: Result = "Glob Left Button";    break;
    case 51: Result = "Glob Right Button";   break;
    case 52: Result = "Glob Middle Button";  break;
    case 53: Result = "Glob Left Pressed";   break;
    case 54: Result = "Glob Right Pressed";  break;
    case 55: Result = "Glob Middle Pressed"; break;
    case 56: Result = "Glob Left Released";  break;
    case 57: Result = "Glob Right Released"; break;
    case 58: Result = "Glob Middle Released"; break;
    case 60: Result = "Mouse Wheel Up";      break;
    case 61: Result = "Mouse Wheel Down";    break;
    default: Result = "<unknown>";           break;
    }
    return Result;
}

// ============================================================================
// Other event subtype name (Event_Name.cpp:206-257)
// ============================================================================

String OtherToStr(int val)
{
    String Result = "<unknown>";
    switch (val)
    {
    case 0:  Result = "Outside Room";       break;
    case 1:  Result = "Intersect Boundary"; break;
    case 2:  Result = "Game Start";         break;
    case 3:  Result = "Game End";           break;
    case 4:  Result = "Room Start";         break;
    case 5:  Result = "Room End";           break;
    case 6:  Result = "No More Lives";      break;
    case 7:  Result = "Animation End";      break;
    case 8:  Result = "End Of Path";        break;
    case 9:  Result = "No More Health";     break;
    case 10: Result = "User Defined 0";     break;
    case 11: Result = "User Defined 1";     break;
    case 12: Result = "User Defined 2";     break;
    case 13: Result = "User Defined 3";     break;
    case 14: Result = "User Defined 4";     break;
    case 15: Result = "User Defined 5";     break;
    case 16: Result = "User Defined 6";     break;
    case 17: Result = "User Defined 7";     break;
    case 18: Result = "User Defined 8";     break;
    case 19: Result = "User Defined 9";     break;
    case 20: Result = "User Defined 10";    break;
    case 21: Result = "User Defined 11";    break;
    case 22: Result = "User Defined 12";    break;
    case 23: Result = "User Defined 13";    break;
    case 24: Result = "User Defined 14";    break;
    case 25: Result = "User Defined 15";    break;
    case 30: Result = "Close Button";       break;
    case 40: Result = "Outside View 0";     break;
    case 41: Result = "Outside View 1";     break;
    case 42: Result = "Outside View 2";     break;
    case 43: Result = "Outside View 3";     break;
    case 44: Result = "Outside View 4";     break;
    case 45: Result = "Outside View 5";     break;
    case 46: Result = "Outside View 6";     break;
    case 47: Result = "Outside View 7";     break;
    case 50: Result = "Boundary View 0";    break;
    case 51: Result = "Boundary View 1";    break;
    case 52: Result = "Boundary View 2";    break;
    case 53: Result = "Boundary View 3";    break;
    case 54: Result = "Boundary View 4";    break;
    case 55: Result = "Boundary View 5";    break;
    case 56: Result = "Boundary View 6";    break;
    case 57: Result = "Boundary View 7";    break;
    case 58: Result = "Animation Update";   break;
    default: Result = "<unknown>";          break;
    }
    return Result;
}

// ============================================================================
// Asynchronous / Web event subtype name (Event_Name.cpp:270-289)
// ============================================================================

String WebToStr(int _enumb)
{
    String Result = "<unknown>";
    switch (_enumb)
    {
    case EVENT_OTHER_WEB_IMAGE_LOAD:    Result = "Image Loaded";    break;
    case 61:                            Result = "Sound Loaded";    break;
    case EVENT_OTHER_WEB_ASYNC:         Result = "HTTP";            break;
    case EVENT_OTHER_DIALOG_ASYNC:      Result = "Dialog";          break;
    case EVENT_OTHER_WEB_IAP:           Result = "IAP";             break;
    case EVENT_OTHER_WEB_CLOUD:         Result = "Cloud";           break;
    case EVENT_OTHER_WEB_NETWORKING:    Result = "Networking";      break;
    case EVENT_OTHER_WEB_STEAM:         Result = "Steam";           break;
    case EVENT_OTHER_SOCIAL:            Result = "Social";          break;
    case EVENT_OTHER_PUSH_NOTIFICATION: Result = "Push";            break;
    case EVENT_OTHER_ASYNC_SAVE_LOAD:   Result = "Save-Load";       break;
    case EVENT_OTHER_AUDIO_RECORDING:   Result = "Audio Recording"; break;
    case EVENT_OTHER_AUDIO_PLAYBACK:    Result = "Audio Playback";  break;
    case EVENT_OTHER_SYSTEM_EVENT:      Result = "System Event";    break;
    default:                            Result = "<unknown>";       break;
    }
    return Result;
}

// ============================================================================
// Full descriptive event name (Event_Name.cpp:304-361)
// ============================================================================

String Get_Event_Name(int etype, int enumb)
{
    String Result = "<Unknown Event>";
    switch (etype)
    {
    case EVENT_CREATE:
        Result = "Create Event";
        break;
    case EVENT_DESTROY:
        Result = "Destroy Event";
        break;
    case EVENT_ALARM:
        snprintf(s_event, sizeof(s_event), "Alarm Event for alarm %d", enumb);
        Result = s_event;
        break;
    case EVENT_STEP:
        // Original Runner formatting preserved verbatim from binary .rodata
        snprintf(s_event, sizeof(s_event), " Step Event%d", enumb);
        Result = s_event;
        break;
    case EVENT_COLLISION:
        // Original Runner formatting preserved verbatim from binary .rodata
        snprintf(s_event, sizeof(s_event), " Step Event%s", Object_Name(enumb));
        Result = s_event;
        break;
    case EVENT_KEYBOARD:
        snprintf(s_event, sizeof(s_event), "%s%s%s", "Keyboard Event for ", KeyToStr(enumb), " Key");
        Result = s_event;
        break;
    case EVENT_MOUSE:
        snprintf(s_event, sizeof(s_event), "%s%s", "Mouse Event for ", MouseToStr(enumb));
        Result = s_event;
        break;
    case EVENT_OTHER:
        if (enumb < EVENT_OTHER_WEB_IMAGE_LOAD)
        {
            snprintf(s_event, sizeof(s_event), "%s%s", "Other Event: ", OtherToStr(enumb));
        }
        else
        {
            snprintf(s_event, sizeof(s_event), "Async Event: %s", WebToStr(enumb));
        }
        Result = s_event;
        break;
    case EVENT_DRAW:
        Result = "Draw Event";
        break;
    case EVENT_KEYPRESS:
        snprintf(s_event, sizeof(s_event), "%s%s%s", "Key Press Event for ", KeyToStr(enumb), " Key");
        Result = s_event;
        break;
    case EVENT_KEYRELEASE:
        snprintf(s_event, sizeof(s_event), "%s%s%s", "Key Release Event for ", KeyToStr(enumb), " Key");
        Result = s_event;
        break;
    case EVENT_PRE_CREATE:
        Result = "PreCreate Event";
        break;
    default:
        Result = "<Unknown Event>";
        break;
    }
    return Result;
}

// ============================================================================
// Compact event name (Event_Name.cpp:375-428)
// ============================================================================

String Get_Event_Name_Short(int etype, int enumb)
{
    String Result = "<Unknown Event>";
    switch (etype)
    {
    case EVENT_CREATE:
        Result = "Create";
        break;
    case EVENT_DESTROY:
        Result = "Destroy";
        break;
    case EVENT_ALARM:
        snprintf(s_event, sizeof(s_event), "Alarm %d", enumb);
        Result = s_event;
        break;
    case EVENT_STEP:
        snprintf(s_event, sizeof(s_event), "%s%s", StepToStr(enumb), "Step");
        Result = s_event;
        break;
    case EVENT_COLLISION:
        Result = Object_Name(enumb);
        break;
    case EVENT_KEYBOARD:
        Result = KeyToStr(enumb);
        break;
    case EVENT_MOUSE:
        Result = MouseToStr(enumb);
        break;
    case EVENT_OTHER:
        if (enumb < EVENT_OTHER_WEB_IMAGE_LOAD)
        {
            Result = OtherToStr(enumb);
        }
        else
        {
            Result = WebToStr(enumb);
        }
        break;
    case EVENT_DRAW:
        Result = "Draw";
        break;
    case EVENT_KEYPRESS:
        snprintf(s_event, sizeof(s_event), "%s%s", "press ", KeyToStr(enumb));
        Result = s_event;
        break;
    case EVENT_KEYRELEASE:
        snprintf(s_event, sizeof(s_event), "%s%s", "release ", KeyToStr(enumb));
        Result = s_event;
        break;
    case EVENT_PRE_CREATE:
        Result = "PreCreate";
        break;
    default:
        Result = "<Unknown Event>";
        break;
    }
    return Result;
}
