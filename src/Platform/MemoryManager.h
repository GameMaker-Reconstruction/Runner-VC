#ifndef __MEMORYMANAGER_H__
#define __MEMORYMANAGER_H__

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "Platform/common.h"

// Forward declaration for legacy debug malloc tracking block (Platform/MemoryManager.h:44)
typedef struct SMalloc SMalloc;

// ============================================================================
// Global engine memory allocator (Platform/MemoryManager.h:53)
// ============================================================================
class MemoryManager
{
public:
    static size_t m_MaxSize;
    static size_t m_Total;
    static size_t m_InUse;
    static int    m_Number;
    static int    m_StandardCount;
    static int    m_StandardSize;

    static SMalloc* AllocateMallocBlock();

    static void  Init();
    static void  Quit();
    static void* Alloc(size_t _size, const char* _pFile = NULL, int _line = 0, bool _clear = false);
    static void* _Alloc(size_t _size, const char* _pFile = NULL, int _line = 0, bool _clear = false);
    static void* AllocAligned(size_t _size, int _align, const char* _pFile = NULL, int _line = 0, bool _clear = false);
    static void  Free(const void* _pMem);
    static void* ReAlloc(void* _pMem, size_t _size, const char* _pFile = NULL, int _line = 0, bool _reallocf = false);
    static bool  IsAllocated(const void* _pMem);
    static int   GetSize(const void* _pMem);
    static void  SetLength(void** _ppMem, size_t _size, const char* _pFile = NULL, int _line = 0);
    static void  DumpMemory(FILE* _pFile = NULL);
    static void  CheckMemory();
    static void  Memory_Tick();
    static const char* GetStackTrace();
};

YY_LAYOUT_ASSERT(sizeof(MemoryManager) == 1, "MemoryManager size mismatch");

// ============================================================================
// Bucket allocator diagnostics & global page list helpers
// Defined in Platform/MemoryManager.cpp.
// ============================================================================
extern int  checkCounter;
extern void printPageInfo(unsigned int _page_size, unsigned int _size);
extern void addPageToGlobalPageList(void* page, void* pageend);
extern void printCheckFail(void* ptr, unsigned int _page_size, unsigned int _size);
extern void printFreeFail(void* ptr, unsigned int _page_size, unsigned int _size);
extern void bucketCheck(char* message);
extern void DisplayMemoryError(size_t _size, const char* _pErrStr);
extern void memLogPushContext(const char* context);
extern void memLogPopContext();
extern void memLogEvent(const char* event, ...);

// ============================================================================
// Fixed-size page-backed bucket allocator (Platform/MemoryManager.h:107-238)
// ============================================================================
class CBucketBase
{
public:
    virtual void Init() = 0;
    virtual void Check() = 0;
    virtual int  GetSize() = 0;
    virtual bool Free(const void* ptr) = 0;
};

YY_LAYOUT_ASSERT(sizeof(CBucketBase) == 4, "CBucketBase size mismatch");

template <unsigned int size, unsigned int page_size, bool useGlobalPageList = false>
class CBucket : public CBucketBase
{
public:
    struct Page
    {
        /* +0x0000 */ Page*         m_next;
        /* +0x0004 */ CBucketBase*  m_base;
        /* +0x0008 */ unsigned char m_data[page_size + size];

        Page()
        {
            memset(m_data, 'x', sizeof(m_data));
        }
    };

    struct Entry
    {
        /* +0x0000 */ Entry* m_next;
    };

    /* +0x0004 */ Page*  m_pages;
    /* +0x0008 */ Entry* m_freelist;
    /* +0x000c */ int    m_numAllocs;
    /* +0x0010 */ int    m_numFree;

    virtual int GetSize()
    {
        return (int)size;
    }

    void AddPage()
    {
        printPageInfo(page_size, size);
        Page* page = new Page();
        page->m_next = m_pages;
        m_pages = page;

        unsigned char* start = (unsigned char*)(((uintptr_t)page->m_data + (uintptr_t)size) & ~((uintptr_t)size - 1));
        if (useGlobalPageList)
        {
            addPageToGlobalPageList(page, ((unsigned char*)page) + sizeof(Page) - 1);
            page->m_base = this;
        }

        Entry* current = (Entry*)start;
        current->m_next = m_freelist;
        m_freelist = current;
        ++m_numFree;

        for (unsigned int i = 1; i < (page_size / size) - 1; ++i)
        {
            current = (Entry*)(start + (i * size));
            current->m_next = m_freelist;
            m_freelist = current;
            ++m_numFree;
        }
    }

