// ============================================================================
// Files/Event/Event_Action.cpp
// ============================================================================

#include "Files/Event/Event_Action.h"
#include "Platform/MemoryManager.h"

int     libnumb = 0;
String* libcode = NULL;

void FINALIZE_Event_Action()
{
    if (libcode != NULL)
    {
        for (int i = 0; i < libnumb; i++)
        {
            if (libcode[i] != NULL)
            {
                MemoryManager::Free(libcode[i]);
                libcode[i] = NULL;
            }
        }
    }
}
