// ============================================================================
// Files/Base/IniFile.cpp
// ============================================================================

#include <stdlib.h>
#include <string.h>
#include "Platform/MemoryManager.h"
#include "Files/Base/IniFile.h"

// External dependencies owned by later layers (Files/IO/LoadSave.h and
// Files/Function/Function_File.cpp).
class LoadSave
{
public:
    static bool  WriteFile(const char* _pszFileName, const char* _pFileBuffer, int _FileSize);
    static char* ReadSaveFile(const char* _pszFileName, int* _fileSize);
    static char* ReadBundleFile(const char* _pszFileName, int* _fileSize);
    static bool  SaveFileExists(const char* _pszFileName);
};

extern void EnsureDirectoryIsCreated(const char* _pszFileName);

// Size of the last INI buffer read by _sysReadIniFile or SetText (IniFile.cpp:35)
int g_LastFileSize = 0;

// ============================================================================
// Key / Section destructors
// ============================================================================

Key::~Key()
{
    if (m_pKey != NULL)
    {
        MemoryManager::Free(m_pKey);
    }
    if (m_pValue != NULL)
    {
        MemoryManager::Free(m_pValue);
    }
}

Section::~Section()
{
    if (m_pName != NULL)
    {
        MemoryManager::Free(m_pName);
    }
    while (m_pFirst != NULL)
    {
        Key* pKey = m_pFirst;
        m_pFirst = pKey->m_pNext;
        delete pKey;
    }
}

// ============================================================================
// IniFile constructors & destructor
// ============================================================================

IniFile::IniFile()
{
    m_pFileName = NULL;
    m_Size = 0;
    m_pFirst = NULL;
    m_FileIndex = 0;
    m_pFileBuffer = NULL;
    m_LineNumber = 0;
    m_Changed = false;
}

IniFile::IniFile(char* FileName, bool fLocal)
{
    m_Size = 0;
    m_pFirst = NULL;
    m_FileIndex = 0;
    m_pFileBuffer = NULL;
    m_LineNumber = 0;
    m_Changed = false;

    m_pFileName = (char*)MemoryManager::Alloc(strlen(FileName) + 1, __FILE__, __LINE__, true);
    strcpy(m_pFileName, FileName);

    if (fLocal)
    {
        m_pFileBuffer = _sysReadIniFile(m_pFileName);
        if (m_pFileBuffer != NULL)
        {
            char* pTmp = (char*)MemoryManager::Alloc((size_t)(g_LastFileSize + 1), __FILE__, __LINE__, true);
            strncpy(pTmp, m_pFileBuffer, (size_t)g_LastFileSize);
            pTmp[g_LastFileSize] = '\0';
            MemoryManager::Free(pTmp);
        }
    }

    ReadIniFile();
}

IniFile::~IniFile()
{
    while (m_pFirst != NULL)
    {
        Section* pSection = m_pFirst;
        m_pFirst = pSection->m_pNext;
        delete pSection;
    }
    if (m_pFileName != NULL)
    {
        MemoryManager::Free(m_pFileName);
    }
    if (m_pFileBuffer != NULL)
    {
        MemoryManager::Free(m_pFileBuffer);
    }
}

void IniFile::SetText(const char* pString)
{
    m_pFileBuffer = (char*)MemoryManager::Alloc(strlen(pString) + 1, __FILE__, __LINE__, true);
    strcpy(m_pFileBuffer, pString);
    m_Size = (int)strlen(m_pFileBuffer);
    g_LastFileSize = m_Size;
    ReadIniFile();
}

// ============================================================================
// Low-level INI lexer helpers
// ============================================================================

void IniFile::NextLine()
{
    while ((m_FileIndex < m_Size) &&
           (m_pFileBuffer[m_FileIndex] != '\n') &&
           (m_pFileBuffer[m_FileIndex] != '\r'))
    {
        m_FileIndex++;
    }
    m_LineNumber++;
    m_FileIndex++;
}

