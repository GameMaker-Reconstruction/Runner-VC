// ============================================================================
// Files/Graphics/Graphics_3D_Model.cpp
// Implements C3D_Model text/buffer serialization, GraphicsRecorder caching
// and replay rendering, and the global GR_3DM_* model registry API.
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Runner/YYFile.h"
#include "Files/Graphics/Graphics_3D_Model.h"


#include "Files/Support/Support_Stream.h"


#include "Files/Graphics_API/GraphicsRecorder.h"


#include "Files/Graphics/Graphics_Texture.h"


// External PrimBuilder / Graphics_Draw globals & 3D primitive drawing routines
extern GraphicsRecorder* g_pRecorder;
extern TColor            Draw_Color;

void GR_3D_Primitive_Begin(int kind, intptr_t tex);
void GR_3D_Primitive_End();
void GR_3D_Vertex(float xx, float yy, float zz);
void GR_3D_Vertex_Color(float xx, float yy, float zz, TColor col, float alpha);
void GR_3D_Vertex_Texture(float xx, float yy, float zz, float u, float v);
void GR_3D_Vertex_Texture_Color(float xx, float yy, float zz, float u, float v, TColor col, float alpha);
void GR_3D_Vertex_N(float xx, float yy, float zz, float xn, float yn, float zn);
void GR_3D_Vertex_N_Color(float xx, float yy, float zz, float xn, float yn, float zn, TColor col, float alpha);
void GR_3D_Vertex_N_Texture(float xx, float yy, float zz, float xn, float yn, float zn, float u, float v);
void GR_3D_Vertex_N_Texture_Color(float xx, float yy, float zz, float xn, float yn, float zn, float u, float v, TColor col, float alpha);
void GR_3D_Draw_Block(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep);
void GR_3D_Draw_Cylinder(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep, bool close, int steps);
void GR_3D_Draw_Cone(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep, bool close, int steps);
void GR_3D_Draw_Ellipsoid(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep, int steps);
void GR_3D_Draw_Wall(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep);
void GR_3D_Draw_Floor(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep);

// ============================================================================
// File-Scope Globals (Files/Graphics/Graphics_3D_Model.cpp:33-34)
// ============================================================================

DynamicArrayOfC3D_Model g_TheModels = { 0, NULL };
int                     g_ModelNumb = 0;

// ============================================================================
// ReadLn (0x0074cf80)
// Reads the next non-empty CR/LF-delimited line from a CStream.
// ============================================================================
void ReadLn(CStream* str, String& out)
{
    unsigned char ch = 0;
    int startPos = 0;

    for (;;)
    {
        startPos = str->GetPosition();
        str->Read(&ch, 1);
        if (ch != '\0' && ch != '\n' && ch != '\r')
        {
            break;
        }
        if (str->GetPosition() >= str->GetSize())
        {
            break;
        }
    }

    while (ch != '\0' && ch != '\n' && ch != '\r' && str->GetPosition() < str->GetSize())
    {
        str->Read(&ch, 1);
    }

    int total = str->GetPosition() - startPos;
    int len   = total - 1;
    if (len <= 0)
    {
        out = NULL;
    }
    else
    {
        char* pBuf = (char*)MemoryManager::Alloc((size_t)total, __FILE__, __LINE__, true);
        str->SetPosition(startPos);
        str->Read(pBuf, len);
        pBuf[len] = '\0';

        if (out != NULL)
        {
            YYFree(out);
        }
        out = YYStrDup(pBuf);
        if (pBuf != NULL)
        {
            MemoryManager::Free(pBuf);
        }
    }
}

// ============================================================================
// C3D_Model::C3D_Model (0x0074ce60)
// ============================================================================
C3D_Model::C3D_Model()
{
    i_numb       = 0;
    i_val.length = 0;
    i_val.arr    = NULL;
    Clear();
}

// ============================================================================
// C3D_Model::~C3D_Model (0x0074e430)
// ============================================================================
C3D_Model::~C3D_Model()
{
    Clear();
}

