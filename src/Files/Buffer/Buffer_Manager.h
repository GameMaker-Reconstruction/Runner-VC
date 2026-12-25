#ifndef __BUFFER_MANAGER_H__
#define __BUFFER_MANAGER_H__

#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Async.h"

// ============================================================================
// Buffer manager global state and GML API declarations
// ============================================================================

extern SAsyncBuffer* g_pAsyncSaveBuffers;
extern SAsyncBuffer* g_pAsyncLoadBuffers;
extern const char*   g_pAsyncGroup;
extern bool          g_ShowSaveDialogs;
extern const char*   g_SaveSubTitle;
extern const char*   g_SaveSlotTitle;
extern int           g_PSNOutofspaceMessage;
extern int           g_AccountId;
extern int           g_PadSaveIndex;
extern int           g_SaveSlotSize;

// Buffer table and lifecycle functions
IBuffer* GetIBuffer(int _bufferIndex);
IBuffer* GetIBuffer(void* bufferaddr);
int      AllocBuffer();
int      AllocateIBuffer(void* _pData, int _size, bool _free);
void     FreeIBuffer(int _index);
int      CreateBuffer(int _size, eBuffer_Format _bf, int _alignment);
int      AsyncSaveLoadCreateUpdateMap(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap);
int      KickAsyncBuffer(bool _fSave, SAsyncBuffer* _pInfo, const char* _pName, bool _isGroup);
void     InitBufferFunctions();
void     FreeAllBuffers();
void     TestBuffers();

// YYC direct GML helper
int YYGML_BUFFER_Write(int buffer_index, int value_type, const YYRValue& val);

// GML built-in buffer_* functions
void F_BUFFER_Create(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Delete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Write(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Read(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Peek(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Poke(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Seek(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Save(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Save_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Save_Async(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Load_Async(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Async_Group_Begin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Async_Group_Option(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Async_Group_End(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Load(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Load_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Load_Partial(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Get_Type(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Get_Alignment(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Exists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Copy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Fill(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Get_Size(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Tell(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Resize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_MD5(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_SHA1(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Base64_Encode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Base64_Decode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Base64_Decode_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_SizeOf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_GetAddress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_GetSurface(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_SetSurface(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Create_From_Vertex_Buffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Create_From_Vertex_Buffer_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Copy_From_Vertex_Buffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Compress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_BUFFER_Decompress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

#endif // __BUFFER_MANAGER_H__
