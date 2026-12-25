#ifndef __YOYO_LINKED_LIST_H__
#define __YOYO_LINKED_LIST_H__

#include <stddef.h>
#include <stdio.h>
#include "Platform/common.h"

struct SLinkListEx;

// ============================================================================
// Circular sentinel intrusive list link (Files/Support/yoyo_linked_list.h:10)
// sizeof == 12
// ============================================================================
struct SLink
{
    SLink*       next;
    SLink*       prev;
    SLinkListEx* list;

    void Clear()
    {
        next = this;
        prev = this;
        list = NULL;
    }
};

// ============================================================================
// Circular sentinel intrusive list header (Files/Support/yoyo_linked_list.h:24)
// Layout matches SLink at offsets +0x00 (head/next) and +0x04 (tail/prev) so
// (SLink*)this acts as the sentinel node. sizeof == 12
// ============================================================================
struct SLinkListEx
{
    SLink* head;
    SLink* tail;
    int    offset;

    SLinkListEx()
    {
        head = (SLink*)this;
        tail = (SLink*)this;
        offset = 0;
    }

    void Clear()
    {
        if (head != NULL && head != (SLink*)this)
        {
            head->Clear();
        }
        if (tail != NULL && tail != (SLink*)this)
        {
            tail->Clear();
        }
        head = (SLink*)this;
        tail = (SLink*)this;
    }

    void Init(int dataoffset)
    {
        head = (SLink*)this;
        tail = (SLink*)this;
        offset = dataoffset;
    }

    void* GetData(SLink* link)
    {
        return (void*)((char*)link - offset);
    }

    bool IsEmpty()
    {
        return (head == (SLink*)this);
    }

    bool NotEnd(SLink* link)
    {
        return (link != (SLink*)this);
    }

    bool IsEnd(SLink* link)
    {
        return (link == (SLink*)this);
    }

    void AddHead(SLink& link)
    {
        Remove(link);
        if (head != &link)
        {
            link.next = head;
            link.prev = (SLink*)this;
            head->prev = &link;
            head = &link;
            link.list = this;
        }
    }

    void AddTail(SLink& link)
    {
        Remove(link);
        if (tail != &link)
        {
            link.prev = tail;
            link.next = (SLink*)this;
            tail->next = &link;
            tail = &link;
            link.list = this;
        }
    }

    void Dump(const char* _pName)
    {
        printf("SLinkListEx %s (offset=%d):\n", _pName ? _pName : "", offset);
        for (SLink* p = head; NotEnd(p); p = p->next)
        {
            printf("  link=%p data=%p next=%p prev=%p\n",
                   (void*)p, GetData(p), (void*)p->next, (void*)p->prev);
        }
    }

    void Remove(SLink& link)
    {
        if (link.list == this)
        {
            link.next->prev = link.prev;
            link.prev->next = link.next;
        }
        link.Clear();
    }
};

// ============================================================================
// Typed wrapper around SLinkListEx (Files/Support/yoyo_linked_list.h:112)
// sizeof == 12
// ============================================================================
template <typename T>
struct SLinkList : public SLinkListEx
{
    SLinkList(int offset)
    {
        Init(offset);
    }

    T GetData(SLink* link)
    {
        return (T)SLinkListEx::GetData(link);
    }
};

YY_LAYOUT_ASSERT(sizeof(SLink) == 12, "SLink size mismatch");
YY_LAYOUT_ASSERT(sizeof(SLinkListEx) == 12, "SLinkListEx size mismatch");
YY_LAYOUT_ASSERT(sizeof(SLinkList<void*>) == 12, "SLinkList size mismatch");

#endif // __YOYO_LINKED_LIST_H__
