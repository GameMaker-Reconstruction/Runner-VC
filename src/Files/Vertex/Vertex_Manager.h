#ifndef __VERTEX_MANAGER_H__
#define __VERTEX_MANAGER_H__

// ============================================================================
// Files/Vertex/Vertex_Manager.h
// Global vertex format registry, lifecycle management, and GML vertex_format_*
// built-in function declarations.
// ============================================================================

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Vertex/Vertex_Class.h"

class CInstance;

// Global vertex format registry and builder state
extern Hash<VertexFormat> g_vertexformats;
extern VertexFormat*      g_lastVF;
extern VertexFormat*      g_ActiveVertexFormat;
extern VertexFormat*      g_NewFormat;
extern uint32             g_FormatBit;

// Vertex format management API
VertexFormat* GetVertexFormat(int _index);
bool          VertexFormatExists(int _index);
VertexFormat* AddVertexFormat(VertexFormat* _format);
void          DeleteVertexFormat(VertexFormat* _pFormat);
void          VertexFormat_Set(VertexFormat* _pFormat);

void InitVertexFormats();
void FINALIZE_VertexFormats();
void ClearVertexFormats();

// GML built-in vertex_format_* functions
void F_VertexFormat_Begin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_VertexFormat_Delete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_VertexFormat_End(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_VertexFormat_Add_Position(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_VertexFormat_Add_Position3D(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_VertexFormat_Add_Normal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_VertexFormat_Add_Colour(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_VertexFormat_Add_TextCoord(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_VertexFormat_Add_Custom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

#endif // __VERTEX_MANAGER_H__
