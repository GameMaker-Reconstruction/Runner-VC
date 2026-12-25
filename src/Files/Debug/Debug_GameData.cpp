// ============================================================================
// Files/Debug/Debug_GameData.cpp
// Serializes game metadata (VM code buffers, objects & events, scripts,
// built-in / global / instance / local symbol tables, room & instance creation
// code, timeline moments, and raw .yydebug blobs) over the remote debugger
// connection.
// ============================================================================

#include <stdint.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Hash.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Standard.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Variable.h"
#include "Files/Code/VMBuffer.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Main.h"
#include "Files/Script/Script_Class.h"
#include "Files/Script/Script_Main.h"
#include "Files/TimeLine/TimeLine_Class.h"
#include "Files/TimeLine/TimeLine_Main.h"
#include "Files/Variable/Variable_Main.h"
#include "Files/Run/Run_Global.h"
#include "Files/Runner/YYFile.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Networking/NetworkStorage.h"
#include "Files/Debug/Debug_NetworkInterface.h"

extern double YoYo_GetPlatform_DoWork();

// ============================================================================
// File-scope globals (Files/Debug/Debug_GameData.cpp:404-405)
// ============================================================================

static uint8* m_pKnownGlobals    = NULL;
static int    m_knownGlobalCount = 0;

// ============================================================================
// WriteString (0x0069dd70)
// ============================================================================

void WriteString(Buffer_Standard* _pBuffer, const char* _str)
{
    const char* s = (_str != NULL) ? _str : "<null>";
    uint32 len = (uint32)strlen(s) + 1;
    _pBuffer->Write(len);
    _pBuffer->Write(s);
}

// ============================================================================
// ReadString (0x0069dde0)
// ============================================================================

char* ReadString(Buffer_Standard* _pBuffer)
{
    int size = (int)_pBuffer->ReadU32();
    char* pOut = (char*)MemoryManager::Alloc((size_t)size, "Files/Debug/Debug_GameData.cpp", 86, true);
    for (int i = 0; i < size; ++i)
    {
        pOut[i] = (char)_pBuffer->ReadU8();
    }
    return pOut;
}

// ============================================================================
// WriteData (0x0069de80)
// ============================================================================

void WriteData(Buffer_Standard* _pBuffer, const unsigned char* _pData, int _size)
{
    _pBuffer->Write((uint32)_size);
    for (int i = 0; i < _size; ++i)
    {
        _pBuffer->Write((uint8)_pData[i]);
    }

    int pad = ((_size + 3) & ~3) - _size;
    for (int i = 0; i < pad; ++i)
    {
        _pBuffer->Write((uint8)0);
    }
}

// ============================================================================
// TraverseObjects (0x0069df60)
// ============================================================================

void TraverseObjects(Buffer_Standard* _pBuffer)
{
    int countPos = _pBuffer->Tell();
    _pBuffer->Write((uint32)0);

    uint32 objectCount = 0;
    for (int bucket = 0; bucket <= g_ObjectHash->m_HashingMask; ++bucket)
    {
        HashNode<CObjectGM>* pNode = g_ObjectHash->m_pHashingTable[bucket].m_pFirst;
        while (pNode != NULL)
        {
            CObjectGM* pObj = pNode->m_pObj;
            if (pObj == NULL)
            {
                goto done_traverse;
            }

            _pBuffer->Write((uint32)pObj->GetID());
            _pBuffer->Write((uint32)pObj->GetFlags());
            _pBuffer->Write((uint32)pObj->GetSpriteIndex());
            _pBuffer->Write((uint32)pObj->GetMask());
            _pBuffer->Write((uint32)pObj->GetDepth());
            _pBuffer->Write((uint32)pObj->GetParent());
            WriteString(_pBuffer, pObj->GetName());

            for (int etype = 0; etype <= MAX_EVENT_TYPE; ++etype)
            {
                DynamicArrayOfCEvent* pEvents = pObj->GetEvents(etype);
                if (pEvents->length <= 0)
                {
                    _pBuffer->Write((uint32)0);
                }
                else
                {
                    uint32 nonNullCount = 0;
                    for (int k = 0; k < pEvents->length; ++k)
                    {
                        if (pEvents->arr[k] != NULL)
                        {
                            ++nonNullCount;
                        }
                    }

                    _pBuffer->Write(nonNullCount);

                    for (int k = 0; k < pEvents->length; ++k)
                    {
                        CEvent* pEvent = pEvents->arr[k];
                        if (pEvent != NULL)
                        {
                            CCode* pCode = pEvent->e_code;
                            _pBuffer->Write((uint32)k);
                            _pBuffer->Write((uint32)pCode->i_CodeIndex);
                            _pBuffer->WritePtr((uint64)(uintptr_t)pCode->i_pVM->m_pBuffer);
                            WriteString(_pBuffer, pCode->i_pName);
                        }
                    }
                }
            }

            ++objectCount;
            pNode = pNode->m_pNext;
        }
    }

done_traverse:
    int endPos = _pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, countPos);
    _pBuffer->Write(objectCount);
    _pBuffer->Seek(eBuffer_Start, endPos);
}