    virtual void Init()
    {
        m_pages     = NULL;
        m_freelist  = NULL;
        m_numAllocs = 0;
    }

    virtual void Check()
    {
        Entry* ptr = m_freelist;
        while (ptr != NULL)
        {
            if (GetPage(ptr) == NULL)
            {
                printCheckFail(ptr, page_size, size);
#if defined(_MSC_VER)
                __debugbreak();
#else
                __builtin_trap();
#endif
            }
            ++checkCounter;
            ptr = ptr->m_next;
        }
    }

    Page* GetPage(const void* ptr)
    {
        Page* p = m_pages;
        while (p != NULL)
        {
            if (((const unsigned char*)ptr >= p->m_data) &&
                ((const unsigned char*)ptr < (p->m_data + page_size)))
            {
                return p;
            }
            p = p->m_next;
        }
        return NULL;
    }

    void* Alloc(bool clear = false)
    {
        if (m_freelist == NULL)
        {
            AddPage();
        }
        --m_numFree;
        ++m_numAllocs;
        Entry* ptr = m_freelist;
        m_freelist = m_freelist->m_next;
        if (clear)
        {
            memset(ptr, 0, size);
        }
        return ptr;
    }

    virtual bool Free(const void* ptr)
    {
        if (!useGlobalPageList && (GetPage(ptr) == NULL))
        {
            return false;
        }
        Entry* e = (Entry*)ptr;
        e->m_next = m_freelist;
        m_freelist = e;
        ++m_numFree;
        --m_numAllocs;
        return true;
    }
};

YY_LAYOUT_ASSERT((sizeof(CBucket<8, 131072, true>) == 20), "CBucket<8, 131072, true> size mismatch");
YY_LAYOUT_ASSERT((sizeof(CBucket<8, 131072, true>::Page) == 131088), "CBucket<8, 131072, true>::Page size mismatch");
YY_LAYOUT_ASSERT((sizeof(CBucket<8, 131072, true>::Entry) == 4), "CBucket::Entry size mismatch");
YY_LAYOUT_ASSERT((sizeof(CBucket<16, 262144, true>::Page) == 262168), "CBucket<16, 262144, true>::Page size mismatch");
YY_LAYOUT_ASSERT((sizeof(CBucket<32, 262144, true>::Page) == 262184), "CBucket<32, 262144, true>::Page size mismatch");
YY_LAYOUT_ASSERT((sizeof(CBucket<64, 524288, true>::Page) == 524360), "CBucket<64, 524288, true>::Page size mismatch");
YY_LAYOUT_ASSERT((sizeof(CBucket<128, 524288, true>::Page) == 524424), "CBucket<128, 524288, true>::Page size mismatch");
YY_LAYOUT_ASSERT((sizeof(CBucket<256, 1048576, true>::Page) == 1048840), "CBucket<256, 1048576, true>::Page size mismatch");
YY_LAYOUT_ASSERT((sizeof(CBucket<16384, 262144, true>::Page) == 278536), "CBucket<16384, 262144, true>::Page size mismatch");
YY_LAYOUT_ASSERT((sizeof(CBucket<16, 1048576, false>::Page) == 1048600), "CBucket<16, 1048576, false>::Page size mismatch");
YY_LAYOUT_ASSERT((sizeof(CBucket<32768, 1048576, false>::Page) == 1081352), "CBucket<32768, 1048576, false>::Page size mismatch");

// Convenience allocation macros matching original VC_Runner call sites
#ifndef YY_ALLOC
#define YY_ALLOC(_size)              MemoryManager::Alloc((_size), __FILE__, __LINE__, false)
#define YY_ALLOC_CLEAR(_size)        MemoryManager::Alloc((_size), __FILE__, __LINE__, true)
#define YY_REALLOC(_ptr, _size)      MemoryManager::ReAlloc((_ptr), (_size), __FILE__, __LINE__, false)
#define YY_FREE(_ptr)                MemoryManager::Free((_ptr))
#endif

#endif // __MEMORYMANAGER_H__
