#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>

#include "Platform/MemoryManager.h"
#include "Platform/mutex.h"
#include "Platform/SMemoryArray.h"
#include "Files/Base/Common.h"
#include "Files/Support/yoyo_unordered_hash.h"

#include "Platform/LinkedList.h"

// ============================================================================
// Standard heap allocation header (Platform/MemoryManager.cpp:58)
// ============================================================================
typedef struct SMemBlock
{
    /* +0x0000 */ int          Size;
    /* +0x0004 */ unsigned int Magic1;
    /* +0x0008 */ unsigned int Magic2;
    /* +0x000c */ union
    {
        SMemBlock*    pNext;
        SMemoryArray* pBlock;
    };
} SMemBlock;

YY_LAYOUT_ASSERT(sizeof(SMemBlock) == 16, "SMemBlock size mismatch");
YY_LAYOUT_ASSERT(offsetof(SMemBlock, Size) == 0, "SMemBlock::Size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SMemBlock, Magic1) == 4, "SMemBlock::Magic1 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SMemBlock, Magic2) == 8, "SMemBlock::Magic2 offset mismatch");

// ============================================================================
// Allocation log types & buffered binary writer (Platform/MemoryManager.cpp:82-150)
// ============================================================================
enum ELogType
{
    EALLOC   = 0,
    EREALLOC = 1,
    EFREE    = 2,
};

struct CLogBuffer;

struct CLogWriter
{
    /* +0x0000 */ char*       m_buffer;
    /* +0x0004 */ int         m_bufferPos;
    /* +0x0008 */ const char* m_filename;
    /* +0x000c */ int         m_bufferSize;

    CLogWriter(const char* filename, int bufferSize)
    {
        m_filename   = filename;
        m_bufferSize = bufferSize;
        m_bufferPos  = 0;
        if (m_bufferSize > 0)
        {
            m_buffer = (char*)malloc((size_t)m_bufferSize);
        }
        else
        {
            m_buffer = NULL;
        }
    }

    void Flush()
    {
        WriteToFile(m_buffer, m_bufferPos);
        m_bufferPos = 0;
    }

    ~CLogWriter()
    {
        if (m_bufferPos > 0)
        {
            Flush();
        }
        if (m_buffer != NULL)
        {
            free(m_buffer);
            m_buffer = NULL;
        }
    }

    void WriteToFile(void* data, int data_size)
    {
        FILE* fp_binary = fopen(m_filename, "ab");
        fwrite(data, (size_t)data_size, 1, fp_binary);
        fclose(fp_binary);
    }

    void Write(void* data, int size_in_bytes);
};

YY_LAYOUT_ASSERT(sizeof(CLogWriter) == 16, "CLogWriter size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLogWriter, m_buffer) == 0, "CLogWriter::m_buffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLogWriter, m_bufferPos) == 4, "CLogWriter::m_bufferPos offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLogWriter, m_filename) == 8, "CLogWriter::m_filename offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLogWriter, m_bufferSize) == 12, "CLogWriter::m_bufferSize offset mismatch");

void CLogWriter::Write(void* data, int size_in_bytes)
{
    if (m_bufferSize > 0)
    {
        if (m_bufferPos + size_in_bytes >= m_bufferSize)
        {
            Flush();
        }
        memcpy(&m_buffer[m_bufferPos], data, (size_t)size_in_bytes);
        m_bufferPos += size_in_bytes;
    }
    else
    {
        WriteToFile(data, size_in_bytes);
    }
}

// ============================================================================
// Memory logging hooks & string table (Platform/MemoryManager.cpp:160-305)
// ============================================================================
void memLogPushContext(const char* context)
{
    (void)context;
}

void memLogPopContext()
{
}

CHashMap<const char*, int, 3> g_memStringsMap;
int         g_curStringIndex = 0;
CLogWriter* g_memWriter      = NULL;

int iffLogGetName(const char* name)
{
    int* index = g_memStringsMap.Find(name);
    if (index != NULL)
    {
        return *index;
    }
    return -1;
}

