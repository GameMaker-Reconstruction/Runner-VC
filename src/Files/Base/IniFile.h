#ifndef __INIFILE_H__
#define __INIFILE_H__

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// INI file parser, in-memory representation, and serializer
// ============================================================================

class Key
{
public:
    Key*  m_pNext;
    char* m_pKey;
    char* m_pValue;

    Key()
    {
        m_pNext = NULL;
        m_pKey = NULL;
        m_pValue = NULL;
    }

    ~Key();
};

class Section
{
public:
    Section* m_pNext;
    Key*     m_pFirst;
    char*    m_pName;

    Section()
    {
        m_pNext = NULL;
        m_pFirst = NULL;
        m_pName = NULL;
    }

    ~Section();
};

class IniFile
{
public:
    char*    m_pFileName;
    int      m_Size;
    Section* m_pFirst;
    int      m_FileIndex;
    char*    m_pFileBuffer;
    int      m_LineNumber;
    bool     m_Changed;

    IniFile();
    IniFile(char* FileName, bool fLocal = false);
    ~IniFile();

    void        SetText(const char* pString);
    bool        DeleteKey(const char* _pSectionName, const char* _pKeyName);
    bool        DeleteSection(const char* _pSectionName);
    Section*    GetSection(const char* _pSectionName);
    Key*        GetKey(const char* _pSectionName, const char* _pKeyName);
    int         ReadInt(const char* _pSectionName, const char* _pKeyName, int _default);
    float       ReadFloat(const char* _pSectionName, const char* _pKeyName, float _default);
    const char* ReadString(const char* _pSectionName, const char* _pKeyName, const char* _default);
    bool        SetKey(const char* _pSectionName, const char* _pKeyName, const char* _pValue);
    char*       WriteIniFile();

private:
    void     NextLine();
    bool     IsWhiteSpace();
    void     SkipWhiteSpace();
    Section* GetSection();
    Key*     GetKey();

    bool     ReadIniFile();
    int      CalcFileSize();
    bool     _sysWriteIniFile(const char* _pszFileName, const char* _pFileBuffer, int _FileSize);
    char*    _sysReadIniFile(const char* _pszFileName);
};

#endif // __INIFILE_H__