// ============================================================================
// C3D_Model::Clear (0x0074ced0)
// ============================================================================
void C3D_Model::Clear()
{
    if (i_val.arr != NULL)
    {
        for (int i = 0; i < i_numb; ++i)
        {
            if (i_val.arr[i] != NULL)
            {
                delete i_val.arr[i];
            }
        }
        MemoryManager::Free(i_val.arr);
        i_val.arr    = NULL;
        i_val.length = 0;
    }

    i_numb = 0;
    m_pRecorder.Clear(eDelete_delete);
}

// ============================================================================
// C3D_Model::LoadFromFile (0x0074d0c0)
// ============================================================================
bool C3D_Model::LoadFromFile(String fname)
{
    String line = NULL;
    Clear();

    CStream* pStr = new CStream(0);
    pStr->LoadFromFile(fname, 0);
    if (pStr->GetMemory() == NULL)
    {
        delete pStr;
        return false;
    }

    ReadLn(pStr, line);
    if (strcmp(line, "100") != 0)
    {
        delete pStr;
        return false;
    }

    ReadLn(pStr, line);
    if (line != NULL)
    {
        i_numb = (int)strtol(line, NULL, 10);
    }

    if (i_numb > 0)
    {
        MemoryManager::SetLength((void**)&i_val.arr, (int)(sizeof(REntry*) * (size_t)i_numb));
        i_val.length = i_numb;

        for (int i = 0; i < i_numb; ++i)
        {
            String entryLine = NULL;
            ReadLn(pStr, entryLine);

            REntry* pEntry = new REntry();
            i_val.arr[i] = pEntry;

            float f0 = 0.0f, f1 = 0.0f, f2 = 0.0f, f3 = 0.0f, f4 = 0.0f;
            float f5 = 0.0f, f6 = 0.0f, f7 = 0.0f, f8 = 0.0f, f9 = 0.0f;

            sscanf(
                entryLine,
                "%d %f %f %f %f %f %f %f %f %f %f",
                &pEntry->kind,
                &f0, &f1, &f2, &f3, &f4,
                &f5, &f6, &f7, &f8, &f9);

            pEntry->arg0 = f0;
            pEntry->arg1 = f1;
            pEntry->arg2 = f2;
            pEntry->arg3 = f3;
            pEntry->arg4 = f4;
            pEntry->arg5 = f5;
            pEntry->arg6 = f6;
            pEntry->arg7 = f7;
            pEntry->arg8 = f8;
            pEntry->arg9 = f9;

            switch (pEntry->kind)
            {
            case M_VERTEX_COLOR:
                pEntry->iarg3 = (int)f3;
                break;
            case M_VERTEX_TEX_COLOR:
                pEntry->iarg5 = (int)f5;
                break;
            case M_VERTEX_N_COLOR:
                pEntry->iarg6 = (int)f6;
                break;
            case M_VERTEX_N_TEX_COLOR:
                pEntry->iarg8 = (int)f8;
                break;
            default:
                break;
            }

            MemoryManager::Free((void*)entryLine);
        }
    }

    delete pStr;
    return true;
}

// ============================================================================
// C3D_Model::LoadFromBuffer (0x0074d3a0)
// ============================================================================
bool C3D_Model::LoadFromBuffer(int buffer_index)
{
    String line = NULL;
    Clear();

    CStream* pStr = new CStream(0);
    IBuffer* pBuf = GetIBuffer(buffer_index);
    if (pBuf == NULL)
    {
        delete pStr;
        return false;
    }

    pStr->LoadFromMemory(pBuf->m_pRawMemory, (int64)pBuf->m_UsedSize);
    if (pStr->GetMemory() == NULL)
    {
        delete pStr;
        return false;
    }

    pStr->m_ReadOnly = true;

    ReadLn(pStr, line);
    if (strcmp(line, "100") != 0)
    {
        delete pStr;
        return false;
    }

    ReadLn(pStr, line);
    if (line != NULL)
    {
        i_numb = (int)strtol(line, NULL, 10);
    }

    if (i_numb > 0)
    {
        MemoryManager::SetLength((void**)&i_val.arr, (int)(sizeof(REntry*) * (size_t)i_numb));
        i_val.length = i_numb;

        for (int i = 0; i < i_numb; ++i)
        {
            String entryLine = NULL;
            ReadLn(pStr, entryLine);

            REntry* pEntry = new REntry();
            i_val.arr[i] = pEntry;

            float f0 = 0.0f, f1 = 0.0f, f2 = 0.0f, f3 = 0.0f, f4 = 0.0f;
            float f5 = 0.0f, f6 = 0.0f, f7 = 0.0f, f8 = 0.0f, f9 = 0.0f;

            sscanf(
                entryLine,
                "%d %f %f %f %f %f %f %f %f %f %f",
                &pEntry->kind,
                &f0, &f1, &f2, &f3, &f4,
                &f5, &f6, &f7, &f8, &f9);

            pEntry->arg0 = f0;
            pEntry->arg1 = f1;
            pEntry->arg2 = f2;
            pEntry->arg3 = f3;
            pEntry->arg4 = f4;
            pEntry->arg5 = f5;
            pEntry->arg6 = f6;
            pEntry->arg7 = f7;
            pEntry->arg8 = f8;
            pEntry->arg9 = f9;

            switch (pEntry->kind)
            {
            case M_VERTEX_COLOR:
                pEntry->iarg3 = (int)f3;
                break;
            case M_VERTEX_TEX_COLOR:
                pEntry->iarg5 = (int)f5;
                break;
            case M_VERTEX_N_COLOR:
                pEntry->iarg6 = (int)f6;
                break;
            case M_VERTEX_N_TEX_COLOR:
                pEntry->iarg8 = (int)f8;
                break;
            default:
                break;
            }

            MemoryManager::Free((void*)entryLine);
        }
    }

    delete pStr;
    return true;
}