bool iffLogAddName(const char* name, int* out_index)
{
    int* index = g_memStringsMap.Find(name);
    if (index == NULL)
    {
        *out_index = g_curStringIndex;
        g_memStringsMap.Insert(name, g_curStringIndex);
        ++g_curStringIndex;
        return true;
    }
    else
    {
        *out_index = *index;
        return false;
    }
}

void logName(const char* name)
{
    int index;
    bool added = iffLogAddName(name, &index);
    if (added)
    {
        g_memWriter->Write((void*)"NAME", 4);
        int len = (int)strlen(name);
        g_memWriter->Write(&len, 4);
        g_memWriter->Write((void*)name, len);
    }
}

static char eventName[512];

void memLogEvent(const char* event, ...)
{
    if (g_memWriter != NULL)
    {
        va_list args;
        va_start(args, event);
        vsnprintf(eventName, sizeof(eventName), event, args);
        eventName[511] = '\0';
        va_end(args);

        g_memWriter->Write((void*)"EVNT", 4);
        int len = (int)strlen(eventName);
        g_memWriter->Write(&len, 4);
        g_memWriter->Write(eventName, len);
    }
}

CLogBuffer* g_logbuffer = NULL;
bool        logging     = false;

void logLocation(ELogType type, const void* ptr_in, const void* ptr_out, size_t size_bytes)
{
    (void)type;
    (void)ptr_in;
    (void)ptr_out;
    (void)size_bytes;
}

// ============================================================================
// MemoryManager globals, static counters, and mutex guard (lines 447-515)
// ============================================================================
class _Init;
extern _Init g_init;

_Init*                    g_pInit             = &g_init;
bool                      g_MemoryInitialised = false;
LinkedList<SMemoryArray>* m_pArrays           = NULL;
Mutex*                    g_MemoryMutex       = NULL;
int                       g_nAllocCount       = -1;
int                       ArrayCounts[8]      = { 256, 256, 128, 64, 64, 64, 32, 32 };
int                       BlockSize[8]        = { 0 };

size_t MemoryManager::m_MaxSize       = 0;
size_t MemoryManager::m_Total         = 0;
size_t MemoryManager::m_InUse         = 0;
int    MemoryManager::m_Number        = 0;
int    MemoryManager::m_StandardCount = 0;
int    MemoryManager::m_StandardSize  = 0;

SMemBlock*   g_pFirstMemBlock = NULL;
unsigned int g_FrameCounter   = 0;
bool         g_DumpThisFrame  = false;

static void CREATE_MUTEX()
{
    if (g_MemoryMutex == NULL)
    {
        g_MemoryMutex = (Mutex*)malloc(sizeof(Mutex));
        g_MemoryMutex->Init("MemoryManagerMutex");
    }
}

static void LOCK_MUTEX()
{
    CREATE_MUTEX();
    g_MemoryMutex->Lock();
}

static void UNLOCK_MUTEX()
{
    g_MemoryMutex->Unlock();
}

struct MM_AutoMutex
{
    MM_AutoMutex()
    {
        LOCK_MUTEX();
    }

    ~MM_AutoMutex()
    {
        UNLOCK_MUTEX();
    }
};

YY_LAYOUT_ASSERT(sizeof(MM_AutoMutex) == 1, "MM_AutoMutex size mismatch");

// ============================================================================
// Global small-block bucket pools & sorted page directory (lines 552-780)
// ============================================================================
CBucket<8,     131072,  true> _8byte;
CBucket<16,    262144,  true> _16byte;
CBucket<32,    262144,  true> _32byte;
CBucket<64,    524288,  true> _64byte;
CBucket<128,   524288,  true> _128byte;
CBucket<256,   1048576, true> _256byte;
CBucket<16384, 262144,  true> _16Kbyte;

struct pagedata
{
    /* +0x0000 */ void* start;
    /* +0x0004 */ void* end;
};

YY_LAYOUT_ASSERT(sizeof(pagedata) == 8, "pagedata size mismatch");
YY_LAYOUT_ASSERT(offsetof(pagedata, start) == 0, "pagedata::start offset mismatch");
YY_LAYOUT_ASSERT(offsetof(pagedata, end) == 4, "pagedata::end offset mismatch");