bool IniFile::IsWhiteSpace()
{
    if (m_FileIndex >= m_Size)
    {
        return false;
    }
    char c = m_pFileBuffer[m_FileIndex];
    if ((c == ' ') || (c == '\t') || (c == '\n') || (c == '\r') || (c == ';') || (c == '#'))
    {
        return true;
    }
    return false;
}

void IniFile::SkipWhiteSpace()
{
    while (IsWhiteSpace() && (m_FileIndex < m_Size))
    {
        if ((m_pFileBuffer[m_FileIndex] == ';') || (m_pFileBuffer[m_FileIndex] == '#'))
        {
            NextLine();
        }
        if ((m_FileIndex < m_Size) && (m_pFileBuffer[m_FileIndex] == '\n'))
        {
            m_LineNumber++;
        }
        m_FileIndex++;
    }
}

Section* IniFile::GetSection()
{
    SkipWhiteSpace();
    while ((m_FileIndex < m_Size) && (m_pFileBuffer[m_FileIndex] != '['))
    {
        m_FileIndex++;
    }
    if (m_FileIndex >= m_Size)
    {
        return NULL;
    }

    m_FileIndex++;
    int StartIndex = m_FileIndex;
    while ((m_FileIndex < m_Size) && (m_pFileBuffer[m_FileIndex] != ']'))
    {
        m_FileIndex++;
    }
    if (m_FileIndex >= m_Size)
    {
        return NULL;
    }

    int len = m_FileIndex - StartIndex;
    Section* pSection = new Section();
    pSection->m_pName = (char*)MemoryManager::Alloc((size_t)(len + 1), __FILE__, __LINE__, true);
    memcpy(pSection->m_pName, &m_pFileBuffer[StartIndex], (size_t)len);
    pSection->m_pName[len] = '\0';

    m_FileIndex++;
    return pSection;
}

