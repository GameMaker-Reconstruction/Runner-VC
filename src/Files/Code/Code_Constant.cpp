// ============================================================================
// Files/Code/Code_Constant.cpp
// Built-in GML constant registration (all 515 built-in constants verified
// bit-exact against linux_runner_dwarf.elf), user-defined constant validation,
// and asset/constant name resolution.
// ============================================================================

#include <stdio.h>
#include <string.h>
#if !defined(_WIN32)
#include <strings.h>

#endif
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/VCL.h"
#include "Files/Base/Utils.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Option/Option_Main.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Background/Background_Main.h"
#include "Files/Path/Path_Main.h"
#include "Files/Font/Font_Main.h"
#include "Files/TimeLine/TimeLine_Main.h"
#include "Files/Script/Script_Main.h"
#include "Files/Object/Object_Main.h"
#include "Files/Room/Room_Main.h"
#include "Files/Code/Code_Constant.h"

// External asset lookups & feature flags from later layers
int  Sound_Find(String name);
int  Audio_Find(String name);
int  Shader_Find(String name);
void InitYoYoFunctionConstants();

extern bool g_isZeus;
extern bool g_SteamWorkshop;

// ============================================================================
// Global constant table storage (Files/Code/Code_Constant.cpp:61-63)
// ============================================================================

String* const_names  = NULL;
RValue* const_values = NULL;
int     const_numb   = 0;

// ============================================================================
// Constant registration & validation helpers
// ============================================================================

void AddConstant(String name, RValue* val)
{
    MemoryManager::SetLength((void**)&const_names, sizeof(String) * (size_t)(const_numb + 1), __FILE__, __LINE__);
    MemoryManager::SetLength((void**)&const_values, sizeof(RValue) * (size_t)(const_numb + 1), __FILE__, __LINE__);

    int idx = const_numb++;
    if (const_names[idx] != NULL)
    {
        YYFree(const_names[idx]);
    }
    const_names[idx] = YYStrDup(name);

    PushContextStack(NULL);
    COPY_RValue(&const_values[const_numb - 1], val);
    PopContextStack();
}

void AddRealConstant(String name, double val)
{
    RValue rv;
    rv.kind = VALUE_REAL;
    rv.val  = val;
    AddConstant(name, &rv);
}

void AddStringConstant(String name, String val)
{
    RValue rv;
    YYSetString(&rv, val);
    AddConstant(name, &rv);
}

bool CheckConstName(String str)
{
    char c0 = str[0];
    if (c0 == '\0')
    {
        return false;
    }

    if (!(((c0 >= 'a') && (c0 <= 'z')) || ((c0 >= 'A') && (c0 <= 'Z')) || (c0 == '_')))
    {
        return false;
    }

    for (int i = 1; i < (int)strlen(str); ++i)
    {
        char c = str[i];
        if (!(((c >= 'a') && (c <= 'z')) ||
              ((c >= 'A') && (c <= 'Z')) ||
              ((c >= '0') && (c <= '9')) ||
              (c == '_')))
        {
            return false;
        }
    }

    return true;
}

// ============================================================================
// Constant & asset name lookup
// ============================================================================

bool Code_Constant_Find(String name, RValue* val)
{
    val->kind = VALUE_REAL;
    val->val  = -1.0;

    int idx;
    if ((idx = Sprite_Find(name)) >= 0)     { val->val = (double)idx; return true; }
    if ((idx = Sound_Find(name)) >= 0)      { val->val = (double)idx; return true; }
    if ((idx = Object_Find(name)) >= 0)     { val->val = (double)idx; return true; }
    if ((idx = Audio_Find(name)) >= 0)      { val->val = (double)idx; return true; }
    if ((idx = Background_Find(name)) >= 0) { val->val = (double)idx; return true; }
    if ((idx = Path_Find(name)) >= 0)       { val->val = (double)idx; return true; }
    if ((idx = Font_Find(name)) >= 0)       { val->val = (double)idx; return true; }
    if ((idx = TimeLine_Find(name)) >= 0)   { val->val = (double)idx; return true; }
    if ((idx = Script_Find(name)) >= 0)     { val->val = (double)idx; return true; }
    if ((idx = Room_Find(name)) >= 0)       { val->val = (double)idx; return true; }
    if ((idx = Shader_Find(name)) >= 0)     { val->val = (double)idx; return true; }

    for (int i = const_numb - 1; i >= 0; --i)
    {
        if (strcmp(const_names[i], name) == 0)
        {
            PushContextStack(NULL);
            COPY_RValue(val, &const_values[i]);
            PopContextStack();
            return true;
        }
    }

    return false;
}

