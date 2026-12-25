// ============================================================================
// Files/Sound/YYOpenAL/ALconfig.cpp
// Stub OpenAL configuration lookup helpers returning default values.
// ============================================================================

#include "Files/Sound/YYOpenAL/ALinternal.h"

const char* GetConfigValue(const char* blockName, const char* keyName, const char* def)
{
    (void)blockName;
    (void)keyName;
    return def;
}

int ConfigValueExists(const char* blockName, const char* keyName)
{
    (void)blockName;
    (void)keyName;
    return 0;
}

int GetConfigValueInt(const char* blockName, const char* keyName, int def)
{
    (void)blockName;
    (void)keyName;
    return def;
}

float GetConfigValueFloat(const char* blockName, const char* keyName, float def)
{
    (void)blockName;
    (void)keyName;
    return def;
}

int GetConfigValueBool(const char* blockName, const char* keyName, int def)
{
    (void)blockName;
    (void)keyName;
    return def;
}
