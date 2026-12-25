// ============================================================================
// Files/Run/Run_Score.cpp
// High-score table management, legacy score encoding/decoding, and binary
// hiscore.dat save/load routines.
// ============================================================================

#include <stdio.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/IO/LoadSave.h"
#include "Files/LLVM/Ref.h"
#include "Files/Run/Run_Score.h"

#include "Files/Run/Run_Global.h"
#include "Files/Support/Support_File.h"


// ============================================================================
// High-score globals (Run_Score.cpp:51-85)
// ============================================================================

const char* g_pHiScoreFilename  = "hiscore.dat";

Run_Score*  ScoreForm           = NULL;
int         newind              = 0;
String      newname             = NULL;
bool        g_HighScore_Changed = false;

int         HighScore_Background = -1;
TColor      HighScore_BackColor  = 0x00F0FBFFu;
TColor      HighScore_Color1     = 0x000000FFu;
TColor      HighScore_Color2     = 0x00000000u;
RefString*  HighScore_Fontname   = new RefString("Times New Roman");
int         HighScore_Fontsize   = 12;
bool        HighScore_Border     = true;
RefString*  HighScore_Caption    = new RefString("Top Ten Players");
RefString*  HighScore_Nobody     = new RefString("<nobody>");
RefString*  HighScore_Esc        = new RefString("press <Escape> to close");

String      mainkey              = "Software\\Game Maker\\Scores\\";

int g_Gadgets[20] = {
    1034, 1044,
    1035, 1045,
    1036, 1046,
    1037, 1047,
    1038, 1048,
    1039, 1049,
    1040, 1050,
    1041, 1051,
    1042, 1052,
    1043, 1053
};

YYHiScore g_hiScores[10];

// "HISC" little-endian file magic (0x43534948)
static const unsigned int HISCORE_FILE_MAGIC = 0x43534948u;

// ============================================================================
// Run_Score::Create (Run_Score.h:39)
// ============================================================================
void Run_Score::Create()
{
}

// ============================================================================
// Legacy high-score obfuscation / de-obfuscation (Run_Score.cpp:117-215)
// ============================================================================
void EncodeScore(String& Result, String name, int score)
{
    int s[1025];
    memset(s, 0, sizeof(s));

    s[1] = score % 256;
    s[2] = (score / 256) % 256;
    s[3] = (score / 65536) % 256;
    s[4] = (score / 16777216) % 256;
    for (int i = 5; i <= 16; ++i)
    {
        s[i] = 0;
    }

    int len = 0;
    if (name != NULL)
    {
        len = (int)strlen(name);
        for (int i = 1; i <= len; ++i)
        {
            s[i + 16] = (unsigned char)name[i - 1];
        }
    }

    for (int i = 1; i <= 1024; ++i)
    {
        s[i] = (s[i] + i + Game_Id) % 256;
    }

    Result = NULL;
    char outBuf[2048];
    memset(outBuf, 0, sizeof(outBuf));

    int total = len + 16;
    for (int i = 0; i < total; ++i)
    {
        int v = s[i + 1];
        outBuf[i * 2]     = (char)((v / 16) + 'A');
        outBuf[i * 2 + 1] = (char)((v % 16) + 'A');
    }

    Result = YYStrDup(outBuf);
}

void DecodeScore(String str, String& name, int& score)
{
    int s[257];
    memset(s, 0, sizeof(s));

    for (int i = 0; i < (int)strlen(str) / 2; ++i)
    {
        int hi = (unsigned char)str[i * 2] - 'A';
        int lo = (unsigned char)str[i * 2 + 1] - 'A';
        s[i + 1] = hi * 16 + lo;
    }

    for (int i = 1; i <= 256; ++i)
    {
        int v = (s[i] - i - Game_Id) % 256;
        if (v < 0)
        {
            v += 256;
        }
        s[i] = v;
    }

    score = s[1] + (s[2] << 8) + (s[3] << 16) + (s[4] << 24);

    if (name != NULL)
    {
        MemoryManager::Free(name);
        name = NULL;
    }

    char outBuf[2048];
    memset(outBuf, 0, sizeof(outBuf));

    for (int i = 16; i < (int)strlen(str) / 2; ++i)
    {
        outBuf[i - 16] = (char)s[i + 1];
    }

    name = YYStrDup(outBuf);
}

// ============================================================================
// 1-based high-score table accessors (Run_Score.cpp:216-307)
// ============================================================================
void GetAll(int ind, String& name, int& score)
{
    name  = g_hiScores[ind - 1].pName;
    score = g_hiScores[ind - 1].score;
}

void GetName(String& Result, int ind)
{
    Result = g_hiScores[ind - 1].pName;
}