// ============================================================================
// C3D_Model::SaveToFile (0x0074d690)
// ============================================================================
bool C3D_Model::SaveToFile(String fname)
{
    FILE* fp = fopen(fname, "w");
    if (fp == NULL)
    {
        return false;
    }

    fprintf(fp, "%d\n", 100);
    fprintf(fp, "%d\n", i_numb);

    for (int i = 0; i < i_numb; ++i)
    {
        REntry* pEntry = i_val.arr[i];
        float a0 = pEntry->arg0;
        float a1 = pEntry->arg1;
        float a2 = pEntry->arg2;
        float a3 = pEntry->arg3;
        float a4 = pEntry->arg4;
        float a5 = pEntry->arg5;
        float a6 = pEntry->arg6;
        float a7 = pEntry->arg7;
        float a8 = pEntry->arg8;
        float a9 = pEntry->arg9;

        switch (pEntry->kind)
        {
        case M_VERTEX_COLOR:
            a3 = (float)pEntry->iarg3;
            break;
        case M_VERTEX_TEX_COLOR:
            a5 = (float)pEntry->iarg5;
            break;
        case M_VERTEX_N_COLOR:
            a6 = (float)pEntry->iarg6;
            break;
        case M_VERTEX_N_TEX_COLOR:
            a8 = (float)pEntry->iarg8;
            break;
        default:
            break;
        }

        fprintf(fp, "%d", pEntry->kind);
        fprintf(fp, " %10.4f", a0);
        fprintf(fp, " %10.4f", a1);
        fprintf(fp, " %10.4f", a2);
        fprintf(fp, " %10.4f", a3);
        fprintf(fp, " %10.4f", a4);
        fprintf(fp, " %10.4f", a5);
        fprintf(fp, " %10.4f", a6);
        fprintf(fp, " %10.4f", a7);
        fprintf(fp, " %10.4f", a8);
        fprintf(fp, " %10.4f", a9);
        fputc('\n', fp);
    }

    fclose(fp);
    return true;
}