Key* IniFile::GetKey()
{
    SkipWhiteSpace();
    if (m_FileIndex >= m_Size)
    {
        return NULL;
    }

    int StartIndex = m_FileIndex;
    if (m_pFileBuffer[m_FileIndex] == '[')
    {
        return NULL;
    }

    int LastWhiteSpace = -1;
    while ((m_FileIndex < m_Size) && (m_pFileBuffer[m_FileIndex] != '='))
    {
        if (IsWhiteSpace())
        {
            if (LastWhiteSpace < 0)
            {
                LastWhiteSpace = m_FileIndex;
            }
        }
        else
        {
            LastWhiteSpace = -1;
        }
        m_FileIndex++;
    }
    if (m_FileIndex >= m_Size)
    {
        return NULL;
    }

    int len;
    if (LastWhiteSpace >= 0)
    {
        len = LastWhiteSpace - StartIndex;
    }
    else
    {
        len = m_FileIndex - StartIndex;
    }

    Key* pKey = new Key();
    pKey->m_pKey = (char*)MemoryManager::Alloc((size_t)(len + 1), __FILE__, __LINE__, true);
    memcpy(pKey->m_pKey, &m_pFileBuffer[StartIndex], (size_t)len);
    pKey->m_pKey[len] = '\0';

    while ((m_FileIndex < m_Size) && (m_pFileBuffer[m_FileIndex] != '='))
    {
        m_FileIndex++;
    }
    if (m_FileIndex >= m_Size)
    {
        delete pKey;
        return NULL;
    }

    m_FileIndex++;

    int line = m_LineNumber;
    SkipWhiteSpace();
    if (line != m_LineNumber)
    {
        delete pKey;
        return NULL;
    }

    char comment1 = ';';
    char comment2 = '#';
    bool instring = false;
    if (m_FileIndex < m_Size)
    {
        if (m_pFileBuffer[m_FileIndex] == '\'')
        {
            comment1 = '\'';
            comment2 = '\'';
            instring = true;
            m_FileIndex++;
        }
        else if (m_pFileBuffer[m_FileIndex] == '"')
        {
            comment1 = '"';
            comment2 = '"';
            instring = true;
            m_FileIndex++;
        }
    }

    StartIndex = m_FileIndex;
    int LastWhiteSpaceChar = -1;
    while ((m_FileIndex < m_Size) &&
           (m_pFileBuffer[m_FileIndex] != '\n') &&
           (m_pFileBuffer[m_FileIndex] != '\r') &&
           (m_pFileBuffer[m_FileIndex] != comment1) &&
           (m_pFileBuffer[m_FileIndex] != comment2))
    {
        if ((m_pFileBuffer[m_FileIndex] == ' ') || (m_pFileBuffer[m_FileIndex] == '\t'))
        {
            if (LastWhiteSpaceChar < 0)
            {
                LastWhiteSpaceChar = m_FileIndex;
            }
        }
        else
        {
            LastWhiteSpaceChar = -1;
        }
        m_FileIndex++;
    }

    if ((LastWhiteSpaceChar >= 0) && !instring)
    {
        len = LastWhiteSpaceChar - StartIndex;
    }
    else
    {
        len = m_FileIndex - StartIndex;
    }

    pKey->m_pValue = (char*)MemoryManager::Alloc((size_t)(len + 1), __FILE__, __LINE__, true);
    memcpy(pKey->m_pValue, &m_pFileBuffer[StartIndex], (size_t)len);
    pKey->m_pValue[len] = '\0';

    if (instring)
    {
        if ((m_FileIndex < m_Size) &&
            (m_pFileBuffer[m_FileIndex] == comment2) &&
            (m_pFileBuffer[m_FileIndex] == comment1))
        {
            while ((m_FileIndex < m_Size) &&
                   (m_pFileBuffer[m_FileIndex] != '\n') &&
                   (m_pFileBuffer[m_FileIndex] != '\r'))
            {
                m_FileIndex++;
            }
        }
    }

    return pKey;
}

bool IniFile::ReadIniFile()
{
    if (m_pFileBuffer == NULL)
    {
        m_pFileBuffer = _sysReadIniFile(m_pFileName);
        if (m_pFileBuffer == NULL)
        {
            return false;
        }
    }

    m_Size = g_LastFileSize;
    m_FileIndex = 0;
    m_LineNumber = 0;

    // Skip UTF-8 BOM (EF BB BF) if present
    uint8* pB = (uint8*)m_pFileBuffer;
    if ((m_Size >= 3) && (pB[0] == 0xEF) && (pB[1] == 0xBB) && (pB[2] == 0xBF))
    {
        m_FileIndex = 3;
    }

    Section* pSection = GetSection();
    m_pFirst = pSection;
    while (m_FileIndex < m_Size)
    {
        Key* pKey = GetKey();
        if (pKey == NULL)
        {
            if ((m_FileIndex < m_Size) && (m_pFileBuffer[m_FileIndex] == '['))
            {
                pSection = GetSection();
                if (pSection != NULL)
                {
                    pSection->m_pNext = m_pFirst;
                    m_pFirst = pSection;
                }
            }
        }
        else if (pSection != NULL)
        {
            pKey->m_pNext = pSection->m_pFirst;
            pSection->m_pFirst = pKey;
        }
    }

    MemoryManager::Free(m_pFileBuffer);
    m_pFileBuffer = NULL;
    return true;
}

// ============================================================================
// Section & Key lookup / read / modify / delete
// ============================================================================

Section* IniFile::GetSection(const char* _pSectionName)
{
    Section* pSection = m_pFirst;
    while (pSection != NULL)
    {
        if (strcmp(_pSectionName, pSection->m_pName) == 0)
        {
            return pSection;
        }
        pSection = pSection->m_pNext;
    }
    return NULL;
}