// ============================================================================
// AddScripts (0x0069e4e0)
// ============================================================================

void AddScripts(Buffer_Standard* _pBuffer)
{
    int count = Script_Main_items.length;
    int countPos = _pBuffer->Tell();
    _pBuffer->Write((uint32)0);

    for (int i = 0; i < count; ++i)
    {
        CScript* pScript = Script_Main_items.arr[i];
        _pBuffer->Write((uint32)pScript->s_compiledIndex);
        if (pScript->s_compiledIndex >= 0)
        {
            CCode* pCode = pScript->s_code;
            uint64 baseAddr = (uint64)(uintptr_t)pCode->i_pVM->m_pBuffer;
            _pBuffer->WritePtr(baseAddr);
            _pBuffer->WritePtr((uint64)((int64)baseAddr + (int64)pCode->i_offset));
        }
        WriteString(_pBuffer, pScript->s_name);
    }

    int endPos = _pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, countPos);
    _pBuffer->Write((uint32)count);
    _pBuffer->Seek(eBuffer_Start, endPos);
}

// ============================================================================
// AddCreationCode (0x0069e6e0)
// ============================================================================

void AddCreationCode(Buffer_Standard* _pBuffer)
{
    int numRooms = Room_Number();
    _pBuffer->Write((uint32)numRooms);

    int instNameIndex = 0;
    for (int i = 0; i < numRooms; ++i)
    {
        CRoom* pRoom = Room_Data(i);
        YYRoom* pWadRoom = pRoom->m_pRoom;
        const char* pRoomName = NULL;
        if (pWadRoom->pName != 0)
        {
            pRoomName = (const char*)(g_pWADBaseAddress + pWadRoom->pName);
        }
        WriteString(_pBuffer, pRoomName);

        if (pRoom->r_code != NULL && pRoom->r_codeCode != NULL)
        {
            CCode* pCode = pRoom->r_codeCode;
            _pBuffer->Write((uint32)pCode->i_CodeIndex);
            _pBuffer->WritePtr((uint64)(uintptr_t)pCode->i_pVM->m_pBuffer);
        }
        else
        {
            _pBuffer->Write((uint32)0xFFFFFFFFu);
        }

        int countPos = _pBuffer->Tell();
        _pBuffer->Write((uint32)0);

        uint32 instCodeCount = 0;
        if (pWadRoom->pInstances != 0)
        {
            YYRoomInstances* pInstances = pRoom->r_pInstances;
            if (pInstances != NULL && pInstances->count > 0)
            {
                YYRoomInstance5** ppInstArray = (YYRoomInstance5**)(pInstances + 1);
                for (int j = 0; j < pInstances->count; ++j)
                {
                    YYRoomInstance5* pInst = ppInstArray[j];
                    if (pInst->index >= 0)
                    {
                        CCode* pEntry = Code_GetEntry((int)pInst->pCode);
                        if (pEntry != NULL && pEntry->i_CodeIndex != -1)
                        {
                            const uint8* pVMCode = pEntry->i_pVM->m_pBuffer;
                            const char* pInstName = NULL;
                            if (g_ppDebugInstNames != NULL && instNameIndex < g_DebugInstNameCount)
                            {
                                uint32 nameOff = *(uint32*)(g_pDEBUGBaseAddress + g_ppDebugInstNames[instNameIndex]);
                                if (nameOff != 0)
                                {
                                    pInstName = (const char*)(g_pDEBUGBaseAddress + nameOff);
                                }
                            }

                            ++instCodeCount;
                            ++instNameIndex;

                            _pBuffer->Write((uint32)pEntry->i_CodeIndex);
                            _pBuffer->WritePtr((uint64)(uintptr_t)pVMCode);
                            WriteString(_pBuffer, pInstName);
                            _pBuffer->Write((uint32)pInst->index);
                        }
                    }
                }
            }
        }

        int endPos = _pBuffer->Tell();
        _pBuffer->Seek(eBuffer_Start, countPos);
        _pBuffer->Write(instCodeCount);
        _pBuffer->Seek(eBuffer_Start, endPos);
    }
}

// ============================================================================
// AddTimelineCode (0x0069eb10)
// ============================================================================

