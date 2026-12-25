// ============================================================================
// Files/Sound/YYOpenAL/ALCdevice_null.cpp
// Dummy/null software-timed audio output device fallback.
// ============================================================================

#include "Platform/MemoryManager.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALCdevice_null.h"

ALCdevice_null::ALCdevice_null()
{
    m_pThread = new CThread();
    m_data    = NULL;
}

ALCdevice_null::~ALCdevice_null()
{
    m_pThread->WaitForExit();
    delete m_pThread;
    if (m_data != NULL)
    {
        MemoryManager::Free(m_data);
        m_data = NULL;
    }
}

void ALCdevice_null::openPlayback(char* _pDeviceName)
{
    (void)_pDeviceName;
}

void ALCdevice_null::closePlayback()
{
}

void ALCdevice_null::resetPlayback()
{
}

void ALCdevice_null::startPlayback()
{
    m_pThread->Start((PThreadFunc)ALCdevice_null::ThreadFunc, this);
}

void ALCdevice_null::stopPlayback()
{
    m_pThread->RequestTerminate();
}

void* ALCdevice_null::ThreadFunc(CThread* pThread)
{
    ALCdevice_null* pDevice = (ALCdevice_null*)pThread->m_pFunctionArg;
    ALuint frameBytes = bytesFromFormat(pDevice->format) * channelsFromFormat(pDevice->format);
    pDevice->m_data = (uint8*)MemoryManager::Alloc(
        pDevice->updateSize * frameBytes,
        "Files/Sound/YYOpenAL/ALCdevice_null.cpp",
        68,
        true);

    int64 lastTime = Timing_Time();
    while (!pThread->m_bTerminate)
    {
        int64 now = Timing_Time();
        int64 available = ((now - lastTime) * (int64)pDevice->frequency) / 1000000;
        if (available >= (int64)pDevice->updateSize)
        {
            while (available >= (int64)pDevice->updateSize)
            {
                aluMixData(pDevice, pDevice->m_data, (ALsizei)pDevice->updateSize);
                aluAdvanceSource(pDevice, (ALsizei)pDevice->updateSize);
                available -= (int64)pDevice->updateSize;
                lastTime  += ((uint64)pDevice->updateSize * 1000000ULL) / (uint64)pDevice->frequency;
            }
        }
        else
        {
            CThread::Sleep(1);
        }
    }
    return NULL;
}