// ============================================================================
// C3D_Model::SaveToBuffer (0x0074d980)
// ============================================================================
bool C3D_Model::SaveToBuffer(int buffer_index)
{
    IBuffer* pBuf = GetIBuffer(buffer_index);
    if (pBuf == NULL)
    {
        return false;
    }

    char line[2048];
    snprintf(line, sizeof(line), "%d\n", 100);
    pBuf->Write(line);
    snprintf(line, sizeof(line), "%d\n", i_numb);
    pBuf->Write(line);

    for (int i = 0; i < i_numb; ++i)
    {
        REntry* pEntry = i_val.arr[i];
        float a0 = pEntry->arg0;
        float a1 = pEntry->arg1;
        float a2 = pEntry->arg2;
        float a3 = pEntry->arg3;
        float a4 = pEntry->arg4;
        float a5 = pEntry->arg5;
        float a6 = pEntry->arg6;
        float a7 = pEntry->arg7;
        float a8 = pEntry->arg8;
        float a9 = pEntry->arg9;

        switch (pEntry->kind)
        {
        case M_VERTEX_COLOR:
            a3 = (float)pEntry->iarg3;
            break;
        case M_VERTEX_TEX_COLOR:
            a5 = (float)pEntry->iarg5;
            break;
        case M_VERTEX_N_COLOR:
            a6 = (float)pEntry->iarg6;
            break;
        case M_VERTEX_N_TEX_COLOR:
            a8 = (float)pEntry->iarg8;
            break;
        default:
            break;
        }

        snprintf(
            line,
            sizeof(line),
            "%d %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n",
            pEntry->kind,
            a0, a1, a2, a3, a4,
            a5, a6, a7, a8, a9);
        pBuf->Write(line);
    }

    pBuf->Seek(eBuffer_Start, 0);
    return true;
}

// ============================================================================
// C3D_Model::AddEntry (0x0074dbc0)
// ============================================================================
void C3D_Model::AddEntry(
    int kind,
    float arg0, float arg1, float arg2, float arg3, float arg4,
    float arg5, float arg6, float arg7, float arg8, float arg9)
{
    if (i_numb >= i_val.length)
    {
        int newCap = (i_numb != 0) ? (2 * i_numb) : 32;
        MemoryManager::SetLength((void**)&i_val.arr, (int)(sizeof(REntry*) * (size_t)newCap));
        i_val.length = newCap;
    }

    REntry* pEntry = new REntry();
    i_val.arr[i_numb] = pEntry;

    pEntry->kind = kind;
    pEntry->arg0 = arg0;
    pEntry->arg1 = arg1;
    pEntry->arg2 = arg2;
    pEntry->arg3 = arg3;
    pEntry->arg4 = arg4;
    pEntry->arg5 = arg5;
    pEntry->arg6 = arg6;
    pEntry->arg7 = arg7;
    pEntry->arg8 = arg8;
    pEntry->arg9 = arg9;

    ++i_numb;
}