int       checkCounter      = 0;
int       curCheckSize      = 0;
int       g_bucketNumPages  = 0;
pagedata* g_pages           = NULL;
int       pagedata_size     = 0;
char*     g_checkFail       = NULL;
bool      bucketsShouldInit = false;

void printPageInfo(unsigned int _page_size, unsigned int _size)
{
    (void)_page_size;
    (void)_size;
}

void addPageToGlobalPageList(void* page, void* pageend)
{
    int i;
    if (g_bucketNumPages + 1 >= pagedata_size)
    {
        pagedata_size = (pagedata_size * 3) / 2;
        g_pages = (pagedata*)realloc(g_pages, (size_t)pagedata_size * sizeof(pagedata));
    }

    for (i = 0; i < g_bucketNumPages; ++i)
    {
        void* addr = g_pages[i].start;
        if (addr > page)
        {
            memmove(&g_pages[i + 1], &g_pages[i], (size_t)(g_bucketNumPages - i) * sizeof(pagedata));
            break;
        }
        if (addr == NULL)
        {
            break;
        }
    }

    g_pages[i].start = page;
    g_pages[i].end   = pageend;
    ++g_bucketNumPages;
}

CBucketBase* globalPageListFindAddr(const void* value)
{
    const void** it;
    const void** first = (const void**)g_pages;
    int count = g_bucketNumPages * 2;
    int step;

    while (count > 0)
    {
        it = first;
        step = count / 2;
        it += step;
        if (*it < value)
        {
            first = ++it;
            count -= step + 1;
        }
        else
        {
            count = step;
        }
    }

    int index = (int)(first - (const void**)g_pages);
    if ((index % 2) == 1)
    {
        void* pageStart = (void*)(*(first - 1));
        return ((CBucketBase**)pageStart)[1];
    }

    return NULL;
}

void printCheckFail(void* ptr, unsigned int _page_size, unsigned int _size)
{
    (void)ptr;
    (void)_page_size;
    (void)_size;
    static int failed = 0;
    if (failed == 0)
    {
        failed = 1;
    }
}

void printFreeFail(void* ptr, unsigned int _page_size, unsigned int _size)
{
    (void)ptr;
    (void)_page_size;
    (void)_size;
    static int failed = 0;
    if (failed == 0)
    {
        failed = 1;
    }
}

void bucketCheck(char* message)
{
    checkCounter = 0;
    g_checkFail  = message;
    curCheckSize = 8;     _8byte.Check();
    curCheckSize = 16;    _16byte.Check();
    curCheckSize = 32;    _32byte.Check();
    curCheckSize = 64;    _64byte.Check();
    curCheckSize = 128;   _128byte.Check();
    curCheckSize = 256;   _256byte.Check();
    curCheckSize = 16384; _16Kbyte.Check();
}

void* bucketAlloc(size_t size, bool clear)
{
    static bool initDone = false;
    if (!initDone)
    {
        if (!bucketsShouldInit)
        {
            return NULL;
        }
        pagedata_size = 16;
        g_pages = (pagedata*)malloc((size_t)pagedata_size * sizeof(pagedata));
        _8byte.Init();
        _16byte.Init();
        _32byte.Init();
        _64byte.Init();
        _128byte.Init();
        _256byte.Init();
        _16Kbyte.Init();
        initDone = true;
    }

    if ((size > 256) && (size != 16384))
    {
        return NULL;
    }

    if (size <= 8)   return _8byte.Alloc(clear);
    if (size <= 16)  return _16byte.Alloc(clear);
    if (size <= 32)  return _32byte.Alloc(clear);
    if (size <= 64)  return _64byte.Alloc(clear);
    if (size <= 128) return _128byte.Alloc(clear);
    if (size <= 256) return _256byte.Alloc(clear);
    return _16Kbyte.Alloc(clear);
}

unsigned int bucketSize(const void* ptr)
{
    CBucketBase* cbb = globalPageListFindAddr(ptr);
    if (cbb != NULL)
    {
        return (unsigned int)cbb->GetSize();
    }
    return 0;
}