RValue* Code_Constant_Find_IgnoreCase(const char* pName)
{
    for (int i = const_numb - 1; i >= 0; --i)
    {
        if (strcasecmp(const_names[i], pName) == 0)
        {
            return &const_values[i];
        }
    }
    return NULL;
}

bool Code_Constant_Add(String name, String value)
{
    (void)value;

    String trimmed = NULL;
    RValue val;
    memset(&val, 0, sizeof(RValue));

    Trim(trimmed, name);

    if (!CheckConstName(trimmed))
    {
        char msg[1024];
        snprintf(msg, sizeof(msg), "Constant name %s  is not valid.", trimmed);
        ShowMessage(msg);
        if (trimmed != NULL)
        {
            MemoryManager::Free(trimmed);
            trimmed = NULL;
        }
        FREE_RValue(&val);
        return false;
    }

    AddConstant(trimmed, &val);
    FREE_RValue(&val);

    if (trimmed != NULL)
    {
        MemoryManager::Free(trimmed);
        trimmed = NULL;
    }

    return true;
}

bool Code_Constant_Prepare()
{
    for (int i = 0; i < option_const_numb; ++i)
    {
        String val = (option_const_val != NULL) ? option_const_val[i] : NULL;
        if (!Code_Constant_Add(option_const_name[i], val))
        {
            return false;
        }
    }
    return true;
}

// ============================================================================
// Built-in GML constant table initialization (Files/Code/Code_Constant.cpp:334)
// All 515 constants and conditional guards match linux_runner_dwarf.elf verbatim.
// ============================================================================