// ============================================================================
// C3D_Model::Draw (0x0074dca0)
// ============================================================================
void C3D_Model::Draw(float x, float y, float z, intptr_t tex)
{
    GraphicsRecorder* pRec = NULL;
    for (GraphicsRecorder* it = m_pRecorder.GetFirst(); it != NULL; it = it->GetNext())
    {
        if (it->m_TextureID == tex)
        {
            pRec = it;
            break;
        }
    }

    if (pRec != NULL)
    {
        if ((uintptr_t)tex <= 0x4000u &&
            (!GR_Texture_Exists((int)tex) || pRec->m_pTexture != tex_textures.arr[tex]->tex))
        {
            m_pRecorder.Delete(pRec, eDelete_delete);
            pRec = NULL;
        }
    }

    if (pRec == NULL)
    {
        pRec = new GraphicsRecorder();
        g_pRecorder = pRec;
        pRec->SetColour(Draw_Color);
        pRec->m_TextureID = tex;

        if (tex == -1)
        {
            pRec->m_pTexture = NULL;
        }
        else
        {
            RTexture* pRTex = NULL;
            if ((uintptr_t)tex <= 0x4000u)
            {
                pRTex = tex_textures.arr[tex];
            }
            else
            {
                pRTex = tex_textures.arr[((YYTPageEntry*)tex)->tp];
            }
            pRec->m_pTexture = pRTex->tex;
        }

        m_pRecorder.AddLast(pRec);

        bool usesGlobalColour = false;
        for (int i = 0; i < i_numb; ++i)
        {
            REntry* e = i_val.arr[i];
            switch (e->kind)
            {
            case M_PRIMITIVE_BEGIN:
                GR_3D_Primitive_Begin((int)lrint((double)e->arg0), tex);
                break;

            case M_PRIMITIVE_END:
                GR_3D_Primitive_End();
                break;

            case M_VERTEX:
                GR_3D_Vertex(e->arg0, e->arg1, e->arg2);
                usesGlobalColour = true;
                break;

            case M_VERTEX_COLOR:
                GR_3D_Vertex_Color(e->arg0, e->arg1, e->arg2, (TColor)e->iarg3, e->arg4);
                break;

            case M_VERTEX_TEX:
                GR_3D_Vertex_Texture(e->arg0, e->arg1, e->arg2, e->arg3, e->arg4);
                usesGlobalColour = true;
                break;

            case M_VERTEX_TEX_COLOR:
                GR_3D_Vertex_Texture_Color(e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, (TColor)e->iarg5, e->arg6);
                break;

            case M_VERTEX_N:
                GR_3D_Vertex_N(e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, e->arg5);
                usesGlobalColour = true;
                break;

            case M_VERTEX_N_COLOR:
                GR_3D_Vertex_N_Color(e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, e->arg5, (TColor)e->iarg6, e->arg7);
                break;

            case M_VERTEX_N_TEX:
                GR_3D_Vertex_N_Texture(e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, e->arg5, e->arg6, e->arg7);
                usesGlobalColour = true;
                break;

            case M_VERTEX_N_TEX_COLOR:
                GR_3D_Vertex_N_Texture_Color(
                    e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, e->arg5,
                    e->arg6, e->arg7, (TColor)e->iarg8, e->arg9);
                break;

            case M_SHAPE_BLOCK:
                GR_3D_Draw_Block(e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, e->arg5, tex, e->arg6, e->arg7);
                usesGlobalColour = true;
                break;

            case M_SHAPE_CYLINDER:
                GR_3D_Draw_Cylinder(
                    e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, e->arg5,
                    tex, e->arg6, e->arg7, e->barg8, e->iarg9);
                usesGlobalColour = true;
                break;

            case M_SHAPE_CONE:
                GR_3D_Draw_Cone(
                    e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, e->arg5,
                    tex, e->arg6, e->arg7, e->barg8, e->iarg9);
                usesGlobalColour = true;
                break;

            case M_SHAPE_ELLIPSOID:
                GR_3D_Draw_Ellipsoid(
                    e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, e->arg5,
                    tex, e->arg6, e->arg7, e->iarg8);
                usesGlobalColour = true;
                break;

            case M_SHAPE_WALL:
                GR_3D_Draw_Wall(e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, e->arg5, tex, e->arg6, e->arg7);
                usesGlobalColour = true;
                break;

            case M_SHAPE_FLOOR:
                GR_3D_Draw_Floor(e->arg0, e->arg1, e->arg2, e->arg3, e->arg4, e->arg5, tex, e->arg6, e->arg7);
                usesGlobalColour = true;
                break;

            default:
                break;
            }
        }

        if (!usesGlobalColour)
        {
            pRec->SetColour(1);
        }

        g_pRecorder = NULL;
    }
    else
    {
        unsigned int col = pRec->GetColour();
        if (col != 1u && col != (Draw_Color & 0xFFFFFFFEu))
        {
            pRec->ChangeColour(Draw_Color);
        }
    }

    pRec->Draw(x, y, z);
}

// ============================================================================
// Internal helper to append a new zeroed REntry to model `ind`
// ============================================================================
static REntry* _AllocModelEntry(int ind)
{
    if (ind < 0 || ind >= g_ModelNumb)
    {
        return NULL;
    }

    C3D_Model* pModel = g_TheModels.arr[ind];
    if (pModel == NULL)
    {
        return NULL;
    }

    if (pModel->i_numb >= pModel->i_val.length)
    {
        int newCap = (pModel->i_numb != 0) ? (2 * pModel->i_numb) : 32;
        MemoryManager::SetLength((void**)&pModel->i_val.arr, (int)(sizeof(REntry*) * (size_t)newCap));
        pModel->i_val.length = newCap;
    }

    REntry* pEntry = new REntry();
    memset(pEntry, 0, sizeof(REntry));
    pModel->i_val.arr[pModel->i_numb] = pEntry;
    pModel->i_numb++;
    return pEntry;
}

// ============================================================================
// GR_3DM_* Global Model Manager API (0x0074e480 .. 0x0074f7e9)
// ============================================================================

