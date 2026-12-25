#ifndef __YYSTRBUILDER_H__
#define __YYSTRBUILDER_H__

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Platform/common.h"

// ============================================================================
// Dynamic growable string builder (Platform/YYStrBuilder.h:9, sizeof == 12)
// ============================================================================
class YYStrBuilderYY
{
public:
    char* m_pBuffer;
    int   m_len;
    int   m_curr;

    YYStrBuilderYY()
    {
        m_pBuffer = NULL;
        m_len = 0;
        m_curr = 0;
    }

    ~YYStrBuilderYY()
    {
        if (m_pBuffer != NULL)
        {
            free(m_pBuffer);
            m_pBuffer = NULL;
            m_len = 0;
            m_curr = 0;
        }
    }

    char* answer()
    {
        m_curr = 0;
        return m_pBuffer;
    }

    void growBuffer(int _size)
    {
        int oldSize = m_len;
        int newSize = (oldSize == 0) ? _size : oldSize;
        newSize = (newSize * 3) / 2;
        if (newSize < (m_curr + _size))
        {
            newSize = ((m_curr + _size) * 3) / 2;
        }

        char* pOldBuffer = m_pBuffer;
        m_pBuffer = (char*)malloc(newSize);
        if (pOldBuffer != NULL && oldSize > 0)
        {
            memcpy(m_pBuffer, pOldBuffer, oldSize);
        }
        m_len = newSize;
        if (pOldBuffer != NULL)
        {
            free(pOldBuffer);
        }
    }

    char* ensureSpace(int _size)
    {
        int freeSpace = m_len - 1 - m_curr;
        if (freeSpace < _size)
        {
            growBuffer(_size);
        }
        return &m_pBuffer[m_curr];
    }

    YYStrBuilderYY& Add(const char* _pStr)
    {
        if (_pStr != NULL)
        {
            int len = (int)strlen(_pStr);
            char* pCopy = ensureSpace(len + 1);
            strcpy(pCopy, _pStr);
            m_curr += len;
        }
        return *this;
    }

    YYStrBuilderYY& Add(int _val)
    {
        AddFormat("%d", _val);
        return *this;
    }

    void AddFormat(const char* _pStr, ...)
    {
        va_list va;
        va_start(va, _pStr);
        AddVarArgs(_pStr, va);
        va_end(va);
    }

    void AddVarArgs(const char* _pStr, va_list va)
    {
        int len = (int)strlen(_pStr);
        char* pStart = ensureSpace((len < 16) ? 16 : len);
        *pStart = '\0';

        int growStep = (len < 32) ? 48 : ((len * 3) / 2);
        for (;;)
        {
            int freeSpace = m_len - 1 - m_curr;
            va_list vaCopy;
            va_copy(vaCopy, va);
            int retcode = vsnprintf(&m_pBuffer[m_curr], freeSpace, _pStr, vaCopy);
            va_end(vaCopy);

            if (retcode >= 0 && retcode <= freeSpace)
            {
                m_curr += retcode;
                m_pBuffer[m_curr] = '\0';
                break;
            }

            growBuffer(m_len + growStep);
        }
    }
};

YY_LAYOUT_ASSERT(sizeof(YYStrBuilderYY) == 12, "YYStrBuilderYY size mismatch");

#endif // __YYSTRBUILDER_H__
