// ============================================================================
// Files/Script/Script_Class.cpp
// ============================================================================

#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Script/Script_Class.h"


#include "Files/Runner/YYFile.h"


#include "Files/Support/Support_Stream.h"


#include "Files/Code/Code_Main.h"


extern bool       g_fCompiledToVM;
extern bool       g_fYYC;
extern void**     g_ppYYCode;

// ============================================================================
// CScript implementation
// ============================================================================

CScript::CScript(const char* _name)
{
    s_name          = _name;
    s_code          = NULL;
    s_text          = NULL;
    s_compiledIndex = 0;
    s_offset        = 0;
}

CScript::~CScript()
{
    Clear();
}

void CScript::Free()
{
    delete this;
}

CCode* CScript::GetCode()
{
    return s_code;
}

void CScript::Clear()
{
    if (s_text != NULL)
    {
        delete s_text;
    }
    if (s_code != NULL)
    {
        delete s_code;
    }
    s_code          = NULL;
    s_text          = NULL;
    s_compiledIndex = 0;
    s_offset        = 0;
}

bool CScript::LoadFromStream(CStream* str)
{
    Clear();

    int ver = str->ReadInteger();
    if (ver == 400)
    {
        CStream* pCompressed = str->ReadCompressedStream();
        s_text = new CStream(0);
        s_text->CopyFrom(pCompressed, 0, true);
        if (pCompressed != NULL)
        {
            delete pCompressed;
        }
    }
    else if (ver == 800)
    {
        s_script = str->ReadString();
    }

    return (ver == 400) || (ver == 800);
}

bool CScript::LoadFromChunk(YYScript* _pScript, uint8* _pBase)
{
    (void)_pBase;

    s_name = (_pScript->pName != 0)
        ? (const char*)&g_pWADBaseAddress[_pScript->pName]
        : NULL;

    Clear();

    uint32 script = _pScript->script;
    if (g_fCompiledToVM || g_fYYC)
    {
        s_compiledIndex = (int)script;
    }
    else
    {
        const char* pSrc = (script != 0)
            ? (const char*)&g_pWADBaseAddress[script]
            : NULL;
        size_t len = strlen(pSrc);
        char* pCopy = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
        s_script = pCopy;
        strcpy(pCopy, pSrc);
    }

    return true;
}

bool CScript::Compile()
{
    if (g_fYYC)
    {
        s_pFunc = &g_pLLVMVars->pGMLFuncs[s_compiledIndex];
    }
    else
    {
        if (g_ppYYCode == NULL)
        {
            return false;
        }
        s_code = new CCode(s_compiledIndex, false);
    }

    return true;
}

String CScript::GetText()
{
    String result = s_script;
    if (result == NULL)
    {
        char* pEmpty = (char*)MemoryManager::Alloc(1, __FILE__, __LINE__, true);
        *pEmpty = '\0';
        result = pEmpty;

        if (s_text != NULL)
        {
            CStream* pTmp = new CStream(0);
            pTmp->CopyFrom(s_text, 0, true);
            pTmp->Decrypt(12345, 0, 0);
            pTmp->SetPosition(0);
            if (result != NULL)
            {
                MemoryManager::Free(result);
                result = NULL;
            }
            pTmp->ReadString(result);
            delete pTmp;
        }
    }

    return result;
}