void AddTimelineCode(Buffer_Standard* _pBuffer)
{
    int numTimelines = TimeLine_Number();
    _pBuffer->Write((uint32)numTimelines);

    for (int i = 0; i < numTimelines; ++i)
    {
        CTimeLine* pTimeline = TimeLine_Data(i);
        WriteString(_pBuffer, TimeLine_Name(i));

        int numMoments = pTimeline->GetCount();
        _pBuffer->Write((uint32)numMoments);

        for (int j = 0; j < numMoments; ++j)
        {
            CEvent* pEvent = pTimeline->GetEvent(j);
            int step = pTimeline->GetStep(j);
            _pBuffer->Write((uint32)step);

            CCode* pCode = pEvent->e_code;
            _pBuffer->Write((uint32)pCode->i_CodeIndex);
            _pBuffer->WritePtr((uint64)(uintptr_t)pCode->i_pVM->m_pBuffer);
        }
    }
}

// ============================================================================
// AddVMCodeBuffers (0x0069ed20)
// ============================================================================

void AddVMCodeBuffers(Buffer_Standard* _pBuffer)
{
    _pBuffer->Write((uint32)g_TotalCodeBlocks);

    int addedCount = 0;
    for (CCode* pCode = g_pFirstCode; pCode != NULL; pCode = pCode->m_pNext)
    {
        VMBuffer* pVM = pCode->i_pVM;
        _pBuffer->Write((uint32)pCode->i_CodeIndex);
        WriteString(_pBuffer, pCode->i_pName);

        if (pCode->i_offset == 0)
        {
            WriteData(_pBuffer, pVM->m_pBuffer, pVM->m_size);
        }
        else
        {
            _pBuffer->Write((uint32)0);
        }

        ++addedCount;
    }

    dbg_csol.Output("%d code buffers added (%d)\n", addedCount, _pBuffer->GetUsedSize());
}

// ============================================================================
// DebuggerNeedsGlobalName (0x0069ef60)
// ============================================================================

bool DebuggerNeedsGlobalName(int _varind)
{
    if ((unsigned int)_varind < 100000u)
    {
        if (m_pKnownGlobals != NULL)
        {
            if (m_knownGlobalCount <= _varind)
            {
                m_knownGlobalCount = _varind + 64;
                m_pKnownGlobals = (uint8*)MemoryManager::ReAlloc(m_pKnownGlobals, (size_t)m_knownGlobalCount);
            }

            if (m_pKnownGlobals[_varind] != 0)
            {
                return false;
            }
            m_pKnownGlobals[_varind] = 1;
        }
    }
    return true;
}

// ============================================================================
// AddFunctionNames (0x0069efd0)
// ============================================================================

void AddFunctionNames(Buffer_Standard* _pBuffer)
{
    _pBuffer->Write((uint32)the_numb);
    for (int i = 0; i < the_numb; ++i)
    {
        WriteString(_pBuffer, the_functions[i].f_name);
    }

    if (!g_isZeus)
    {
        uint32 validBuiltinCount = 0;
        for (int i = 0; i < builtin_numb; ++i)
        {
            if (builtin_variables[i].f_name != NULL)
            {
                ++validBuiltinCount;
            }
        }

        _pBuffer->Write(validBuiltinCount);
        for (uint32 i = 0; i < validBuiltinCount; ++i)
        {
            WriteString(_pBuffer, builtin_variables[i].f_name);
        }
    }

    // Global variable names
    int globalCountPos = _pBuffer->Tell();
    _pBuffer->Write((uint32)0);

    m_knownGlobalCount = g_VarNamesGlobal.m_slotsUsed;
    m_pKnownGlobals = (uint8*)MemoryManager::Alloc(
        (size_t)g_VarNamesGlobal.m_slotsUsed,
        "Files/Debug/Debug_GameData.cpp",
        464,
        true);

    int globalCount = 0;
    for (int i = 0; i < g_VarNamesGlobal.m_slotsUsed; ++i)
    {
        if (i < g_VarNamesGlobal.Length && g_VarNamesGlobal.Array[i] != NULL)
        {
            _pBuffer->Write((int32)i);
            const char* pName = (i < g_VarNamesGlobal.Length) ? (const char*)g_VarNamesGlobal.Array[i] : NULL;
            WriteString(_pBuffer, pName);
            ++globalCount;
            m_pKnownGlobals[i] = 1;
        }
    }

    int endGlobalPos = _pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, globalCountPos);
    _pBuffer->Write((int32)globalCount);
    _pBuffer->Seek(eBuffer_Start, endGlobalPos);

    // Instance variable names (ID offset +100000)
    int instCountPos = _pBuffer->Tell();
    _pBuffer->Write((uint32)0);

    int instCount = 0;
    for (int i = 0; i < g_VarNamesInstance.m_slotsUsed; ++i)
    {
        if (i < g_VarNamesInstance.Length && g_VarNamesInstance.Array[i] != NULL)
        {
            _pBuffer->Write((int32)(i + 100000));
            WriteString(_pBuffer, (const char*)g_VarNamesInstance.Array[i]);
            ++instCount;
        }
    }

    int endInstPos = _pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, instCountPos);
    _pBuffer->Write((int32)instCount);
    _pBuffer->Seek(eBuffer_Start, endInstPos);

    // Per-function local variable names (ID offset +200000)
    _pBuffer->Write((uint32)g_numFunctionsForLocalVars);
    for (int i = 0; i < g_numFunctionsForLocalVars; ++i)
    {
        WriteString(_pBuffer, g_localVariableNamesForFunctions[i].functionName);
        _pBuffer->Write((uint32)g_localVariableNamesForFunctions[i].numVariables);
        for (int j = 0; j < g_localVariableNamesForFunctions[i].numVariables; ++j)
        {
            _pBuffer->Write((int32)(j + 200000));
            WriteString(_pBuffer, g_localVariableNamesForFunctions[i].variableNames[j]);
        }
    }

    // Legacy string table (non-Zeus / GMS1)
    if (!g_isZeus)
    {
        _pBuffer->WritePtr((uint64)(uintptr_t)g_ppYYString);
        _pBuffer->Write((uint32)g_YYStringCount);
        for (int i = 0; i < g_YYStringCount; ++i)
        {
            const char* pStr = NULL;
            if (g_ppYYString[i] != (uint32)-4)
            {
                pStr = (const char*)(g_pWADBaseAddress + g_ppYYString[i] + 4);
            }
            WriteString(_pBuffer, pStr);
        }
    }
}

