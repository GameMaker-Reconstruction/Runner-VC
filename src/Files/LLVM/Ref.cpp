// ============================================================================
// Files/LLVM/Ref.cpp
// _RefFactory specializations for YYObjectBase* and void* reference-counted
// handles declared in Files/LLVM/Ref.h.
// ============================================================================

#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/LLVM/Ref.h"

#include "Files/Instance/Instance_Class.h"

// ----------------------------------------------------------------------------
// _RefFactory<YYObjectBase*>
// ----------------------------------------------------------------------------

YYObjectBase* _RefFactory<YYObjectBase*>::Alloc(YYObjectBase* _thing, int _size)
{
    (void)_thing;
    return new YYObjectBase(_size, VALUE_UNDEFINED);
}

YYObjectBase* _RefFactory<YYObjectBase*>::Create(YYObjectBase* _thing, int& _size)
{
    _size = (_thing != NULL) ? (int)sizeof(YYObjectBase) : 0;
    return new YYObjectBase(g_nInstanceVariables, VALUE_UNSET);
}

YYObjectBase* _RefFactory<YYObjectBase*>::Destroy(YYObjectBase* _thing)
{
    if (_thing != NULL)
    {
        delete _thing;
    }
    return NULL;
}

// ----------------------------------------------------------------------------
// _RefFactory<void*>
// ----------------------------------------------------------------------------

void* _RefFactory<void*>::Alloc(void* _thing, int _size)
{
    (void)_size;
    return _thing;
}

void* _RefFactory<void*>::Create(void* _thing, int& _size)
{
    _size = (_thing != NULL) ? (int)sizeof(void*) : 0;
    return _thing;
}

void* _RefFactory<void*>::Destroy(void* _thing)
{
    (void)_thing;
    return NULL;
}
