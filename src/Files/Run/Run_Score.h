#ifndef __RUN_SCORE_H__
#define __RUN_SCORE_H__

// ============================================================================
// Files/Run/Run_Score.h
// High-score table data structures, persistence API, and score UI hooks.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/LLVM/Ref.h"

typedef unsigned int TColor;

// ============================================================================
// Single high-score entry (Files/Run/Run_Score.h:27, sizeof == 8)
// ============================================================================
struct YYHiScore
{
    /* +0x0000 */ const char* pName;
    /* +0x0004 */ int         score;
};

YY_LAYOUT_ASSERT(sizeof(YYHiScore) == 8,              "YYHiScore size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHiScore, pName) == 0x00,  "YYHiScore::pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHiScore, score) == 0x04,  "YYHiScore::score offset mismatch");

// ============================================================================
// High-score form wrapper (Files/Run/Run_Score.h:35, sizeof == 1)
// ============================================================================
class Run_Score
{
public:
    void Create();
    void ShowM();
    void KeyPressM(void* _hW, uint32 Key);
};

YY_LAYOUT_ASSERT(sizeof(Run_Score) == 1, "Run_Score size mismatch");

// ============================================================================
// High-score table globals (defined in Files/Run/Run_Score.cpp)
// ============================================================================
extern const char* g_pHiScoreFilename;
extern Run_Score*  ScoreForm;
extern int         newind;
extern String      newname;
extern bool        g_HighScore_Changed;

extern int         HighScore_Background;
extern TColor      HighScore_BackColor;
extern TColor      HighScore_Color1;
extern TColor      HighScore_Color2;
extern RefString*  HighScore_Fontname;
extern int         HighScore_Fontsize;
extern bool        HighScore_Border;
extern RefString*  HighScore_Caption;
extern RefString*  HighScore_Nobody;
extern RefString*  HighScore_Esc;

extern String      mainkey;
extern int         g_Gadgets[20];
extern YYHiScore   g_hiScores[10];

// ============================================================================
// High-score functions (Files/Run/Run_Score.cpp & Linux/Run_ScoreM.cpp)
// ============================================================================
void EncodeScore(String& Result, String name, int score);
void DecodeScore(String str, String& name, int& score);

void GetAll(int ind, String& name, int& score);
void GetName(String& Result, int ind);
int  GetScore(int ind);
void SetAll(int ind, String name, int score);

void HighScore_Show(int newscore);
void HighScore_Clear();
int  HighScore_Value(int ind);
void HighScore_Name(String& Result, int ind);
void HighScore_Add(String newname, int newscore);

void INITIALIZE_Score();
void FINALIZE_Score();
void HighScore_InitLoad();

void RenderPause();

#endif // __RUN_SCORE_H__
