// ============================================================================
// Files/Base/VCL.cpp
// ============================================================================

#include <string.h>
#include "Platform/MemoryManager.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Base/VCL.h"

int Trunc(double x)
{
    return (int)x;
}

int Pos(String substr, String S)
{
    int pos = 0;
    if ((S != NULL) && (substr != NULL))
    {
        const char* found = strstr(S, substr);
        if (found != NULL)
        {
            pos = (int)(found - S) + 1;
        }
    }
    return pos;
}

void Trim(String& Result, const String S)
{
    if (Result != NULL)
    {
        MemoryManager::Free(Result);
    }

    if (S != NULL)
    {
        int len = (int)strlen(S);
        int start = 0;
        int end = len - 1;

        while ((start < len) && (S[start] <= ' '))
        {
            start++;
        }

        if (start < len)
        {
            while ((end >= 0) && (S[end] <= ' '))
            {
                end--;
            }

            if (end >= 0)
            {
                char a = S[end + 1];
                ((char*)S)[end + 1] = '\0';
                Result = YYStrDup(&S[start]);
                ((char*)S)[end + 1] = a;
                return;
            }
        }

        Result = YYStrDup("");
    }
    else
    {
        Result = NULL;
    }
}

void FINALIZE_All()
{
}