bool bucketFree(const void* ptr)
{
    CBucketBase* cbb = globalPageListFindAddr(ptr);
    bool b = false;
    if (cbb != NULL)
    {
        b = cbb->Free(ptr);
    }
    return b;
}

// ============================================================================
// MemoryManager static methods (lines 810-1460)
// ============================================================================
void MemoryManager::Init()
{
    bucketsShouldInit = true;
    static bool InitOnceOnly = false;
    if (!InitOnceOnly)
    {
        InitOnceOnly = true;
        CREATE_MUTEX();
    }
}

void MemoryManager::Quit()
{
}

void MemoryManager::DumpMemory(FILE* _stream)
{
    (void)_stream;
    rel_csol.Output("Total memory used = %d(0x%08lx) bytes\n", m_Total, m_Total);
}

void* MemoryManager::_Alloc(size_t _size, const char* _pFile, int _line, bool clear)
{
    (void)_pFile;
    (void)_line;

    MM_AutoMutex ___mm_automutex;
    void* ba = bucketAlloc(_size, clear);
    if (ba != NULL)
    {
        return ba;
    }

    size_t sz = _size + sizeof(SMemBlock);
    if ((sz < _size) || (sz == (size_t)-1))
    {
        return NULL;
    }

    SMemBlock* pMem = (SMemBlock*)malloc(sz);
    if (pMem != NULL)
    {
        pMem->Size   = (int)_size;
        pMem->Magic1 = 0xdeadc0deU;
        pMem->Magic2 = 0xbaadb00bU;
        pMem->pNext  = NULL;

        m_Total += _size;
        m_InUse += _size;
        ++m_StandardCount;
        m_StandardSize += (int)_size;

        return (void*)(pMem + 1);
    }

    return NULL;
}

void* MemoryManager::Alloc(size_t _size, const char* _pFile, int _line, bool _clear)
{
    if (_size == 0)
    {
        return NULL;
    }

    void* pMem = _Alloc(_size, _pFile, _line, _clear);
    if ((pMem != NULL) && _clear)
    {
        memset(pMem, 0, _size);
    }
    return pMem;
}

void* MemoryManager::AllocAligned(size_t _size, int _alignment, const char* _pFile, int _line, bool _clear)
{
    if (_size == 0)
    {
        return NULL;
    }

    void* pMem = _Alloc(_size + (size_t)_alignment - 1, _pFile, _line, false);
    if (_clear)
    {
        memset(pMem, 0, _size);
    }

    MM_AutoMutex ___mm_automutex;
    uintptr_t pRet = ((uintptr_t)pMem + (uintptr_t)_alignment - 1) & ~(uintptr_t)(_alignment - 1);
    if ((void*)pRet != pMem)
    {
        unsigned int* pDistance = ((unsigned int*)pRet) - 1;
        *pDistance = (unsigned int)(pRet - (uintptr_t)pMem) ^ 0x80000000U;
    }
    return (void*)pRet;
}

void MemoryManager::Free(const void* _pMem)
{
    if (_pMem == NULL)
    {
        return;
    }

    MM_AutoMutex ___mm_automutex;
    bool freed = bucketFree(_pMem);
    if (freed)
    {
        return;
    }

    SMemBlock* pBlock = ((SMemBlock*)_pMem) - 1;
    if ((pBlock->Magic1 != 0xdeadc0deU) || (pBlock->Magic2 != 0xbaadb00bU))
    {
        bool fOtherMemBlock = true;
        unsigned int* pSize = ((unsigned int*)_pMem) - 1;
        unsigned int size = *pSize;
        if ((size & 0x80000000U) != 0)
        {
            size &= 0x7fffffffU;
            if (size < 8192)
            {
                pBlock = (SMemBlock*)(((const char*)_pMem) - size - sizeof(SMemBlock));
                if ((pBlock->Magic1 == 0xdeadc0deU) && (pBlock->Magic2 == 0xbaadb00bU))
                {
                    fOtherMemBlock = false;
                }
            }
        }
        if (fOtherMemBlock)
        {
            free((void*)_pMem);
        }
        return;
    }

    m_InUse -= (size_t)pBlock->Size;
    m_Total -= (size_t)pBlock->Size;
    --m_StandardCount;
    m_StandardSize -= pBlock->Size;
    free(pBlock);
}