// ============================================================================
// Debug_SendGameStructure (0x0069f890)
// ============================================================================

void Debug_SendGameStructure(DbgSocket* _pSocket, Buffer_Standard* _pBuffer)
{
    _pBuffer->Write((uint32)GMS_DEBUG_PACKET_SIG); // 0xBE11C0DE
    _pBuffer->Write((uint32)0);                    // total packet size placeholder
    _pBuffer->Write((uint32)eGetGameData);         // 2

    _pBuffer->Write((uint32)0x5645525Fu);          // 'VER_'
    _pBuffer->Write((uint32)9);                    // protocol version 9

    uint32 platformId = (uint32)YoYo_GetPlatform_DoWork();
    _pBuffer->Write(platformId);

    _pBuffer->Write((uint32)0x434F4445u);          // 'CODE'
    AddVMCodeBuffers(_pBuffer);

    _pBuffer->Write((uint32)0x4F424A5Fu);          // 'OBJ_'
    TraverseObjects(_pBuffer);

    _pBuffer->Write((uint32)0x53435254u);          // 'SCRT'
    AddScripts(_pBuffer);

    _pBuffer->Write((uint32)0x46554E43u);          // 'FUNC'
    AddFunctionNames(_pBuffer);

    _pBuffer->Write((uint32)0x43434F44u);          // 'CCOD'
    AddCreationCode(_pBuffer);

    _pBuffer->Write((uint32)0x544D4C4Eu);          // 'TMLN'
    AddTimelineCode(_pBuffer);

    uint32 totalSize = (uint32)_pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, 4);
    _pBuffer->Write(totalSize);
    _pBuffer->Seek(eBuffer_Start, (int)totalSize);

    dbg_csol.Output("Debug_SendGameStructure: packet size %d\n", totalSize);
    _pSocket->Write(_pBuffer->GetBuffer(), totalSize);
}

// ============================================================================
// Debug_SendYYDebug (0x0069fb90)
// ============================================================================

void Debug_SendYYDebug(DbgSocket* _pSocket, Buffer_Standard* _pBuffer)
{
    _pBuffer->Write((uint32)GMS_DEBUG_PACKET_SIG); // 0xBE11C0DE
    _pBuffer->Write((uint32)0);                    // total packet size placeholder

    if (g_pDebugFile != NULL && g_DebugFileSize > 0)
    {
        _pBuffer->Write(g_pDebugFile, 1u, (size_t)g_DebugFileSize);
    }
    else
    {
        _pBuffer->Write((uint32)0);
    }

    uint32 totalSize = (uint32)_pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, 4);
    _pBuffer->Write(totalSize);
    _pBuffer->Seek(eBuffer_Start, (int)totalSize);

    dbg_csol.Output("Debug_SendYYDebug: packet size %d\n", totalSize);
    _pSocket->Write(_pBuffer->GetBuffer(), totalSize);
}
