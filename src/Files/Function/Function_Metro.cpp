// ============================================================================
// Files/Function/Function_Metro.cpp
// Windows 8 / Metro GML function stubs on Linux.
// ============================================================================

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Function.h"

// ----------------------------------------------------------------------------
// F_YoYo_Win8_NULL (0x00739e40)
// ----------------------------------------------------------------------------
void F_YoYo_Win8_NULL(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    dbg_csol.Output("Windows8 functionality not supported\n");
}

// ----------------------------------------------------------------------------
// InitMetroFunctions (0x00739e80)
// ----------------------------------------------------------------------------
void InitMetroFunctions()
{
    Function_Add("win8_livetile_tile_notification",           F_YoYo_Win8_NULL, 4, false);
    Function_Add("win8_livetile_tile_clear",                  F_YoYo_Win8_NULL, 0, false);
    Function_Add("win8_livetile_badge_notification",          F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_livetile_badge_clear",                 F_YoYo_Win8_NULL, 0, false);
    Function_Add("win8_livetile_queue_enable",                F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_appbar_enable",                        F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_appbar_add_element",                   F_YoYo_Win8_NULL, 6, false);
    Function_Add("win8_appbar_remove_element",                F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_share_image",                          F_YoYo_Win8_NULL, 3, false);
    Function_Add("win8_share_screenshot",                     F_YoYo_Win8_NULL, 2, false);
    Function_Add("win8_share_file",                           F_YoYo_Win8_NULL, 3, false);
    Function_Add("win8_share_url",                            F_YoYo_Win8_NULL, 3, false);
    Function_Add("win8_share_text",                           F_YoYo_Win8_NULL, 3, false);
    Function_Add("win8_settingscharm_add_entry",              F_YoYo_Win8_NULL, 2, false);
    Function_Add("win8_settingscharm_add_html_entry",         F_YoYo_Win8_NULL, 3, false);
    Function_Add("win8_settingscharm_add_xaml_entry",         F_YoYo_Win8_NULL, 4, false);
    Function_Add("win8_settingscharm_set_xaml_property",      F_YoYo_Win8_NULL, 4, false);
    Function_Add("win8_settingscharm_get_xaml_property",      F_YoYo_Win8_NULL, 3, false);
    Function_Add("win8_settingscharm_remove_entry",           F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_search_enable",                        F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_search_disable",                       F_YoYo_Win8_NULL, 0, false);
    Function_Add("win8_search_add_suggestions",               F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_device_touchscreen_available",         F_YoYo_Win8_NULL, 0, false);
    Function_Add("win8_secondarytile_pin",                    F_YoYo_Win8_NULL, 8, false);
    Function_Add("win8_secondarytile_delete",                 F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_secondarytile_badge_notification",     F_YoYo_Win8_NULL, 2, false);
    Function_Add("win8_license_initialize_sandbox",           F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_license_trial_version",                F_YoYo_Win8_NULL, 0, false);
    Function_Add("win8_livetile_notification_begin",          F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_livetile_notification_secondary_begin",F_YoYo_Win8_NULL, 2, false);
    Function_Add("win8_livetile_notification_expiry",         F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_livetile_notification_tag",            F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_livetile_notification_text_add",       F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_livetile_notification_image_add",      F_YoYo_Win8_NULL, 1, false);
    Function_Add("win8_livetile_notification_end",            F_YoYo_Win8_NULL, 0, false);
}