bool MemoryManager::IsAllocated(const void* _pMem)
{
    if (_pMem == NULL)
    {
        return false;
    }

    MM_AutoMutex ___mm_automutex;
    SMemBlock* pBlock = ((SMemBlock*)_pMem) - 1;
    if ((pBlock->Magic1 == 0xdeadc0deU) && (pBlock->Magic2 == 0xbaadb00bU))
    {
        return true;
    }

    unsigned int* pSize = ((unsigned int*)_pMem) - 1;
    unsigned int size = *pSize;
    if ((size & 0x80000000U) != 0)
    {
        size &= 0x7fffffffU;
        if (size < 8192)
        {
            pBlock = (SMemBlock*)(((const char*)_pMem) - size - sizeof(SMemBlock));
            if ((pBlock->Magic1 == 0xdeadc0deU) && (pBlock->Magic2 == 0xbaadb00bU))
            {
                return true;
            }
        }
    }

    return false;
}

void* MemoryManager::ReAlloc(void* _pMem, size_t _size, const char* _pFile, int _line, bool _reallocf)
{
    (void)_reallocf;

    if (_pMem == NULL)
    {
        return Alloc(_size, _pFile, _line, true);
    }

    MM_AutoMutex ___mm_automutex;
    unsigned int oldsize = bucketSize(_pMem);
    if (oldsize == 0)
    {
        SMemBlock* pBlock = ((SMemBlock*)_pMem) - 1;
        oldsize = (unsigned int)pBlock->Size;
        if ((pBlock->Magic1 != 0xdeadc0deU) || (pBlock->Magic2 != 0xbaadb00bU))
        {
            bool fOtherMemBlock = true;
            unsigned int* pSize = ((unsigned int*)_pMem) - 1;
            oldsize = *pSize;
            if ((oldsize & 0x80000000U) != 0)
            {
                unsigned int size = oldsize & 0x7fffffffU;
                if (size < 8192)
                {
                    pBlock = (SMemBlock*)(((char*)_pMem) - size - sizeof(SMemBlock));
                    if ((pBlock->Magic1 == 0xdeadc0deU) && (pBlock->Magic2 == 0xbaadb00bU))
                    {
                        fOtherMemBlock = false;
                    }
                }
            }
            if (fOtherMemBlock)
            {
                dbg_csol.Output("Why are we reallocing a block that we didn't alloc?!\n");
#if defined(_MSC_VER)
                __debugbreak();
#else
                __builtin_trap();
#endif
            }
        }
    }

    if (oldsize < _size)
    {
        if (_size == 0)
        {
            Free(_pMem);
            return NULL;
        }

        void* pMem = Alloc(_size, _pFile, _line, true);
        memset(((char*)pMem) + oldsize, 0, _size - oldsize);
        if (oldsize > _size)
        {
            oldsize = (unsigned int)_size;
        }
        memcpy(pMem, _pMem, oldsize);
        Free(_pMem);
        return pMem;
    }

    return _pMem;
}

void MemoryManager::SetLength(void** buf, size_t new_length, const char* _pFile, int _line)
{
    *buf = ReAlloc(*buf, new_length, _pFile, _line, false);
}

int MemoryManager::GetSize(const void* _pMem)
{
    if (_pMem == NULL)
    {
        return 0;
    }

    MM_AutoMutex ___mm_automutex;
    const SMemBlock* pMem = ((const SMemBlock*)_pMem) - 1;
    return (int)(pMem->Size & 0x7fffffff);
}

void DisplayMemoryError(size_t _size, const char* _pErrStr)
{
    (void)_size;
    (void)_pErrStr;
}

void MemoryManager::CheckMemory()
{
}

void MemoryManager::Memory_Tick()
{
    ++g_FrameCounter;
}

const char* MemoryManager::GetStackTrace()
{
    return NULL;
}
