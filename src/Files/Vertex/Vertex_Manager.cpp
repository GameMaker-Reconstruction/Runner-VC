// ============================================================================
// Files/Vertex/Vertex_Manager.cpp
// Implements vertex format hash storage, lookup cache, native resource
// lifecycle hooks, and GML vertex_format_* built-in routines.
// ============================================================================

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Platform/MemoryManager.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Main.h"
#include "Files/Vertex/Vertex_Class.h"
#include "Files/Vertex/Vertex_Manager.h"


#include "Files/Graphics_API/Graphics.h"


extern void CreateNativeVertexFormat(VertexFormat* _pFormat);
extern void FreeVertexFormat(VertexFormat* _pFormat);

// ============================================================================
// File-Scope Globals (Files/Vertex/Vertex_Manager.cpp:35-48)
// ============================================================================

Hash<VertexFormat> g_vertexformats;
static int         g_currVertexFormatID = 0;

VertexFormat*      g_lastVF             = NULL;
VertexFormat*      g_ActiveVertexFormat = NULL;
VertexFormat*      g_NewFormat          = NULL;
uint32             g_FormatBit          = 0;

// ============================================================================
// GetVertexFormat (0x005975e0)
// ============================================================================
VertexFormat* GetVertexFormat(int _index)
{
    if (g_lastVF != NULL && g_lastVF->m_ID == _index)
    {
        return g_lastVF;
    }

    VertexFormat* pFormat = g_vertexformats.Find((unsigned int)_index);
    g_lastVF = pFormat;
    return pFormat;
}

// ============================================================================
// VertexFormatExists (0x00597630)
// ============================================================================
bool VertexFormatExists(int _index)
{
    return GetVertexFormat(_index) != NULL;
}

// ============================================================================
// AddVertexFormat (0x00597680)
// ============================================================================
VertexFormat* AddVertexFormat(VertexFormat* _format)
{
    if (_format != NULL)
    {
        _format->m_ID = (g_currVertexFormatID++) | 0x01000000;
        g_vertexformats.Add((unsigned int)_format->m_ID, _format);
        return _format;
    }
    return NULL;
}

// ============================================================================
// DeleteVertexFormat (0x00597730)
// ============================================================================
void DeleteVertexFormat(VertexFormat* _pFormat)
{
    if (_pFormat != NULL)
    {
        if (g_lastVF == _pFormat)
        {
            g_lastVF = NULL;
        }
        MemoryManager::Free(_pFormat->m_Format);
        g_vertexformats.Delete((unsigned int)_pFormat->m_ID, eDelete_delete);
    }
}

// ============================================================================
// VertexFormat_Set (0x005977c0)
// ============================================================================
void VertexFormat_Set(VertexFormat* _pFormat)
{
    g_ActiveVertexFormat = _pFormat;
}

// ============================================================================
// F_VertexFormat_Begin (0x005977d0)
// ============================================================================
void F_VertexFormat_Begin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("vertex_format_begin(): Illegal argument count", false);
    }
    else if (g_NewFormat != NULL)
    {
        Error_Show_Action("vertex_format_begin(): Can't start a new format, still creating another one.", false);
    }
    else
    {
        g_NewFormat = new VertexFormat();
        g_FormatBit = 1;
    }
}

// ============================================================================
// F_VertexFormat_Delete (0x00597870)
// ============================================================================
void F_VertexFormat_Delete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Graphics::Flush();
    uint32 id = YYGetUint32(arg, 0);
    VertexFormat* pFormat = g_vertexformats.Find(id);
    if (pFormat != NULL)
    {
        FreeVertexFormat(pFormat);
        DeleteVertexFormat(pFormat);
    }
}

// ============================================================================
// F_VertexFormat_End (0x005978d0)
// ============================================================================
void F_VertexFormat_End(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    if (g_NewFormat != NULL)
    {
        g_NewFormat = AddVertexFormat(g_NewFormat);
        CreateNativeVertexFormat(g_NewFormat);
        Result.kind = VALUE_REAL;
        Result.val  = (double)g_NewFormat->m_ID;
        g_NewFormat = NULL;
        g_FormatBit = 0;
    }
    else
    {
        Error_Show_Action("vertex_format_end(): Can't end format, you haven't started one yet.", false);
    }
}

// ============================================================================
// F_VertexFormat_Add_Position (0x005979c0)
// ============================================================================
void F_VertexFormat_Add_Position(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    if (g_NewFormat != NULL)
    {
        if (g_FormatBit != 0)
        {
            g_NewFormat->Add(yyVTFLOAT2, yyVUPOSITION, g_FormatBit);
            g_FormatBit <<= 1;
        }
        else
        {
            Error_Show_Action("vertex_format_add_position(): Too many elements", false);
        }
    }
    else
    {
        Error_Show_Action("vertex_format_add_position(): haven't started a new format.", false);
    }
}

