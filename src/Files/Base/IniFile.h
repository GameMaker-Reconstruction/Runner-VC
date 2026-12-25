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
YY_LAYOUT_ASSERT(sizeof(Key) == 12, "Key size mismatch");
YY_LAYOUT_ASSERT(offsetof(Key, m_pNext) == 0, "Key::m_pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Key, m_pKey) == 4, "Key::m_pKey offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Key, m_pValue) == 8, "Key::m_pValue offset mismatch");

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
YY_LAYOUT_ASSERT(sizeof(Section) == 12, "Section size mismatch");
YY_LAYOUT_ASSERT(offsetof(Section, m_pNext) == 0, "Section::m_pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Section, m_pFirst) == 4, "Section::m_pFirst offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Section, m_pName) == 8, "Section::m_pName offset mismatch");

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
YY_LAYOUT_ASSERT(sizeof(IniFile) == 28, "IniFile size mismatch");
YY_LAYOUT_ASSERT(offsetof(IniFile, m_pFileName) == 0, "IniFile::m_pFileName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(IniFile, m_Size) == 4, "IniFile::m_Size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(IniFile, m_pFirst) == 8, "IniFile::m_pFirst offset mismatch");
YY_LAYOUT_ASSERT(offsetof(IniFile, m_FileIndex) == 12, "IniFile::m_FileIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(IniFile, m_pFileBuffer) == 16, "IniFile::m_pFileBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(IniFile, m_LineNumber) == 20, "IniFile::m_LineNumber offset mismatch");
YY_LAYOUT_ASSERT(offsetof(IniFile, m_Changed) == 24, "IniFile::m_Changed offset mismatch");

#endif // __INIFILE_H__