void INITIALIZE_Code_Constant()
{
    // Scope / boolean / mathematical constants
    AddRealConstant("self", -1);
    AddRealConstant("other", -2);
    AddRealConstant("all", -3);
    AddRealConstant("noone", -4);
    AddRealConstant("global", -5);
    AddRealConstant("local", -7);
    AddRealConstant("true", 1);
    AddRealConstant("false", 0);
    AddRealConstant("pi", (double)3.1415927f);

    // Primitive types
    AddRealConstant("pr_pointlist", 1);
    AddRealConstant("pr_linelist", 2);
    AddRealConstant("pr_linestrip", 3);
    AddRealConstant("pr_trianglelist", 4);
    AddRealConstant("pr_trianglestrip", 5);
    AddRealConstant("pr_trianglefan", 6);

    // Colour constants
    AddRealConstant("c_aqua", 16776960);
    AddRealConstant("c_black", 0);
    AddRealConstant("c_blue", 16711680);
    AddRealConstant("c_dkgray", 4210752);
    AddRealConstant("c_fuchsia", 16711935);
    AddRealConstant("c_gray", 8421504);
    AddRealConstant("c_green", 32768);
    AddRealConstant("c_lime", 65280);
    AddRealConstant("c_ltgray", 12632256);
    AddRealConstant("c_maroon", 128);
    AddRealConstant("c_navy", 8388608);
    AddRealConstant("c_olive", 32896);
    AddRealConstant("c_purple", 8388736);
    AddRealConstant("c_red", 255);
    AddRealConstant("c_silver", 12632256);
    AddRealConstant("c_teal", 8421376);
    AddRealConstant("c_white", 16777215);
    AddRealConstant("c_yellow", 65535);
    AddRealConstant("c_orange", 4235519);

    // Blend mode constants
    AddRealConstant("bm_normal", 0);
    AddRealConstant("bm_add", 1);
    AddRealConstant("bm_max", 2);
    AddRealConstant("bm_subtract", 3);
    AddRealConstant("bm_zero", 1);
    AddRealConstant("bm_one", 2);
    AddRealConstant("bm_src_color", 3);
    AddRealConstant("bm_src_colour", 3);
    AddRealConstant("bm_inv_src_color", 4);
    AddRealConstant("bm_inv_src_colour", 4);
    AddRealConstant("bm_src_alpha", 5);
    AddRealConstant("bm_inv_src_alpha", 6);
    AddRealConstant("bm_dest_alpha", 7);
    AddRealConstant("bm_inv_dest_alpha", 8);
    AddRealConstant("bm_dest_color", 9);
    AddRealConstant("bm_dest_colour", 9);
    AddRealConstant("bm_inv_dest_colour", 10);
    AddRealConstant("bm_src_alpha_sat", 11);

    if (g_isZeus)
    {
        AddRealConstant("tf_point", 0);
        AddRealConstant("tf_linear", 1);
        AddRealConstant("tf_anisotropic", 2);
        AddRealConstant("mip_off", 0);
        AddRealConstant("mip_on", 1);
        AddRealConstant("mip_markedonly", 2);
    }

    // Audio constants
    AddRealConstant("audio_falloff_none", 0);
    AddRealConstant("audio_falloff_inverse_distance", 1);
    AddRealConstant("audio_falloff_inverse_distance_clamped", 2);
    AddRealConstant("audio_falloff_linear_distance", 3);
    AddRealConstant("audio_falloff_linear_distance_clamped", 4);
    AddRealConstant("audio_falloff_exponent_distance", 5);
    AddRealConstant("audio_falloff_exponent_distance_clamped", 6);
    AddRealConstant("audio_old_system", 0);
    AddRealConstant("audio_new_system", 1);
    AddRealConstant("audio_mono", 0);
    AddRealConstant("audio_stereo", 1);
    AddRealConstant("audio_3d", 2);

    // Font alignment constants
    AddRealConstant("fa_left", 0);
    AddRealConstant("fa_center", 1);
    AddRealConstant("fa_right", 2);
    AddRealConstant("fa_top", 0);
    AddRealConstant("fa_middle", 1);
    AddRealConstant("fa_bottom", 2);

    // Mouse button constants
    AddRealConstant("mb_any", -1);
    AddRealConstant("mb_none", 0);
    AddRealConstant("mb_left", 1);
    AddRealConstant("mb_right", 2);
    AddRealConstant("mb_middle", 3);

    // Virtual key constants
    AddRealConstant("vk_nokey", 0);
    AddRealConstant("vk_anykey", 1);
    AddRealConstant("vk_enter", 13);
    AddRealConstant("vk_return", 13);
    AddRealConstant("vk_shift", 16);
    AddRealConstant("vk_control", 17);
    AddRealConstant("vk_alt", 18);
    AddRealConstant("vk_escape", 27);
    AddRealConstant("vk_space", 32);
    AddRealConstant("vk_backspace", 8);
    AddRealConstant("vk_tab", 9);
    AddRealConstant("vk_pause", 19);
    AddRealConstant("vk_printscreen", 44);
    AddRealConstant("vk_left", 37);
    AddRealConstant("vk_right", 39);
    AddRealConstant("vk_up", 38);
    AddRealConstant("vk_down", 40);
    AddRealConstant("vk_home", 36);
    AddRealConstant("vk_end", 35);
    AddRealConstant("vk_delete", 46);
    AddRealConstant("vk_insert", 45);
    AddRealConstant("vk_pageup", 33);
    AddRealConstant("vk_pagedown", 34);
    AddRealConstant("vk_f1", 112);
    AddRealConstant("vk_f2", 113);
    AddRealConstant("vk_f3", 114);
    AddRealConstant("vk_f4", 115);
    AddRealConstant("vk_f5", 116);
    AddRealConstant("vk_f6", 117);
    AddRealConstant("vk_f7", 118);
    AddRealConstant("vk_f8", 119);
    AddRealConstant("vk_f9", 120);
    AddRealConstant("vk_f10", 121);
    AddRealConstant("vk_f11", 128);
    AddRealConstant("vk_f12", 129);
    AddRealConstant("vk_numpad0", 96);
    AddRealConstant("vk_numpad1", 97);
    AddRealConstant("vk_numpad2", 98);
    AddRealConstant("vk_numpad3", 99);
    AddRealConstant("vk_numpad4", 100);
    AddRealConstant("vk_numpad5", 101);
    AddRealConstant("vk_numpad6", 102);
    AddRealConstant("vk_numpad7", 103);
    AddRealConstant("vk_numpad8", 104);
    AddRealConstant("vk_numpad9", 105);
    AddRealConstant("vk_divide", 111);
    AddRealConstant("vk_multiply", 106);
    AddRealConstant("vk_subtract", 109);
    AddRealConstant("vk_add", 107);
    AddRealConstant("vk_decimal", 110);
    AddRealConstant("vk_lshift", 160);
    AddRealConstant("vk_lcontrol", 162);
    AddRealConstant("vk_lalt", 164);
    AddRealConstant("vk_rshift", 161);
    AddRealConstant("vk_rcontrol", 163);
    AddRealConstant("vk_ralt", 165);

    // Gamepad constants
    AddRealConstant("gp_face1", 32769);
    AddRealConstant("gp_face2", 32770);
    AddRealConstant("gp_face3", 32771);
    AddRealConstant("gp_face4", 32772);
    AddRealConstant("gp_shoulderl", 32773);
    AddRealConstant("gp_shoulderr", 32774);
    AddRealConstant("gp_shoulderlb", 32775);
    AddRealConstant("gp_shoulderrb", 32776);
    AddRealConstant("gp_select", 32777);
    AddRealConstant("gp_start", 32778);
    AddRealConstant("gp_stickl", 32779);
    AddRealConstant("gp_stickr", 32780);
    AddRealConstant("gp_padu", 32781);
    AddRealConstant("gp_padd", 32782);
    AddRealConstant("gp_padl", 32783);
    AddRealConstant("gp_padr", 32784);
    AddRealConstant("gp_axislh", 32785);
    AddRealConstant("gp_axislv", 32786);
    AddRealConstant("gp_axisrh", 32787);
    AddRealConstant("gp_axisrv", 32788);

    // Event type constants
    AddRealConstant("ev_create", 0);
    AddRealConstant("ev_destroy", 1);
    AddRealConstant("ev_clean_up", 12);
    AddRealConstant("ev_step", 3);
    AddRealConstant("ev_alarm", 2);
    AddRealConstant("ev_keyboard", 5);
    AddRealConstant("ev_mouse", 6);
    AddRealConstant("ev_collision", 4);
    AddRealConstant("ev_other", 7);
    AddRealConstant("ev_draw", 8);
    AddRealConstant("ev_keypress", 9);
    AddRealConstant("ev_keyrelease", 10);
    AddRealConstant("ev_trigger", 11);

    if (g_isZeus)
    {
        AddRealConstant("ev_cleanup", 12);
        AddRealConstant("ev_gesture", 13);
        AddRealConstant("ev_pre_create", 14);
    }

    // Mouse / joystick event number constants
    AddRealConstant("ev_left_button", 0);
    AddRealConstant("ev_right_button", 1);
    AddRealConstant("ev_middle_button", 2);
    AddRealConstant("ev_no_button", 3);
    AddRealConstant("ev_left_press", 4);
    AddRealConstant("ev_right_press", 5);
    AddRealConstant("ev_middle_press", 6);
    AddRealConstant("ev_left_release", 7);
    AddRealConstant("ev_right_release", 8);
    AddRealConstant("ev_middle_release", 9);
    AddRealConstant("ev_mouse_enter", 10);
    AddRealConstant("ev_mouse_leave", 11);
    AddRealConstant("ev_global_press", 12);
    AddRealConstant("ev_global_release", 13);
    AddRealConstant("ev_joystick1_left", 16);
    AddRealConstant("ev_joystick1_right", 17);
    AddRealConstant("ev_joystick1_up", 18);
    AddRealConstant("ev_joystick1_down", 19);
    AddRealConstant("ev_joystick1_button1", 21);
    AddRealConstant("ev_joystick1_button2", 22);
    AddRealConstant("ev_joystick1_button3", 23);
    AddRealConstant("ev_joystick1_button4", 24);
    AddRealConstant("ev_joystick1_button5", 25);
    AddRealConstant("ev_joystick1_button6", 26);
    AddRealConstant("ev_joystick1_button7", 27);
    AddRealConstant("ev_joystick1_button8", 28);
    AddRealConstant("ev_joystick2_left", 31);
    AddRealConstant("ev_joystick2_right", 32);
    AddRealConstant("ev_joystick2_up", 33);
    AddRealConstant("ev_joystick2_down", 34);
    AddRealConstant("ev_joystick2_button1", 36);
    AddRealConstant("ev_joystick2_button2", 37);
    AddRealConstant("ev_joystick2_button3", 38);
    AddRealConstant("ev_joystick2_button4", 39);
    AddRealConstant("ev_joystick2_button5", 40);
    AddRealConstant("ev_joystick2_button6", 41);
    AddRealConstant("ev_joystick2_button7", 42);
    AddRealConstant("ev_joystick2_button8", 43);
    AddRealConstant("ev_global_left_button", 50);
    AddRealConstant("ev_global_right_button", 51);
    AddRealConstant("ev_global_middle_button", 52);
    AddRealConstant("ev_global_left_press", 53);
    AddRealConstant("ev_global_right_press", 54);
    AddRealConstant("ev_global_middle_press", 55);
    AddRealConstant("ev_global_left_release", 56);
    AddRealConstant("ev_global_right_release", 57);
    AddRealConstant("ev_global_middle_release", 58);
    AddRealConstant("ev_mouse_wheel_up", 60);
    AddRealConstant("ev_mouse_wheel_down", 61);

    // Other / user / step event number constants
    AddRealConstant("ev_outside", 0);
    AddRealConstant("ev_boundary", 1);
    AddRealConstant("ev_game_start", 2);
    AddRealConstant("ev_game_end", 3);
    AddRealConstant("ev_room_start", 4);
    AddRealConstant("ev_room_end", 5);
    AddRealConstant("ev_no_more_lives", 6);
    AddRealConstant("ev_animation_end", 7);
    AddRealConstant("ev_end_of_path", 8);
    AddRealConstant("ev_no_more_health", 9);
    AddRealConstant("ev_user0", 10);
    AddRealConstant("ev_user1", 11);
    AddRealConstant("ev_user2", 12);
    AddRealConstant("ev_user3", 13);
    AddRealConstant("ev_user4", 14);
    AddRealConstant("ev_user5", 15);
    AddRealConstant("ev_user6", 16);
    AddRealConstant("ev_user7", 17);
    AddRealConstant("ev_user8", 18);
    AddRealConstant("ev_user9", 19);
    AddRealConstant("ev_user10", 20);
    AddRealConstant("ev_user11", 21);
    AddRealConstant("ev_user12", 22);
    AddRealConstant("ev_user13", 23);
    AddRealConstant("ev_user14", 24);
    AddRealConstant("ev_user15", 25);
    AddRealConstant("ev_close_button", 30);
    AddRealConstant("ev_step_normal", 0);
    AddRealConstant("ev_step_begin", 1);
    AddRealConstant("ev_step_end", 2);

    if (g_isZeus)
    {
        AddRealConstant("ev_gesture_tap", 0);
        AddRealConstant("ev_gesture_double_tap", 1);
        AddRealConstant("ev_gesture_drag_start", 2);
        AddRealConstant("ev_gesture_dragging", 3);
        AddRealConstant("ev_gesture_drag_end", 4);
        AddRealConstant("ev_gesture_flick", 5);
        AddRealConstant("ev_gesture_pinch_start", 6);
        AddRealConstant("ev_gesture_pinch_in", 7);
        AddRealConstant("ev_gesture_pinch_out", 8);
        AddRealConstant("ev_gesture_pinch_end", 9);
        AddRealConstant("ev_gesture_rotate_start", 10);
        AddRealConstant("ev_gesture_rotating", 11);
        AddRealConstant("ev_gesture_rotate_end", 12);
        AddRealConstant("ev_global_gesture_tap", 64);
        AddRealConstant("ev_global_gesture_double_tap", 65);
        AddRealConstant("ev_global_gesture_drag_start", 66);
        AddRealConstant("ev_global_gesture_dragging", 67);
        AddRealConstant("ev_global_gesture_drag_end", 68);
        AddRealConstant("ev_global_gesture_flick", 69);
        AddRealConstant("ev_global_gesture_pinch_start", 70);
        AddRealConstant("ev_global_gesture_pinch_in", 71);
        AddRealConstant("ev_global_gesture_pinch_out", 72);
        AddRealConstant("ev_global_gesture_pinch_end", 73);
        AddRealConstant("ev_global_gesture_rotate_start", 74);
        AddRealConstant("ev_global_gesture_rotating", 75);
        AddRealConstant("ev_global_gesture_rotate_end", 76);
    }

    // Async event number constants
    AddRealConstant("ev_async", 62);
    AddRealConstant("ev_dialog", 63);
    AddRealConstant("ev_gui", 64);
    AddRealConstant("ev_iap", 66);
    AddRealConstant("ev_cloud", 67);
    AddRealConstant("ev_networking", 68);
    AddRealConstant("ev_steam", 69);
    AddRealConstant("ev_social", 70);
    AddRealConstant("ev_push_notification", 71);
    AddRealConstant("ev_save_load", 72);
    AddRealConstant("ev_audio_recording", 73);
    AddRealConstant("ev_audio_playback", 74);
    AddRealConstant("ev_system_event", 75);

    // External DLL / file attribute / cursor constants
    AddRealConstant("ty_real", 0);
    AddRealConstant("ty_string", 1);

    if (!g_SteamWorkshop)
    {
        AddRealConstant("dll_cdecl", 0);
        AddRealConstant("dll_stdcall", 1);
    }

    AddRealConstant("fa_readonly", 1);
    AddRealConstant("fa_hidden", 2);
    AddRealConstant("fa_sysfile", 4);
    AddRealConstant("fa_volumeid", 8);
    AddRealConstant("fa_directory", 16);
    AddRealConstant("fa_archive", 32);

    AddRealConstant("cr_default", 0);
    AddRealConstant("cr_none", -1);
    AddRealConstant("cr_arrow", -2);
    AddRealConstant("cr_cross", -3);
    AddRealConstant("cr_beam", -4);
    AddRealConstant("cr_size_nesw", -6);
    AddRealConstant("cr_size_ns", -7);
    AddRealConstant("cr_size_nwse", -8);
    AddRealConstant("cr_size_we", -9);
    AddRealConstant("cr_uparrow", -10);
    AddRealConstant("cr_hourglass", -11);
    AddRealConstant("cr_drag", -12);
    AddRealConstant("cr_nodrop", -13);
    AddRealConstant("cr_hsplit", -14);
    AddRealConstant("cr_vsplit", -15);
    AddRealConstant("cr_multidrag", -16);
    AddRealConstant("cr_sqlwait", -17);
    AddRealConstant("cr_no", -18);
    AddRealConstant("cr_appstart", -19);
    AddRealConstant("cr_help", -20);
    AddRealConstant("cr_handpoint", -21);
    AddRealConstant("cr_size_all", -22);

    // Particle / effect constants
    AddRealConstant("pt_shape_pixel", 0);
    AddRealConstant("pt_shape_disk", 1);
    AddRealConstant("pt_shape_square", 2);
    AddRealConstant("pt_shape_line", 3);
    AddRealConstant("pt_shape_star", 4);
    AddRealConstant("pt_shape_circle", 5);
    AddRealConstant("pt_shape_ring", 6);
    AddRealConstant("pt_shape_sphere", 7);
    AddRealConstant("pt_shape_flare", 8);
    AddRealConstant("pt_shape_spark", 9);
    AddRealConstant("pt_shape_explosion", 10);
    AddRealConstant("pt_shape_cloud", 11);
    AddRealConstant("pt_shape_smoke", 12);
    AddRealConstant("pt_shape_snow", 13);
    AddRealConstant("ps_distr_linear", 0);
    AddRealConstant("ps_distr_gaussian", 1);
    AddRealConstant("ps_distr_invgaussian", 2);
    AddRealConstant("ps_shape_rectangle", 0);
    AddRealConstant("ps_shape_ellipse", 1);
    AddRealConstant("ps_shape_diamond", 2);
    AddRealConstant("ps_shape_line", 3);
    AddRealConstant("ps_force_constant", 0);
    AddRealConstant("ps_force_linear", 1);
    AddRealConstant("ps_force_quadratic", 2);
    AddRealConstant("ps_deflect_vertical", 0);
    AddRealConstant("ps_deflect_horizontal", 1);
    AddRealConstant("ps_change_all", 0);
    AddRealConstant("ps_change_shape", 1);
    AddRealConstant("ps_change_motion", 2);
    AddRealConstant("ef_explosion", 0);
    AddRealConstant("ef_ring", 1);
    AddRealConstant("ef_ellipse", 2);
    AddRealConstant("ef_firework", 3);
    AddRealConstant("ef_smoke", 4);
    AddRealConstant("ef_smokeup", 5);
    AddRealConstant("ef_star", 6);
    AddRealConstant("ef_spark", 7);
    AddRealConstant("ef_flare", 8);
    AddRealConstant("ef_cloud", 9);
    AddRealConstant("ef_rain", 10);
    AddRealConstant("ef_snow", 11);

    // Display orientation & OS constants
    AddRealConstant("display_landscape", 0);
    AddRealConstant("display_portrait", 1);
    AddRealConstant("display_landscape_flipped", 2);
    AddRealConstant("display_portrait_flipped", 3);
    AddRealConstant("os_unknown", -1);
    AddRealConstant("os_win32", 0);
    AddRealConstant("os_windows", 0);
    AddRealConstant("os_macosx", 1);

    if (!g_isZeus)
    {
        AddRealConstant("os_psp", 2);
    }

    AddRealConstant("os_ios", 3);
    AddRealConstant("os_android", 4);
    AddRealConstant("os_symbian", 5);
    AddRealConstant("os_linux", 6);
    AddRealConstant("os_winphone", 7);
    AddRealConstant("os_tizen", 8);
    AddRealConstant("os_win8native", 9);
    AddRealConstant("os_wiiu", 10);
    AddRealConstant("os_3ds", 11);
    AddRealConstant("os_psvita", 12);
    AddRealConstant("os_bb10", 13);
    AddRealConstant("os_ps4", 14);
    AddRealConstant("os_xboxone", 15);
    AddRealConstant("os_ps3", 16);
    AddRealConstant("os_xbox360", 17);
    AddRealConstant("os_uwp", 18);
    AddRealConstant("os_tvos", 20);

    // Physics constants
    AddRealConstant("phy_joint_anchor_1_x", 0);
    AddRealConstant("phy_joint_anchor_1_y", 1);
    AddRealConstant("phy_joint_anchor_2_x", 2);
    AddRealConstant("phy_joint_anchor_2_y", 3);
    AddRealConstant("phy_joint_reaction_force_x", 4);
    AddRealConstant("phy_joint_reaction_force_y", 5);
    AddRealConstant("phy_joint_reaction_torque", 6);
    AddRealConstant("phy_joint_angle", 8);
    AddRealConstant("phy_joint_motor_speed", 7);
    AddRealConstant("phy_joint_motor_torque", 9);
    AddRealConstant("phy_joint_max_motor_torque", 10);
    AddRealConstant("phy_joint_translation", 11);
    AddRealConstant("phy_joint_speed", 12);
    AddRealConstant("phy_joint_motor_force", 13);
    AddRealConstant("phy_joint_max_motor_force", 14);
    AddRealConstant("phy_joint_length_1", 15);
    AddRealConstant("phy_joint_length_2", 16);
    AddRealConstant("phy_joint_damping_ratio", 17);
    AddRealConstant("phy_joint_frequency", 18);
    AddRealConstant("phy_debug_render_shapes", 1);
    AddRealConstant("phy_debug_render_joints", 2);
    AddRealConstant("phy_debug_render_coms", 4);
    AddRealConstant("phy_debug_render_aabb", 8);
    AddRealConstant("phy_debug_render_obb", 16);
    AddRealConstant("phy_debug_render_core_shapes", 32);
    AddRealConstant("phy_debug_render_collision_pairs", 64);

    // Audio constants (duplicated in original Runner source)
    AddRealConstant("audio_falloff_none", 0);
    AddRealConstant("audio_falloff_inverse_distance", 1);
    AddRealConstant("audio_falloff_inverse_distance_clamped", 2);
    AddRealConstant("audio_falloff_linear_distance", 3);
    AddRealConstant("audio_falloff_linear_distance_clamped", 4);
    AddRealConstant("audio_falloff_exponent_distance", 5);
    AddRealConstant("audio_falloff_exponent_distance_clamped", 6);
    AddRealConstant("audio_old_system", 0);
    AddRealConstant("audio_new_system", 1);
    AddRealConstant("audio_mono", 0);
    AddRealConstant("audio_stereo", 1);
    AddRealConstant("audio_3d", 2);

    // Matrix constants
    AddRealConstant("matrix_view", 0);
    AddRealConstant("matrix_projection", 1);
    AddRealConstant("matrix_world", 2);

    // Steam overlay, leaderboard, and UGC constants
    AddRealConstant("ov_friends", 0);
    AddRealConstant("ov_community", 1);
    AddRealConstant("ov_players", 2);
    AddRealConstant("ov_settings", 3);
    AddRealConstant("ov_gamegroup", 4);
    AddRealConstant("ov_achievements", 5);
    AddRealConstant("lb_sort_none", 0);
    AddRealConstant("lb_sort_ascending", 1);
    AddRealConstant("lb_sort_descending", 2);
    AddRealConstant("lb_disp_none", 0);
    AddRealConstant("lb_disp_numeric", 1);
    AddRealConstant("lb_disp_time_sec", 2);
    AddRealConstant("lb_disp_time_ms", 3);
    AddRealConstant("ugc_result_success", 1);
    AddRealConstant("ugc_filetype_community", 0);
    AddRealConstant("ugc_filetype_microtrans", 1);
    AddRealConstant("ugc_visibility_public", 0);
    AddRealConstant("ugc_visibility_friends_only", 1);
    AddRealConstant("ugc_visibility_private", 2);
    AddRealConstant("ugc_query_RankedByVote", 0);
    AddRealConstant("ugc_query_RankedByPublicationDate", 1);
    AddRealConstant("ugc_query_AcceptedForGameRankedByAcceptanceDate", 2);
    AddRealConstant("ugc_query_RankedByTrend", 3);
    AddRealConstant("ugc_query_FavoritedByFriendsRankedByPublicationDate", 4);
    AddRealConstant("ugc_query_CreatedByFriendsRankedByPublicationDate", 5);
    AddRealConstant("ugc_query_RankedByNumTimesReported", 6);
    AddRealConstant("ugc_query_CreatedByFollowedUsersRankedByPublicationDate", 7);
    AddRealConstant("ugc_query_NotYetRated", 8);
    AddRealConstant("ugc_query_RankedByTotalVotesAsc", 9);
    AddRealConstant("ugc_query_RankedByVotesUp", 10);
    AddRealConstant("ugc_query_RankedByTextSearch", 11);
    AddRealConstant("ugc_sortorder_CreationOrderDesc", 0);
    AddRealConstant("ugc_sortorder_CreationOrderAsc", 1);
    AddRealConstant("ugc_sortorder_TitleAsc", 2);
    AddRealConstant("ugc_sortorder_LastUpdatedDesc", 3);
    AddRealConstant("ugc_sortorder_SubscriptionDateDesc", 4);
    AddRealConstant("ugc_sortorder_VoteScoreDesc", 5);
    AddRealConstant("ugc_sortorder_ForModeration", 6);
    AddRealConstant("ugc_list_Published", 0);
    AddRealConstant("ugc_list_VotedOn", 1);
    AddRealConstant("ugc_list_VotedUp", 2);
    AddRealConstant("ugc_list_VotedDown", 3);
    AddRealConstant("ugc_list_WillVoteLater", 4);
    AddRealConstant("ugc_list_Favorited", 5);
    AddRealConstant("ugc_list_Subscribed", 6);
    AddRealConstant("ugc_list_UsedOrPlayed", 7);
    AddRealConstant("ugc_list_Followed", 8);
    AddRealConstant("ugc_match_Items", 0);
    AddRealConstant("ugc_match_Items_Mtx", 1);
    AddRealConstant("ugc_match_Items_ReadyToUse", 2);
    AddRealConstant("ugc_match_Collections", 3);
    AddRealConstant("ugc_match_Artwork", 4);
    AddRealConstant("ugc_match_Videos", 5);
    AddRealConstant("ugc_match_Screenshots", 6);
    AddRealConstant("ugc_match_AllGuides", 7);
    AddRealConstant("ugc_match_WebGuides", 8);
    AddRealConstant("ugc_match_IntegratedGuides", 9);
    AddRealConstant("ugc_match_UsableInGame", 10);
    AddRealConstant("ugc_match_ControllerBindings", 11);

    // Date/time and binary buffer constants
    AddRealConstant("timezone_local", 0);
    AddRealConstant("timezone_utc", 1);
    AddRealConstant("buffer_fixed", 0);
    AddRealConstant("buffer_grow", 1);
    AddRealConstant("buffer_wrap", 2);
    AddRealConstant("buffer_fast", 3);
    AddRealConstant("buffer_vbuffer", 4);
    AddRealConstant("buffer_network", 5);
    AddRealConstant("buffer_u8", 1);
    AddRealConstant("buffer_s8", 2);
    AddRealConstant("buffer_u16", 3);
    AddRealConstant("buffer_s16", 4);
    AddRealConstant("buffer_u32", 5);
    AddRealConstant("buffer_s32", 6);
    AddRealConstant("buffer_f16", 7);
    AddRealConstant("buffer_f32", 8);
    AddRealConstant("buffer_f64", 9);
    AddRealConstant("buffer_bool", 10);
    AddRealConstant("buffer_string", 11);
    AddRealConstant("buffer_u64", 12);
    AddRealConstant("buffer_text", 13);
    AddRealConstant("buffer_seek_start", 0);
    AddRealConstant("buffer_seek_relative", 1);
    AddRealConstant("buffer_seek_end", 2);
    AddRealConstant("buffer_surface_copy", 0);

    InitYoYoFunctionConstants();
}

void FINALIZE_Code_Constant()
{
    if (const_names != NULL)
    {
        for (int i = 0; i < const_numb; ++i)
        {
            if (const_names[i] != NULL)
            {
                MemoryManager::Free(const_names[i]);
            }
            FREE_RValue(&const_values[i]);
        }

        MemoryManager::Free(const_names);
        const_names = NULL;
        MemoryManager::Free(const_values);
        const_values = NULL;
        const_numb   = 0;
    }
}
