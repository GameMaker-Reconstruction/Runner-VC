// ============================================================================
// Files/Support/Support_Various.cpp
// Busy-wait timing, hash-newline string replacement, endianness probe, and
// CSV parser/loader into a GML ds_grid.
// ============================================================================

#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Utils.h"
#include "Files/LLVM/YYGML.h"
#include "Files/IO/LoadSave.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Support/Support_Various.h"

extern bool g_isZeus;

extern "C" int     utf8_strlen(const char* _str);
extern "C" yywchar utf8_extract_char(const char** _ppStr);
extern "C" void    utf8_add_char(char** _ppStr, yywchar _ch);

// ============================================================================
// File-scope globals (Files/Support/Support_Various.cpp:41)
// ============================================================================

int64 g_TimingStart = 0;

// ============================================================================
// Timing_Wait (Files/Support/Support_Various.cpp:43, 0x0066a6c0)
// ============================================================================

extern "C" void Timing_Wait(int64 slp)
{
    int64 prev = Timing_Time();
    int64 rem  = slp;
    while (rem > 0)
    {
        int64 curr = Timing_Time();
        rem -= (curr - prev);
        prev = curr;
    }
}

// ============================================================================
// String_Replace_Hash (Files/Support/Support_Various.cpp:77, 0x0066a720)
// ============================================================================

int String_Replace_Hash(char* str)
{
    if (str == NULL)
    {
        return 0;
    }

    if (g_isZeus)
    {
        return utf8_strlen(str);
    }

    const char* pIn   = str;
    char*       pOut  = str;
    int         count = 0;
    yywchar     prev  = 0;

    while (*pIn != '\0')
    {
        yywchar ch = utf8_extract_char(&pIn);
        if (ch == '#')
        {
            if (count > 0 && prev == '\\')
            {
                *(pOut - 1) = '#';
            }
            else
            {
                *pOut++ = '\r';
                ++count;
            }
        }
        else
        {
            utf8_add_char(&pOut, ch);
            ++count;
        }
        prev = ch;
    }

    *pOut = '\0';
    return count;
}

// ============================================================================
// StringToFont (Files/Support/Support_Various.cpp:168, 0x0066a7f0)
// ============================================================================

void StringToFont(String str, TFont& Result)
{
    (void)str;
    (void)Result;
    ShowMessage("StringToFont() not implemented yet");
}

// ============================================================================
// IsBigEndian (Files/Support/Support_Various.cpp:183, 0x0066a810)
// ============================================================================

bool IsBigEndian()
{
    return false;
}

// ============================================================================
// _CountLinesInText (Files/Support/Support_Various.cpp:194, 0x0066a820)
// ============================================================================

int _CountLinesInText(char* _pText)
{
    if (_pText == NULL)
    {
        return 0;
    }

    int  lines = 0;
    bool wasCR = false;
    for (char* p = _pText; *p != '\0'; ++p)
    {
        if (*p == '\r')
        {
            ++lines;
            wasCR = true;
        }
        else if (*p == '\n')
        {
            if (!wasCR)
            {
                ++lines;
            }
            wasCR = false;
        }
        else
        {
            wasCR = false;
        }
    }
    return lines;
}

// ============================================================================
// _BuildLineList (Files/Support/Support_Various.cpp:231, 0x0066a870)
// ============================================================================

char** _BuildLineList(char* _pText, int _numLines)
{
    if (_pText == NULL || *_pText == '\0' || _numLines <= 0)
    {
        return NULL;
    }

    char** ppLines = (char**)MemoryManager::Alloc(sizeof(char*) * (size_t)_numLines, __FILE__, __LINE__, true);
    bool   atStart = true;
    bool   wasCR   = false;
    int    lineIdx = 0;

    for (char* p = _pText; *p != '\0'; ++p)
    {
        if (*p == '\n')
        {
            if (!wasCR)
            {
                ++lineIdx;
            }
            *p      = '\0';
            atStart = true;
            wasCR   = false;
        }
        else if (*p == '\r')
        {
            *p      = '\0';
            ++lineIdx;
            atStart = true;
            wasCR   = true;
        }
        else
        {
            wasCR = false;
            if (atStart)
            {
                ppLines[lineIdx] = p;
                atStart          = false;
            }
        }
    }

    return ppLines;
}

// ============================================================================
// _GetNumEntriesInLine (Files/Support/Support_Various.cpp:284, 0x0066a910)
// ============================================================================