int GR_3DM_Create()
{
    int idx = g_ModelNumb;
    for (int i = 0; i < g_ModelNumb; ++i)
    {
        if (g_TheModels.arr[i] == NULL)
        {
            idx = i;
            break;
        }
    }

    if (idx == g_ModelNumb)
    {
        if (g_ModelNumb >= g_TheModels.length)
        {
            int newLen = g_ModelNumb + 16;
            MemoryManager::SetLength((void**)&g_TheModels.arr, (int)(sizeof(C3D_Model*) * (size_t)newLen));
            g_TheModels.length = newLen;
        }
        ++g_ModelNumb;
    }

    g_TheModels.arr[idx] = new C3D_Model();
    return idx;
}

void GR_3DM_Destroy(int ind)
{
    if (ind >= 0 && ind < g_ModelNumb && g_TheModels.arr[ind] != NULL)
    {
        delete g_TheModels.arr[ind];
        g_TheModels.arr[ind] = NULL;
    }
}

void GR_3DM_Clear(int ind)
{
    if (ind >= 0 && ind < g_ModelNumb && g_TheModels.arr[ind] != NULL)
    {
        g_TheModels.arr[ind]->Clear();
    }
}

bool GR_3DM_LoadFromFile(int ind, String fname)
{
    if (ind >= 0 && ind < g_ModelNumb && g_TheModels.arr[ind] != NULL)
    {
        return g_TheModels.arr[ind]->LoadFromFile(fname);
    }
    return false;
}

bool GR_3DM_LoadFromBuffer(int ind, int buffer_index)
{
    if (ind >= 0 && ind < g_ModelNumb && g_TheModels.arr[ind] != NULL)
    {
        return g_TheModels.arr[ind]->LoadFromBuffer(buffer_index);
    }
    return false;
}

bool GR_3DM_SaveToFile(int ind, String fname)
{
    if (ind >= 0 && ind < g_ModelNumb && g_TheModels.arr[ind] != NULL)
    {
        return g_TheModels.arr[ind]->SaveToFile(fname);
    }
    return false;
}

bool GR_3DM_SaveToBuffer(int ind, int buffer_index)
{
    if (ind >= 0 && ind < g_ModelNumb && g_TheModels.arr[ind] != NULL)
    {
        return g_TheModels.arr[ind]->SaveToBuffer(buffer_index);
    }
    return false;
}

void GR_3DM_Draw(int ind, float x, float y, float z, intptr_t tex)
{
    if (ind >= 0 && ind < g_ModelNumb && g_TheModels.arr[ind] != NULL)
    {
        g_TheModels.arr[ind]->Draw(x, y, z, tex);
    }
}

void GR_3DM_Primitive_Begin(int ind, int kind)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind = M_PRIMITIVE_BEGIN;
        e->arg0 = (float)kind;
    }
}

void GR_3DM_Vertex(int ind, float xx, float yy, float zz)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind = M_VERTEX;
        e->arg0 = xx;
        e->arg1 = yy;
        e->arg2 = zz;
    }
}

void GR_3DM_Vertex_Color(int ind, float xx, float yy, float zz, TColor col, float alpha)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind  = M_VERTEX_COLOR;
        e->arg0  = xx;
        e->arg1  = yy;
        e->arg2  = zz;
        e->iarg3 = (int)col;
        e->arg4  = alpha;
    }
}

void GR_3DM_Vertex_Texture(int ind, float xx, float yy, float zz, float u, float v)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind = M_VERTEX_TEX;
        e->arg0 = xx;
        e->arg1 = yy;
        e->arg2 = zz;
        e->arg3 = u;
        e->arg4 = v;
    }
}

void GR_3DM_Vertex_Texture_Color(int ind, float xx, float yy, float zz, float u, float v, TColor col, float alpha)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind  = M_VERTEX_TEX_COLOR;
        e->arg0  = xx;
        e->arg1  = yy;
        e->arg2  = zz;
        e->arg3  = u;
        e->arg4  = v;
        e->iarg5 = (int)col;
        e->arg6  = alpha;
    }
}

void GR_3DM_Vertex_N(int ind, float xx, float yy, float zz, float xn, float yn, float zn)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind = M_VERTEX_N;
        e->arg0 = xx;
        e->arg1 = yy;
        e->arg2 = zz;
        e->arg3 = xn;
        e->arg4 = yn;
        e->arg5 = zn;
    }
}