Key* IniFile::GetKey(const char* _pSectionName, const char* _pKeyName)
{
    Section* pSection = GetSection(_pSectionName);
    if (pSection != NULL)
    {
        Key* pKey = pSection->m_pFirst;
        while (pKey != NULL)
        {
            if (strcmp(_pKeyName, pKey->m_pKey) == 0)
            {
                return pKey;
            }
            pKey = pKey->m_pNext;
        }
    }
    return NULL;
}

int IniFile::ReadInt(const char* _pSectionName, const char* _pKeyName, int _default)
{
    Key* pKey = GetKey(_pSectionName, _pKeyName);
    if (pKey != NULL)
    {
        return (int)strtol(pKey->m_pValue, NULL, 10);
    }
    return _default;
}

float IniFile::ReadFloat(const char* _pSectionName, const char* _pKeyName, float _default)
{
    Key* pKey = GetKey(_pSectionName, _pKeyName);
    if (pKey != NULL)
    {
        return (float)strtod(pKey->m_pValue, NULL);
    }
    return _default;
}

const char* IniFile::ReadString(const char* _pSectionName, const char* _pKeyName, const char* _default)
{
    Key* pKey = GetKey(_pSectionName, _pKeyName);
    if (pKey != NULL)
    {
        return pKey->m_pValue;
    }
    return _default;
}

bool IniFile::SetKey(const char* _pSectionName, const char* _pKeyName, const char* _pValue)
{
    m_Changed = true;

    // Special system command hook for flushing the INI file to disk immediately
    if (strcmp(_pSectionName, "SYSTEM_COMMAND") == 0)
    {
        if (strcmp(_pKeyName, "INI_FILE_FLUSH") == 0)
        {
            if (strcmp(_pValue, "NOW") == 0)
            {
                char* pBuf = WriteIniFile();
                MemoryManager::Free(pBuf);
            }
        }
        return true;
    }

    if ((_pSectionName == NULL) || (_pKeyName == NULL))
    {
        return false;
    }

    int size = 0;
    Key* pKey = GetKey(_pSectionName, _pKeyName);
    if (pKey == NULL)
    {
        Section* pSection = GetSection(_pSectionName);
        if (pSection == NULL)
        {
            pSection = new Section();
            pSection->m_pName = (char*)MemoryManager::Alloc(strlen(_pSectionName) + 1, __FILE__, __LINE__, true);
            strcpy(pSection->m_pName, _pSectionName);
            pSection->m_pNext = m_pFirst;
            m_pFirst = pSection;
        }

        pKey = new Key();
        pKey->m_pNext = pSection->m_pFirst;
        pSection->m_pFirst = pKey;
        pKey->m_pKey = (char*)MemoryManager::Alloc(strlen(_pKeyName) + 1, __FILE__, __LINE__, true);
        strcpy(pKey->m_pKey, _pKeyName);
    }

    if (pKey->m_pValue != NULL)
    {
        MemoryManager::Free(pKey->m_pValue);
    }

    if (_pValue != NULL)
    {
        size = (int)strlen(_pValue) + 3;
        pKey->m_pValue = (char*)MemoryManager::Alloc((size_t)size, __FILE__, __LINE__, true);
        strcpy(pKey->m_pValue, _pValue);
    }
    else
    {
        pKey->m_pValue = (char*)MemoryManager::Alloc(1, __FILE__, __LINE__, true);
        pKey->m_pValue[0] = '\0';
    }

    return true;
}

bool IniFile::DeleteKey(const char* _pSectionName, const char* _pKeyName)
{
    Section* pSection = GetSection(_pSectionName);
    if (pSection == NULL)
    {
        return false;
    }

    Key* pKey = pSection->m_pFirst;
    Key* pLast = NULL;
    while (pKey != NULL)
    {
        if (strcmp(_pKeyName, pKey->m_pKey) == 0)
        {
            if (pLast == NULL)
            {
                pSection->m_pFirst = pKey->m_pNext;
            }
            else
            {
                pLast->m_pNext = pKey->m_pNext;
            }
            m_Changed = true;
            delete pKey;
            return true;
        }
        pLast = pKey;
        pKey = pKey->m_pNext;
    }
    return false;
}