int _GetNumEntriesInLine(char* _pLine)
{
    int  entries   = 1;
    bool inQuote   = false;
    bool prevComma = false;

    for (int i = 0; _pLine[i] != '\0'; ++i)
    {
        char c = _pLine[i];
        if (c == '"')
        {
            if (inQuote)
            {
                char next = _pLine[i + 1];
                if (next == '\0' || next == ',')
                {
                    inQuote = false;
                }
                else if (prevComma || i == 0)
                {
                    inQuote = true;
                }
            }
            else if (prevComma || i == 0)
            {
                inQuote = true;
            }
            prevComma = false;
        }
        else if (c == ',')
        {
            if (!inQuote)
            {
                ++entries;
                prevComma = true;
            }
            else
            {
                prevComma = false;
            }
        }
        else
        {
            prevComma = false;
        }
    }

    return entries;
}

// ============================================================================
// AddStringToGrid (Files/Support/Support_Various.cpp:326, 0x0066a9c0)
// ============================================================================

void AddStringToGrid(CDS_Grid* _pGrid, int _x, int _y, char* _pString)
{
    if (_pGrid != NULL && _pString != NULL &&
        _x >= 0 && _y >= 0 && _x < _pGrid->i_w && _y < _pGrid->i_h)
    {
        RValue val;
        memset(&val, 0, sizeof(val));
        val.kind = VALUE_STRING;
        YYSetString(&val, _pString);
        _pGrid->Set(_x, _y, &val);
        FREE_RValue(&val);
    }
}

// ============================================================================
// _PopulateDSGrid (Files/Support/Support_Various.cpp:355, 0x0066aa80)
// ============================================================================

bool _PopulateDSGrid(char** _pLineList, int _numlines, int _numentries, int _gridindex)
{
    (void)_numentries;
    if (_pLineList == NULL)
    {
        return false;
    }

    int        numGrids = 0;
    CDS_Grid** ppGrids  = GetTheGrids(numGrids);
    if (_gridindex < 0 || _gridindex >= numGrids)
    {
        return false;
    }

    CDS_Grid* pGrid = ppGrids[_gridindex];
    for (int y = 0; y < _numlines; ++y)
    {
        char*  pLine = _pLineList[y];
        size_t len   = strlen(pLine);
        char*  pCell = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
        char*  pOut  = pCell;

        bool inQuote     = false;
        bool prevComma   = false;
        bool pendingQuot = false;
        int  x           = 0;

        for (char* p = pLine; *p != '\0'; ++p)
        {
            char c = *p;
            if (c == '"')
            {
                if (inQuote && (p[1] == '\0' || p[1] == ','))
                {
                    inQuote   = false;
                    prevComma = false;
                }
                else if (prevComma || p == pLine)
                {
                    inQuote   = true;
                    prevComma = false;
                }
                else if (pendingQuot)
                {
                    *pOut++     = '"';
                    pendingQuot = false;
                    prevComma   = false;
                }
                else
                {
                    pendingQuot = true;
                    prevComma   = false;
                }
            }
            else if (c == ',' && !inQuote)
            {
                *pOut = '\0';
                AddStringToGrid(pGrid, x, y, pCell);
                ++x;
                pOut      = pCell;
                prevComma = true;
            }
            else
            {
                *pOut++   = c;
                prevComma = false;
            }
        }

        *pOut = '\0';
        AddStringToGrid(pGrid, x, y, pCell);
        MemoryManager::Free(pCell);
    }

    return true;
}

// ============================================================================
// LoadCSV (Files/Support/Support_Various.cpp:442, 0x0066aec0)
// ============================================================================

int LoadCSV(char* _filename)
{
    int   fileSize = 0;
    char* pData    = NULL;

    if (LoadSave::SaveFileExists(_filename))
    {
        pData = LoadSave::ReadSaveFile(_filename, &fileSize);
    }
    else if (LoadSave::BundleFileExists(_filename))
    {
        pData = LoadSave::ReadBundleFile(_filename, &fileSize);
    }
    else
    {
        return -1;
    }

    if (pData == NULL || *pData == '\0')
    {
        MemoryManager::Free(pData);
        return -1;
    }

    int numLines = _CountLinesInText(pData);
    if (numLines <= 0)
    {
        MemoryManager::Free(pData);
        return -1;
    }

    char** ppLines = _BuildLineList(pData, numLines);
    if (ppLines == NULL)
    {
        MemoryManager::Free(pData);
        return -1;
    }

    int numEntries = _GetNumEntriesInLine(ppLines[0]);
    if (numEntries <= 0)
    {
        MemoryManager::Free(pData);
        return -1;
    }

    int gridIdx = YYGML_ds_grid_create(numEntries, numLines);
    if (_PopulateDSGrid(ppLines, numLines, numEntries, gridIdx))
    {
        MemoryManager::Free(pData);
        return gridIdx;
    }

    int        numGrids = 0;
    CDS_Grid** ppGrids  = GetTheGrids(numGrids);
    if (ppGrids[gridIdx] != NULL)
    {
        delete ppGrids[gridIdx];
        ppGrids[gridIdx] = NULL;
    }
    MemoryManager::Free(pData);
    return -1;
}