// ============================================================================
// F_VertexFormat_Add_Position3D (0x00597a30)
// ============================================================================
void F_VertexFormat_Add_Position3D(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    if (g_NewFormat != NULL)
    {
        if (g_FormatBit != 0)
        {
            g_NewFormat->Add(yyVTFLOAT3, yyVUPOSITION, g_FormatBit);
            g_FormatBit <<= 1;
        }
        else
        {
            Error_Show_Action("vertex_format_add_position_3d(): Too many elements", false);
        }
    }
    else
    {
        Error_Show_Action("vertex_format_add_position_3d(): haven't started a new format.", false);
    }
}

// ============================================================================
// F_VertexFormat_Add_Normal (0x00597aa0)
// ============================================================================
void F_VertexFormat_Add_Normal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    if (g_NewFormat != NULL)
    {
        if (g_FormatBit != 0)
        {
            g_NewFormat->Add(yyVTFLOAT3, yyVUNORMAL, g_FormatBit);
            g_FormatBit <<= 1;
        }
        else
        {
            Error_Show_Action("vertex_format_add_normal(): Too many elements", false);
        }
    }
    else
    {
        Error_Show_Action("vertex_format_add_normal(): haven't started a new format.", false);
    }
}

// ============================================================================
// F_VertexFormat_Add_Colour (0x00597b10)
// ============================================================================
void F_VertexFormat_Add_Colour(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    if (g_NewFormat != NULL)
    {
        if (g_FormatBit != 0)
        {
            g_NewFormat->Add(yyVTCOLOR, yyVUCOLOR, g_FormatBit);
            g_FormatBit <<= 1;
        }
        else
        {
            Error_Show_Action("vertex_format_add_colour(): Too many elements", false);
        }
    }
    else
    {
        Error_Show_Action("vertex_format_add_colour(): haven't started a new format.", false);
    }
}

// ============================================================================
// F_VertexFormat_Add_TextCoord (0x00597b80)
// ============================================================================
void F_VertexFormat_Add_TextCoord(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    if (g_NewFormat != NULL)
    {
        if (g_FormatBit != 0)
        {
            g_NewFormat->Add(yyVTFLOAT2, yyVUTEXCOORD, g_FormatBit);
            g_FormatBit <<= 1;
        }
        else
        {
            Error_Show_Action("vertex_format_add_textcoord(): Too many elements", false);
        }
    }
    else
    {
        Error_Show_Action("vertex_format_add_textcoord(): haven't started a new format.", false);
    }
}

// ============================================================================
// F_VertexFormat_Add_Custom (0x00597bf0)
// ============================================================================
void F_VertexFormat_Add_Custom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int type = YYGetInt32(arg, 0);
    if ((unsigned int)(type - 1) >= (unsigned int)yyVTMaxType)
    {
        Error_Show_Action("vertex_format_add_custom(): illegal types", false);
        return;
    }

    int usage = YYGetInt32(arg, 1);
    if ((unsigned int)(usage - 1) >= (unsigned int)yyVUMaxVertexUsage)
    {
        Error_Show_Action("vertex_format_add_custom(): illegal usage", false);
        return;
    }

    g_NewFormat->Add((yyVertexType)type, (yyVertexUsage)usage, g_FormatBit);
    g_FormatBit <<= 1;
}

// ============================================================================
// InitVertexFormats (0x00597c80)
// ============================================================================
void InitVertexFormats()
{
    Function_Add("vertex_format_begin",           F_VertexFormat_Begin,          0, false);
    Function_Add("vertex_format_delete",          F_VertexFormat_Delete,         1, false);
    Function_Add("vertex_format_end",             F_VertexFormat_End,            0, false);
    Function_Add("vertex_format_add_position",    F_VertexFormat_Add_Position,   0, false);
    Function_Add("vertex_format_add_position_3d", F_VertexFormat_Add_Position3D, 0, false);
    Function_Add("vertex_format_add_colour",      F_VertexFormat_Add_Colour,     0, false);
    Function_Add("vertex_format_add_color",       F_VertexFormat_Add_Colour,     0, false);
    Function_Add("vertex_format_add_normal",      F_VertexFormat_Add_Normal,     0, false);
    Function_Add("vertex_format_add_textcoord",   F_VertexFormat_Add_TextCoord,  0, false);
    Function_Add("vertex_format_add_texcoord",    F_VertexFormat_Add_TextCoord,  0, false);
    Function_Add("vertex_format_add_custom",      F_VertexFormat_Add_Custom,     2, false);
}

// ============================================================================
// FINALIZE_VertexFormats (0x00597e20)
// ============================================================================
void FINALIZE_VertexFormats()
{
    Graphics::Flush();

    Hash<VertexFormat>::iterator it = g_vertexformats.GetIterator();
    for (VertexFormat* pVF = *it; pVF != NULL; pVF = it.Next())
    {
        FreeVertexFormat(pVF);
    }

    g_vertexformats.Clear(eDelete_delete);
    g_lastVF = NULL;
}

// ============================================================================
// ClearVertexFormats (0x00597f10)
// ============================================================================
void ClearVertexFormats()
{
    FINALIZE_VertexFormats();
    g_ActiveVertexFormat = NULL;
    g_NewFormat          = NULL;
    g_FormatBit          = 0;
}
