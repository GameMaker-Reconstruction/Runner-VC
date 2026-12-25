// ============================================================================
// Files/Sound/YYOpenAL/ALdrawdebug.cpp
// On-screen YYOpenAL audio debug overlay rendering active sources,
// gains, buffer names, playback cursor positions, and queued buffer bars.
// ============================================================================

#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALcontext.h"

void YYAudioDrawDebug()
{
    int w1 = GraphicsPerf::strwidth("MMM", 0x7FFFFFFF);
    int w2 = GraphicsPerf::strwidth("MMMMM", 0x7FFFFFFF);
    int w3 = GraphicsPerf::strwidth("MMMMMMMM", 0x7FFFFFFF);

    ALCcontext* pContext = alcGetCurrentContext();
    if (pContext != NULL)
    {
        pContext->Suspend();

        float y = 100.0f;
        GraphicsPerf::oprintf(10.0f, y, 0x0FF00000u, 0xFFFFFFFFu, "Audio Debug!");
        y += GraphicsPerf::ms_heightFont;
        GraphicsPerf::oprintf(10.0f, y, 0x0FF00000u, 0xFFFFFFFFu, "Active Sources");

        ALsource* pSource = pContext->_pFirstSource;
        if (pSource != NULL)
        {
            y += GraphicsPerf::ms_heightFont;

            float x1 = 10.0f + (float)w1;
            float x2 = x1 + (float)w1;
            float x3 = x2 + (float)w1;
            float x4 = x3 + (float)w1;
            float x5 = x4 + (float)w2;
            float x6 = x5 + (float)(2 * w3);
            float x7 = x6 + (float)w3;

            while (pSource != NULL)
            {
                unsigned int col = 0;
                bool draw = true;
                switch (pSource->state)
                {
                case AL_PLAYING:
                    col = 0xFFFFFFFFu;
                    break;
                case AL_PAUSED:
                    col = 0xFF00FFFFu;
                    break;
                case AL_STOPPED:
                    col = 0xFF0000FFu;
                    break;
                default:
                    draw = false;
                    break;
                }

                if (draw)
                {
                    GraphicsPerf::oprintf(10.0f, y, 0x0FF00000u, col, "%d", pSource->source);

                    int bufId = (pSource->pBuffer != NULL) ? (int)pSource->pBuffer->buffer : -1;
                    GraphicsPerf::oprintf(x1, y, 0x0FF00000u, col, "%d", bufId);
                    GraphicsPerf::oprintf(x2, y, 0x0FF00000u, col, "%d", pSource->numProcessed);
                    GraphicsPerf::oprintf(x3, y, 0x0FF00000u, col, "%d", pSource->numQueued);
                    GraphicsPerf::oprintf(x4, y, 0x0FF00000u, col, "%d", (int)(pSource->gain * 65536.0f));

                    const char* bufName = (pSource->pBuffer != NULL) ? pSource->pBuffer->name : "none";
                    GraphicsPerf::oprintf(x5, y, 0x0FF00000u, col, "%-10s", bufName);
                    GraphicsPerf::oprintf(x6, y, 0x0FF00000u, col, "%08x", pSource->pos);

                    float h = GraphicsPerf::ms_heightFont;
                    float bx = x7;
                    for (ALbuffer* pBuf = pSource->pQBufferFirst; pBuf != NULL; pBuf = pBuf->pQNext)
                    {
                        GraphicsPerf::RenderRectangle(bx, y, 100.0f, h, col);
                        GraphicsPerf::oprintf(bx + 40.0f, y, 0, 0xFFFF0000u, "%d", pBuf->buffer);
                        if (pSource->pBuffer == pBuf)
                        {
                            float px = bx + ((float)pSource->pos * 100.0f) / (float)pBuf->loopEnd;
                            GraphicsPerf::RenderRectangle(px, y, 1.0f, h, 0xFFFF0000u);
                        }
                        bx += 105.0f;
                    }
                    y += GraphicsPerf::ms_heightFont;
                }
                pSource = pSource->pNext;
            }
        }

        pContext->Resume();
    }
}