void GR_3DM_Vertex_N_Color(int ind, float xx, float yy, float zz, float xn, float yn, float zn, TColor col, float alpha)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind  = M_VERTEX_N_COLOR;
        e->arg0  = xx;
        e->arg1  = yy;
        e->arg2  = zz;
        e->arg3  = xn;
        e->arg4  = yn;
        e->arg5  = zn;
        e->iarg6 = (int)col;
        e->arg7  = alpha;
    }
}

void GR_3DM_Vertex_N_Texture(int ind, float xx, float yy, float zz, float xn, float yn, float zn, float u, float v)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind = M_VERTEX_N_TEX;
        e->arg0 = xx;
        e->arg1 = yy;
        e->arg2 = zz;
        e->arg3 = xn;
        e->arg4 = yn;
        e->arg5 = zn;
        e->arg6 = u;
        e->arg7 = v;
    }
}

void GR_3DM_Vertex_N_Texture_Color(
    int ind,
    float xx, float yy, float zz,
    float xn, float yn, float zn,
    float u, float v, TColor col, float alpha)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind  = M_VERTEX_N_TEX_COLOR;
        e->arg0  = xx;
        e->arg1  = yy;
        e->arg2  = zz;
        e->arg3  = xn;
        e->arg4  = yn;
        e->arg5  = zn;
        e->arg6  = u;
        e->arg7  = v;
        e->iarg8 = (int)col;
        e->arg9  = alpha;
    }
}

void GR_3DM_Primitive_End(int ind)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind = M_PRIMITIVE_END;
    }
}

void GR_3DM_Block(int ind, float x1, float y1, float z1, float x2, float y2, float z2, float hrep, float vrep)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind = M_SHAPE_BLOCK;
        e->arg0 = x1;
        e->arg1 = y1;
        e->arg2 = z1;
        e->arg3 = x2;
        e->arg4 = y2;
        e->arg5 = z2;
        e->arg6 = hrep;
        e->arg7 = vrep;
    }
}

void GR_3DM_Cylinder(
    int ind,
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    float hrep, float vrep, bool close, int steps)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind  = M_SHAPE_CYLINDER;
        e->arg0  = x1;
        e->arg1  = y1;
        e->arg2  = z1;
        e->arg3  = x2;
        e->arg4  = y2;
        e->arg5  = z2;
        e->arg6  = hrep;
        e->arg7  = vrep;
        e->iarg8 = close ? 1 : 0;
        e->iarg9 = steps;
    }
}

void GR_3DM_Cone(
    int ind,
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    float hrep, float vrep, bool close, int steps)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind  = M_SHAPE_CONE;
        e->arg0  = x1;
        e->arg1  = y1;
        e->arg2  = z1;
        e->arg3  = x2;
        e->arg4  = y2;
        e->arg5  = z2;
        e->arg6  = hrep;
        e->arg7  = vrep;
        e->iarg8 = close ? 1 : 0;
        e->iarg9 = steps;
    }
}

void GR_3DM_Ellipsoid(
    int ind,
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    float hrep, float vrep, int steps)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind  = M_SHAPE_ELLIPSOID;
        e->arg0  = x1;
        e->arg1  = y1;
        e->arg2  = z1;
        e->arg3  = x2;
        e->arg4  = y2;
        e->arg5  = z2;
        e->arg6  = hrep;
        e->arg7  = vrep;
        e->iarg8 = steps;
    }
}

void GR_3DM_Wall(int ind, float x1, float y1, float z1, float x2, float y2, float z2, float hrep, float vrep)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind = M_SHAPE_WALL;
        e->arg0 = x1;
        e->arg1 = y1;
        e->arg2 = z1;
        e->arg3 = x2;
        e->arg4 = y2;
        e->arg5 = z2;
        e->arg6 = hrep;
        e->arg7 = vrep;
    }
}

void GR_3DM_Floor(int ind, float x1, float y1, float z1, float x2, float y2, float z2, float hrep, float vrep)
{
    REntry* e = _AllocModelEntry(ind);
    if (e != NULL)
    {
        e->kind = M_SHAPE_FLOOR;
        e->arg0 = x1;
        e->arg1 = y1;
        e->arg2 = z1;
        e->arg3 = x2;
        e->arg4 = y2;
        e->arg5 = z2;
        e->arg6 = hrep;
        e->arg7 = vrep;
    }
}