bool IniFile::DeleteSection(const char* _pSectionName)
{
    Section* pSection = m_pFirst;
    Section* pLast = NULL;
    while (pSection != NULL)
    {
        if (strcmp(_pSectionName, pSection->m_pName) == 0)
        {
            if (pLast == NULL)
            {
                m_pFirst = pSection->m_pNext;
            }
            else
            {
                pLast->m_pNext = pSection->m_pNext;
            }
            m_Changed = true;
            delete pSection;
            return true;
        }
        pLast = pSection;
        pSection = pSection->m_pNext;
    }
    return false;
}

// ============================================================================
// INI serialization & platform I/O bridges
// ============================================================================

int IniFile::CalcFileSize()
{
    int filesize = 0;
    Section* pSection = m_pFirst;
    while (pSection != NULL)
    {
        filesize += (int)strlen(pSection->m_pName) + 4; // '[' + name + "]\r\n"
        Key* pKey = pSection->m_pFirst;
        while (pKey != NULL)
        {
            filesize += (int)strlen(pKey->m_pKey) + (int)strlen(pKey->m_pValue) + 5; // key + "=\"" + val + "\"\r\n"
            pKey = pKey->m_pNext;
        }
        pSection = pSection->m_pNext;
    }
    return filesize;
}

char* IniFile::WriteIniFile()
{
    int FileSize = CalcFileSize();
    char* pFileBuffer = (char*)MemoryManager::Alloc((size_t)(FileSize + 1), __FILE__, __LINE__, true);

    int index = 0;
    Section* pSection = m_pFirst;
    while (pSection != NULL)
    {
        pFileBuffer[index++] = '[';
        int len = (int)strlen(pSection->m_pName);
        memcpy(&pFileBuffer[index], pSection->m_pName, (size_t)len);
        index += len;
        pFileBuffer[index++] = ']';
        pFileBuffer[index++] = '\r';
        pFileBuffer[index++] = '\n';

        Key* pKey = pSection->m_pFirst;
        while (pKey != NULL)
        {
            len = (int)strlen(pKey->m_pKey);
            memcpy(&pFileBuffer[index], pKey->m_pKey, (size_t)len);
            index += len;
            pFileBuffer[index++] = '=';
            pFileBuffer[index++] = '"';
            len = (int)strlen(pKey->m_pValue);
            memcpy(&pFileBuffer[index], pKey->m_pValue, (size_t)len);
            index += len;
            pFileBuffer[index++] = '"';
            pFileBuffer[index++] = '\r';
            pFileBuffer[index++] = '\n';

            pKey = pKey->m_pNext;
        }

        pSection = pSection->m_pNext;
    }

    if (m_Changed)
    {
        if (m_pFileName != NULL)
        {
            EnsureDirectoryIsCreated(m_pFileName);
            _sysWriteIniFile(m_pFileName, pFileBuffer, FileSize);
        }
        m_Changed = false;
    }

    pFileBuffer[FileSize] = '\0';
    return pFileBuffer;
}

bool IniFile::_sysWriteIniFile(const char* _pszFileName, const char* _pFileBuffer, int _FileSize)
{
    return LoadSave::WriteFile(_pszFileName, _pFileBuffer, _FileSize);
}

char* IniFile::_sysReadIniFile(const char* _pszFileName)
{
    char* pRet;
    if (LoadSave::SaveFileExists(_pszFileName))
    {
        pRet = LoadSave::ReadSaveFile(_pszFileName, &g_LastFileSize);
    }
    else
    {
        pRet = LoadSave::ReadBundleFile(_pszFileName, &g_LastFileSize);
    }
    return pRet;
}