int GetScore(int ind)
{
    return g_hiScores[ind - 1].score;
}

void SetAll(int ind, String name, int score)
{
    char empty = '\0';
    if (g_hiScores[ind - 1].pName != NULL)
    {
        MemoryManager::Free(g_hiScores[ind - 1].pName);
    }

    const char* pSrc = (name != NULL) ? name : &empty;
    size_t len = strlen(pSrc);
    char* pCopy = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
    g_hiScores[ind - 1].pName = pCopy;
    strcpy(pCopy, pSrc);
    g_hiScores[ind - 1].score = score;
}

// ============================================================================
// High-score API (Run_Score.cpp:308-650)
// ============================================================================
void HighScore_Show(int newscore)
{
    (void)newscore;
}

void HighScore_Clear()
{
    for (int i = 1; i <= 10; ++i)
    {
        SetAll(i, HighScore_Nobody->get(), 0);
    }
}

int HighScore_Value(int ind)
{
    return g_hiScores[ind - 1].score;
}

void HighScore_Name(String& Result, int ind)
{
    Result = g_hiScores[ind - 1].pName;
}

void HighScore_Add(String _newname, int newscore)
{
    int idx = 0;
    while (idx < 10 && g_hiScores[idx].score >= newscore)
    {
        ++idx;
    }

    if (idx > 9)
    {
        return;
    }

    newind = idx;
    if (idx <= 8)
    {
        for (int i = 9; i > idx; --i)
        {
            g_hiScores[i].score = g_hiScores[i - 1].score;
            g_hiScores[i].pName = g_hiScores[i - 1].pName;
        }
    }

    g_hiScores[idx].score = newscore;
    g_hiScores[idx].pName = YYStrDup(_newname);
    g_HighScore_Changed = true;
}

void INITIALIZE_Score()
{
    HighScore_Clear();
}

void FINALIZE_Score()
{
    if (!g_HighScore_Changed)
    {
        return;
    }

    char filename[1024];
    LoadSave::_GetSaveFileName(filename, sizeof(filename), g_pHiScoreFilename);
    EnsureDirectoryIsCreated(filename);

    FILE* fp = fopen(filename, "wb");
    if (fp != NULL)
    {
        unsigned int magic = HISCORE_FILE_MAGIC;
        fwrite(&magic, 4, 1, fp);

        long sizePos = ftell(fp);
        int fileSize = 0;
        fwrite(&fileSize, 4, 1, fp);

        for (int i = 0; i < 10; ++i)
        {
            if (g_hiScores[i].pName != NULL)
            {
                size_t len = strlen(g_hiScores[i].pName);
                fwrite(&len, 1, 4, fp);
                fwrite(g_hiScores[i].pName, 1, len, fp);

                int pad = (int)(((len + 3) & ~((size_t)3)) - len);
                while (pad > 0)
                {
                    fputc(0xF0, fp);
                    --pad;
                }

                fwrite(&g_hiScores[i].score, 4, 1, fp);
            }
            else
            {
                int zero = 0;
                fwrite(&zero, 4, 1, fp);
                fwrite(&zero, 4, 1, fp);
            }
        }

        fileSize = (int)ftell(fp);
        fseek(fp, sizePos, SEEK_SET);
        fwrite(&fileSize, 4, 1, fp);
        fclose(fp);
    }

    g_HighScore_Changed = false;
}

void HighScore_InitLoad()
{
    char filename[1024];
    LoadSave::_GetSaveFileName(filename, sizeof(filename), g_pHiScoreFilename);

    int fileSize = 0;
    char* pData = LoadSave::ReadSaveFile(filename, &fileSize);
    if (pData != NULL)
    {
        unsigned int magic = *(unsigned int*)pData;
        int storedSize = *(int*)(pData + 4);
        if (magic == HISCORE_FILE_MAGIC && storedSize <= fileSize)
        {
            size_t* pCur = (size_t*)(pData + 8);
            for (int i = 0; i < 10; ++i)
            {
                MemoryManager::Free(g_hiScores[i].pName);
                size_t len = *pCur;
                if ((int)len > 256)
                {
                    break;
                }

                int* pScore = (int*)(pCur + 1);
                if (len != 0)
                {
                    char* pName = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
                    memcpy(pName, pCur + 1, len);
                    pName[len] = '\0';
                    g_hiScores[i].pName = pName;
                    pScore = (int*)((char*)pCur + ((len + 7) & ~((size_t)3)));
                }
                else
                {
                    g_hiScores[i].pName = NULL;
                }

                g_hiScores[i].score = *pScore;
                pCur = (size_t*)(pScore + 1);
            }
        }
    }

    g_HighScore_Changed = false;
}
