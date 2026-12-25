#ifndef __PHYSICSCONTACTSTACK_H__
#define __PHYSICSCONTACTSTACK_H__

// ============================================================================
// Files/Physics/PhysicsContactStack.h
// Upstream LiquidFun 0.9.0 (Box2D) inclusion, YoYo release-assert hook,
// generic value-copy stack template CopyStack<T>, AggregatedContactResult,
// and ContactsStack for batching per-step collision manifolds.
// ============================================================================

#include <stddef.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include <Box2D/Box2D.h>

typedef void (*b2AssertFn)(bool, const wchar_t*);
extern b2AssertFn b2relassert;

// ============================================================================
// CopyStack<T> (Files/Physics/PhysicsContactStack.h:28, sizeof == 12)
// ============================================================================

template <class T>
class CopyStack
{
public:
    static const int DefaultStackSize = 10;

private:
    /* +0x0000 */ T*  m_stack;
    /* +0x0004 */ int m_stackTop;
    /* +0x0008 */ int m_stackSize;

    void ReAlloc()
    {
        int newSize = m_stackSize + DefaultStackSize;
        T*  pNew    = (T*)MemoryManager::Alloc(sizeof(T) * (size_t)newSize, __FILE__, __LINE__, true);
        memcpy(pNew, m_stack, sizeof(T) * (size_t)m_stackSize);
        MemoryManager::Free(m_stack);
        m_stackSize = newSize;
        m_stack     = pNew;
    }

public:
    CopyStack()
    {
        m_stackTop  = 0;
        m_stackSize = DefaultStackSize;
        m_stack     = (T*)MemoryManager::Alloc(sizeof(T) * (size_t)DefaultStackSize, __FILE__, __LINE__, true);
    }

    ~CopyStack()
    {
        MemoryManager::Free(m_stack);
    }

    void Clear()
    {
        m_stackTop = 0;
    }

    void Push(T* _pElem)
    {
        if (m_stackTop == m_stackSize)
        {
            ReAlloc();
        }
        memcpy(&m_stack[m_stackTop], _pElem, sizeof(T));
        ++m_stackTop;
    }

    T* Pop()
    {
        if (m_stackTop > 0)
        {
            --m_stackTop;
            return &m_stack[m_stackTop];
        }
        return NULL;
    }

    T* GetElement(int _index)
    {
        if (_index >= 0 && _index < m_stackTop)
        {
            return &m_stack[_index];
        }
        return NULL;
    }

    T* GetTop()
    {
        if (m_stackTop > 0)
        {
            return &m_stack[m_stackTop - 1];
        }
        return NULL;
    }

    int Size()
    {
        return m_stackTop;
    }
};

// ============================================================================
// AggregatedContactResult (Files/Physics/PhysicsContactStack.h:113, sizeof == 716)
// ============================================================================

class AggregatedContactResult
{
private:
    /* +0x0000 */ int m_manifoldCount;

public:
    /* +0x0004 */ b2Fixture*      fixture1;
    /* +0x0008 */ b2Fixture*      fixture2;
    /* +0x000c */ b2Manifold      manifolds[8];
    /* +0x020c */ b2WorldManifold worldManifolds[8];

    AggregatedContactResult()
    {
        m_manifoldCount = 0;
        fixture1        = NULL;
        fixture2        = NULL;
    }

    void AddManifolds(b2Manifold* _pManifold, b2WorldManifold* _pWorldManifold)
    {
        if (m_manifoldCount < 8)
        {
            manifolds[m_manifoldCount]      = *_pManifold;
            worldManifolds[m_manifoldCount] = *_pWorldManifold;
            ++m_manifoldCount;
        }
        else
        {
            dbg_csol.Output("WARNING: Too many manifolds in collision\n");
        }
    }

    int Manifolds()
    {
        return m_manifoldCount;
    }
};

YY_LAYOUT_ASSERT(sizeof(AggregatedContactResult) == 716,                              "AggregatedContactResult size mismatch");
YY_LAYOUT_ASSERT(offsetof(AggregatedContactResult, fixture1)       == 0x0004,         "AggregatedContactResult::fixture1 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(AggregatedContactResult, fixture2)       == 0x0008,         "AggregatedContactResult::fixture2 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(AggregatedContactResult, manifolds)      == 0x000c,         "AggregatedContactResult::manifolds offset mismatch");
YY_LAYOUT_ASSERT(offsetof(AggregatedContactResult, worldManifolds) == 0x020c,         "AggregatedContactResult::worldManifolds offset mismatch");

// ============================================================================
// ContactsStack (Files/Physics/PhysicsContactStack.h:146, sizeof == 12)
// ============================================================================

class ContactsStack
{
private:
    /* +0x0000 */ CopyStack<AggregatedContactResult> m_contactsStack;

public:
    ContactsStack() {}
    ~ContactsStack() {}

    void                     Push(b2Contact* _contactResult);
    AggregatedContactResult* Pop();

    int Size()
    {
        return m_contactsStack.Size();
    }

    AggregatedContactResult* GetElement(int _index)
    {
        return m_contactsStack.GetElement(_index);
    }
};

YY_LAYOUT_ASSERT(sizeof(ContactsStack) == 12, "ContactsStack size mismatch");

#endif // __PHYSICSCONTACTSTACK_H__
