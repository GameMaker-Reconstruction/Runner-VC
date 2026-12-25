// ============================================================================
// Files/Graphics/Graphics_Support.cpp
// Color conversion helpers, BMP/PNG image export utilities, and the GMS2/Zeus
// camera system (CCamera, CCameraManager, g_CM, camera_* & view_* GML API).
// ============================================================================

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <new>
#include <png.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/IO/LoadSave.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Runner/YYFile.h"
#include "Files/Script/Script_Main.h"
#include "Files/Variable/Variable_BuiltIn.h"
#include "Files/Graphics/Graphics_Support.h"


#include "Files/Graphics_API/Graphics.h"

// ============================================================================
// External Runner globals and helpers
// ============================================================================

extern CRoom*        Run_Room;
extern int           Current_Object;
extern bool          g_fJSGarbageCollection;
extern YYObjectBase* g_pGlobal;
extern int           g_RenderTargetActive;
extern float         g_ViewAreaX;
extern float         g_ViewAreaY;
extern float         g_ViewAreaW;
extern float         g_ViewAreaH;
extern float         g_ViewAreaA;

extern void SetViewExtents(float _x, float _y, float _w, float _h, float _a);
extern void EnsureDirectoryIsCreated(const char* _pFilename);

// ============================================================================
// Global camera manager instance (Files/Graphics/Graphics_Support.cpp:371)
// ============================================================================

CCameraManager g_CM;

// ============================================================================
// Color conversion helpers (Files/Graphics/Graphics_Support.cpp:41-175)
// ============================================================================

unsigned int ConvertAlpha(float _alpha)
{
    float v = fminf(1.0f, _alpha);
    if (v < 0.0f)
    {
        return 0;
    }
    return (unsigned int)(v * 255.0f);
}

TColor GR_RGBA_To_D3DColor(int _red, int _green, int _blue, unsigned int _alpha)
{
    return (_alpha << 24) | ((_red & 0xFF) << 16) | ((_green & 0xFF) << 8) | (_blue & 0xFF);
}

TColor GR_Color_To_D3DColor(TColor _col, unsigned int _alpha)
{
#if defined(_WIN32)
    return (_alpha << 24) | ((_col & 0x0000FFu) << 16) | (_col & 0x00FF00u) | ((_col >> 16) & 0x0000FFu);
#else
    return (_alpha << 24) | (_col & 0xFFFFFFu);
#endif
}

TColor GR_D3DColor_Change_Alpha(TColor _col, unsigned int _alpha)
{
    return (_alpha << 24) | (_col & 0xFFFFFFu);
}

TColor GR_D3DColor_To_Color(TColor _col)
{
#if defined(_WIN32)
    return (_col & 0xFF00FF00u) | ((_col & 0x0000FFu) << 16) | ((_col >> 16) & 0x0000FFu);
#else
    return _col;
#endif
}

TColor GR_Color_Merge(TColor _col1, TColor _col2, float _lerp)
{
    float invLerp = 1.0f - _lerp;
    unsigned int r = (unsigned int)(unsigned char)lrint((double)((float)(_col2 & 0xFFu) * _lerp + (float)(_col1 & 0xFFu) * invLerp));
    unsigned int g = (unsigned int)(unsigned char)lrint((double)((float)((_col2 >> 8) & 0xFFu) * _lerp + (float)((_col1 >> 8) & 0xFFu) * invLerp));
    unsigned int b = (unsigned int)(unsigned char)lrint((double)((float)((_col2 >> 16) & 0xFFu) * _lerp + (float)((_col1 >> 16) & 0xFFu) * invLerp));
    return r | (g << 8) | (b << 16);
}

// ============================================================================
// BMP & PNG image export helpers (Files/Graphics/Graphics_Support.cpp:178-365)
// ============================================================================

char* CreateBMP(void* _pBuffer, int _width, int _height, int* out_pFileSize, int _bytesPerPixel)
{
    int imageSize = _height * 3 * _width;
    int fileSize  = imageSize + 54;
    *out_pFileSize = fileSize;

    char* pOut = (char*)MemoryManager::Alloc((size_t)fileSize, "Files/Graphics/Graphics_Support.cpp", 182, true);

    // 14-byte BITMAPFILEHEADER
    pOut[0] = 'B';
    pOut[1] = 'M';
    *(uint32*)(pOut + 2)  = (uint32)fileSize;
    *(uint16*)(pOut + 6)  = 0;
    *(uint16*)(pOut + 8)  = 0;
    *(uint32*)(pOut + 10) = 54;

    // 40-byte BITMAPINFOHEADER
    *(uint32*)(pOut + 14) = 40;
    *(int32*)(pOut + 18)  = _width;
    *(int32*)(pOut + 22)  = _height;
    *(uint16*)(pOut + 26) = 1;
    *(uint16*)(pOut + 28) = 24;
    *(uint32*)(pOut + 30) = 0;
    *(uint32*)(pOut + 34) = (uint32)imageSize;
    *(int32*)(pOut + 38)  = 0;
    *(int32*)(pOut + 42)  = 0;
    *(uint32*)(pOut + 46) = 0;
    *(uint32*)(pOut + 50) = 0;

    if ((_height > 0) && (_width > 0))
    {
        char* pSrcBase = (char*)_pBuffer;
        char* pDstRow  = pOut + 54;
        for (int y = _height - 1; y >= 0; --y)
        {
            char* pSrc = pSrcBase + (y * _width * _bytesPerPixel);
            char* pDst = pDstRow;
            for (int x = 0; x < _width; ++x)
            {
                pDst[0] = pSrc[0];
                pDst[1] = pSrc[1];
                pDst[2] = pSrc[2];
                pSrc += _bytesPerPixel;
                pDst += 3;
            }
            pDstRow += 3 * _width;
        }
    }

    return pOut;
}

static void pngWriteFn(png_structp png_ptr, png_bytep inBytes, png_size_t byteCountToWrite)
{
    HYYFILE hFile = (HYYFILE)png_get_io_ptr(png_ptr);
    if (hFile != NULL)
    {
        LoadSave::fwrite(inBytes, 1, byteCountToWrite, hFile);
    }
}

static void pngFlushFn(png_structp png_ptr)
{
    (void)png_ptr;
}

bool WritePNG32(char* _pFilename, void* _pBuffer, int _width, int _height)
{
    char fullPath[2048];
    LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), _pFilename);
    EnsureDirectoryIsCreated(fullPath);

    HYYFILE fp = LoadSave::fopen(fullPath, "wb");
    if (fp == NULL)
    {
        return false;
    }

    png_structp png_ptr  = NULL;
    png_infop   info_ptr = NULL;
    bool        result   = false;

    png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (png_ptr == NULL)
    {
        dbg_csol.Output("[write_png_file] png_create_write_struct failed\n");
        goto cleanup;
    }

    info_ptr = png_create_info_struct(png_ptr);
    if (info_ptr == NULL)
    {
        dbg_csol.Output("[write_png_file] png_create_info_struct failed\n");
        goto cleanup;
    }

    if (setjmp(png_jmpbuf(png_ptr)))
    {
        dbg_csol.Output("[write_png_file] Error during init_io\n");
        goto cleanup;
    }

    png_set_write_fn(png_ptr, (png_voidp)fp, pngWriteFn, pngFlushFn);

    if (setjmp(png_jmpbuf(png_ptr)))
    {
        dbg_csol.Output("[write_png_file] Error during writing header\n");
        goto cleanup;
    }

    png_set_IHDR(
        png_ptr,
        info_ptr,
        (png_uint_32)_width,
        (png_uint_32)_height,
        8,
        PNG_COLOR_TYPE_RGB_ALPHA,
        PNG_INTERLACE_NONE,
        PNG_COMPRESSION_TYPE_BASE,
        PNG_FILTER_TYPE_BASE);

    png_write_info(png_ptr, info_ptr);

    if (setjmp(png_jmpbuf(png_ptr)))
    {
        dbg_csol.Output("[write_png_file] Error during writing bytes");
        goto cleanup;
    }

    {
        png_bytep* row_pointers = (png_bytep*)malloc((size_t)_height * sizeof(png_bytep));
        png_bytep  pSrc         = (png_bytep)_pBuffer;
        for (int y = 0; y < _height; ++y)
        {
            row_pointers[y] = pSrc;
            pSrc += _width * 4;
        }

        png_write_image(png_ptr, row_pointers);

        if (setjmp(png_jmpbuf(png_ptr)))
        {
            dbg_csol.Output("[write_png_file] Error during end of write");
            result = false;
        }
        else
        {
            png_write_end(png_ptr, info_ptr);
            result = true;
        }

        if (row_pointers != NULL)
        {
            free(row_pointers);
        }
    }

cleanup:
    png_destroy_write_struct(&png_ptr, &info_ptr);
    LoadSave::fclose(fp);
    return result;
}

// ============================================================================
// CCamera implementation
// ============================================================================

CCamera::CCamera()
{
    m_ID = -1;
    m_projMat.Unit();
    m_viewMat.Unit();
    m_invProjMat.Unit();
    m_invViewMat.Unit();

    m_viewX       = 0.0f;
    m_viewY       = 0.0f;
    m_viewWidth   = 0.0f;
    m_viewHeight  = 0.0f;
    m_viewSpeedX  = 0.0f;
    m_viewSpeedY  = 0.0f;
    m_viewBorderX = 0.0f;
    m_viewBorderY = 0.0f;
    m_viewAngle   = 0.0f;

    m_targetInstance = -1;
    m_beginScriptID  = -1;
    m_endScriptID    = -1;
    m_updateScriptID = -1;
    m_is2D           = true;
    m_isViewDirty    = false;
}

CCamera::~CCamera()
{
}

void CCamera::ApplyMatrices()
{
    if (m_isViewDirty)
    {
        float cx = m_viewX + (m_viewWidth * 0.5f);
        float cy = m_viewY + (m_viewHeight * 0.5f);
        if (IsOrthoProj())
        {
            Build2DView(cx, cy);
        }
        else
        {
            Build3DView(cx, cy);
        }
    }

    if (IsOrthoProj())
    {
        yyVector3 vLeft(-1.0f, 0.0f, 0.0f);
        yyVector3 vRight(1.0f, 0.0f, 0.0f);
        yyVector3 vTop(0.0f, 1.0f, 0.0f);
        yyVector3 vBottom(0.0f, -1.0f, 0.0f);

        yyVector3 left   = m_invViewProjMat.TransformVec3(&vLeft);
        yyVector3 right  = m_invViewProjMat.TransformVec3(&vRight);
        yyVector3 top    = m_invViewProjMat.TransformVec3(&vTop);
        yyVector3 bottom = m_invViewProjMat.TransformVec3(&vBottom);

        yyVector3 wvec = right - left;
        yyVector3 hvec = top - bottom;

        yyVector3 camPos = GetCamPos();

        g_ViewAreaW = wvec.Length();
        g_ViewAreaH = hvec.Length();
        g_ViewAreaX = camPos.x - (g_ViewAreaW * 0.5f);
        g_ViewAreaY = camPos.y - (g_ViewAreaH * 0.5f);

        hvec.Normalise();
        float angle = acosf(hvec.y);
        if (hvec.x < 0.0f)
        {
            angle = 6.2831855f - angle;
        }
        g_ViewAreaA = (angle / 6.2831855f) * 360.0f;

        SetViewExtents(g_ViewAreaX, g_ViewAreaY, g_ViewAreaW, g_ViewAreaH, g_ViewAreaA);
    }
    else
    {
        g_ViewAreaX = 0.0f;
        g_ViewAreaY = 0.0f;
        if (Run_Room != NULL)
        {
            g_ViewAreaW = (float)Run_Room->r_width;
            g_ViewAreaH = (float)Run_Room->r_height;
        }
        else
        {
            g_ViewAreaW = 1.0f;
            g_ViewAreaH = 1.0f;
        }
        g_ViewAreaA = 0.0f;
        SetViewExtents(g_ViewAreaX, g_ViewAreaY, g_ViewAreaW, g_ViewAreaH, g_ViewAreaA);
    }

    yyMatrix proj;
    if (g_RenderTargetActive == -1)
    {
        proj = m_projMat;
    }
    else
    {
        yyMatrix flipY;
        flipY.SetScale(1.0f, -1.0f, 1.0f);
        yyMatrix::Multiply(&proj, &m_projMat, &flipY);
    }

    Graphics::SetMatrix(eM_View, m_viewMat.m);
    Graphics::SetMatrix(eM_Projection, proj.m);
}

void CCamera::ExecuteScript(int _scriptID)
{
    if (_scriptID == -1)
    {
        return;
    }

    RValue res;
    res.kind = VALUE_REAL;
    res.v32  = 0;

    int prevObject = Current_Object;
    Current_Object = m_ID;

    CInstance* pInst = NULL;
    if (g_fJSGarbageCollection)
    {
        pInst = (CInstance*)g_pGlobal;
    }
    else
    {
        pInst = g_CM.GetScriptInstance();
    }

    if (pInst != NULL)
    {
        Script_Perform(_scriptID, pInst, pInst, 0, &res, NULL);
    }

    FREE_RValue(&res);
    Current_Object = prevObject;
}

void CCamera::Begin()
{
    ExecuteScript(m_beginScriptID);
}

void CCamera::End()
{
    ExecuteScript(m_endScriptID);
}

void CCamera::CameraUpdate()
{
    if (m_updateScriptID != -1)
    {
        ExecuteScript(m_updateScriptID);
    }
    else if (m_targetInstance >= 0)
    {
        CInstance* pTarget = NULL;
        if (m_targetInstance > 99999)
        {
            CInstance* pFound = CInstance::ms_ID2Instance.Find((unsigned int)m_targetInstance);
            if ((pFound != NULL) && !pFound->i_marked && !pFound->i_deactivated)
            {
                pTarget = pFound;
            }
        }
        else
        {
            CObjectGM* pObj = g_ObjectHash->Find((unsigned int)m_targetInstance);
            if (pObj != NULL)
            {
                SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetRecursiveIterator().m_pCurrent;
                while (pNode != NULL)
                {
                    CInstance* pInst = pNode->m_pObj;
                    if (pInst == NULL)
                    {
                        break;
                    }
                    pNode = pNode->m_pNext;
                    if (!pInst->i_marked && !pInst->i_deactivated)
                    {
                        pTarget = pInst;
                        break;
                    }
                }
            }
        }

        if (pTarget != NULL)
        {
            float halfW = m_viewWidth * 0.5f;
            float halfH = m_viewHeight * 0.5f;
            float newX  = m_viewX;
            float newY  = m_viewY;

            if (pTarget->m_bbox_dirty)
            {
                pTarget->Compute_BoundingBox(true);
            }

            float tx = floorf(pTarget->i_x);
            float ty = floorf(pTarget->i_y);

            if ((m_viewBorderX + m_viewBorderX) >= m_viewWidth)
            {
                newX = tx - halfW;
            }
            else if (m_viewX > (tx - m_viewBorderX))
            {
                newX = tx - m_viewBorderX;
            }
            else if ((tx + m_viewBorderX) > (m_viewX + m_viewWidth))
            {
                newX = (tx + m_viewBorderX) - m_viewWidth;
            }

            if ((m_viewBorderY + m_viewBorderY) >= m_viewHeight)
            {
                newY = ty - halfH;
            }
            else if (m_viewY > (ty - m_viewBorderY))
            {
                newY = ty - m_viewBorderY;
            }
            else if ((ty + m_viewBorderY) > (m_viewY + m_viewHeight))
            {
                newY = (ty + m_viewBorderY) - m_viewHeight;
            }

            newX = fmaxf(0.0f, newX);
            if ((newX + m_viewWidth) > (float)Run_Room->r_width)
            {
                newX = (float)Run_Room->r_width - m_viewWidth;
            }

            newY = fmaxf(0.0f, newY);
            if ((newY + m_viewHeight) > (float)Run_Room->r_height)
            {
                newY = (float)Run_Room->r_height - m_viewHeight;
            }

            if (m_viewSpeedX >= 0.0f)
            {
                if ((m_viewX > newX) && ((m_viewX - newX) > m_viewSpeedX))
                {
                    newX = m_viewX - m_viewSpeedX;
                }
                if ((newX > m_viewX) && ((newX - m_viewX) > m_viewSpeedX))
                {
                    newX = m_viewX + m_viewSpeedX;
                }
            }

            if (m_viewSpeedY >= 0.0f)
            {
                if ((m_viewY > newY) && ((m_viewY - newY) > m_viewSpeedY))
                {
                    newY = m_viewY - m_viewSpeedY;
                }
                if ((newY > m_viewY) && ((newY - m_viewY) > m_viewSpeedY))
                {
                    newY = m_viewY + m_viewSpeedY;
                }
            }

            m_viewX = newX;
            m_viewY = newY;

            if (IsOrthoProj())
            {
                Build2DView(newX + halfW, newY + halfH);
            }
            else
            {
                Build3DView(newX + halfW, newY + halfH);
            }
        }
    }

    if (m_isViewDirty)
    {
        float cx = m_viewX + (m_viewWidth * 0.5f);
        float cy = m_viewY + (m_viewHeight * 0.5f);
        if (IsOrthoProj())
        {
            Build2DView(cx, cy);
        }
        else
        {
            Build3DView(cx, cy);
        }
    }
}

void CCamera::SetID(int _id)
{
    m_ID = _id;
}

int CCamera::GetID()
{
    return m_ID;
}

void CCamera::Update2D()
{
    m_is2D = (m_projMat.m[11] == 0.0f) &&
             (m_projMat.m[4]  == 0.0f) &&
             (m_projMat.m[8]  == 0.0f) &&
             (m_projMat.m[1]  == 0.0f) &&
             (m_projMat.m[9]  == 0.0f) &&
             (m_projMat.m[2]  == 0.0f) &&
             (m_projMat.m[6]  == 0.0f) &&
             (m_viewMat.m[2]  == 0.0f) &&
             (m_viewMat.m[6]  == 0.0f);
}

void CCamera::SetProjMat(yyMatrix& _mat)
{
    m_projMat    = _mat;
    m_invProjMat = _mat;
    m_invProjMat.Invert();
    yyMatrix::Multiply(&m_viewProjMat, &m_viewMat, &m_projMat);
    m_invViewProjMat = m_viewProjMat;
    m_invViewProjMat.Invert();
    Update2D();
}

yyMatrix CCamera::GetProjMat()
{
    return m_projMat;
}

void CCamera::SetViewMat(yyMatrix& _mat)
{
    m_viewMat    = _mat;
    m_invViewMat = _mat;
    m_invViewMat.Invert();
    yyMatrix::Multiply(&m_viewProjMat, &m_viewMat, &m_projMat);
    m_invViewProjMat = m_viewProjMat;
    m_invViewProjMat.Invert();
    Update2D();
}

yyMatrix CCamera::GetViewMat()
{
    return m_viewMat;
}

yyMatrix CCamera::GetViewProjMat()
{
    return m_viewProjMat;
}

yyMatrix CCamera::GetInvProjMat()
{
    return m_invProjMat;
}

yyMatrix CCamera::GetInvViewMat()
{
    return m_invViewMat;
}

yyMatrix CCamera::GetInvViewProjMat()
{
    return m_invViewProjMat;
}

void CCamera::SetViewX(float _viewX)          { m_viewX = _viewX; }
float CCamera::GetViewX()                     { return m_viewX; }
void CCamera::SetViewY(float _viewY)          { m_viewY = _viewY; }
float CCamera::GetViewY()                     { return m_viewY; }
void CCamera::SetViewWidth(float _width)      { m_viewWidth = _width; }
float CCamera::GetViewWidth()                 { return m_viewWidth; }
void CCamera::SetViewHeight(float _height)    { m_viewHeight = _height; }
float CCamera::GetViewHeight()                { return m_viewHeight; }
void CCamera::SetViewSpeedX(float _speed)     { m_viewSpeedX = _speed; }
float CCamera::GetViewSpeedX()                { return m_viewSpeedX; }
void CCamera::SetViewSpeedY(float _speed)     { m_viewSpeedY = _speed; }
float CCamera::GetViewSpeedY()                { return m_viewSpeedY; }
void CCamera::SetViewBorderX(float _border)   { m_viewBorderX = _border; }
float CCamera::GetViewBorderX()               { return m_viewBorderX; }
void CCamera::SetViewBorderY(float _border)   { m_viewBorderY = _border; }
float CCamera::GetViewBorderY()               { return m_viewBorderY; }
void CCamera::SetViewAngle(float _angle)      { m_viewAngle = _angle; }
float CCamera::GetViewAngle()                 { return m_viewAngle; }
void CCamera::SetTargetInstance(int _inst)    { m_targetInstance = _inst; }
int CCamera::GetTargetInstance()              { return m_targetInstance; }
void CCamera::SetBeginScript(int _scriptID)   { m_beginScriptID = _scriptID; }
int CCamera::GetBeginScript()                 { return m_beginScriptID; }
void CCamera::SetEndScript(int _scriptID)     { m_endScriptID = _scriptID; }
int CCamera::GetEndScript()                   { return m_endScriptID; }
void CCamera::SetUpdateScript(int _scriptID)  { m_updateScriptID = _scriptID; }
int CCamera::GetUpdateScript()                { return m_updateScriptID; }
void CCamera::SetViewDirty()                  { m_isViewDirty = true; }
bool CCamera::IsViewDirty()                   { return m_isViewDirty; }
bool CCamera::IsOrthoProj()                   { return m_projMat.m[11] == 0.0f; }
bool CCamera::Is2D()                          { return m_is2D; }

yyVector3 CCamera::GetCamPos()
{
    return yyVector3(m_invViewMat.m[12], m_invViewMat.m[13], m_invViewMat.m[14]);
}

yyVector3 CCamera::GetCamDir()
{
    yyVector3 dir(m_viewMat.m[2], m_viewMat.m[6], m_viewMat.m[10]);
    dir.Normalise();
    return dir;
}

yyVector3 CCamera::GetCamUp()
{
    yyVector3 up(m_viewMat.m[1], m_viewMat.m[5], m_viewMat.m[9]);
    up.Normalise();
    return up;
}

yyVector3 CCamera::GetCamRight()
{
    // Preserves exact GMS 1.4.9999 binary behavior (reads m_viewMat.m[8] for all 3 components)
    yyVector3 right(m_viewMat.m[8], m_viewMat.m[8], m_viewMat.m[8]);
    right.Normalise();
    return right;
}

void CCamera::Build2DView(float _targX, float _targY)
{
    yyVector3 pos(_targX, _targY, -16000.0f);
    yyVector3 at(_targX, _targY, 0.0f);
    float rad = m_viewAngle * -0.017453292f;
    yyVector3 up(sinf(rad), cosf(rad), 0.0f);

    yyMatrix viewMat;
    yyMatrix projMat;
    yyMatrix::LookAtLH(&viewMat, &pos, &at, &up);
    yyMatrix::OrthoLH(&projMat, m_viewWidth, m_viewHeight, 1.0f, 32000.0f);

    SetViewMat(viewMat);
    SetProjMat(projMat);
    m_isViewDirty = false;
}

void CCamera::Build3DView(float _targX, float _targY)
{
    yyVector3 pos(_targX, _targY, -m_viewWidth);
    yyVector3 at(_targX, _targY, 0.0f);
    float rad = m_viewAngle * -0.017453292f;
    yyVector3 up(sinf(rad), cosf(rad), 0.0f);

    yyMatrix viewMat;
    yyMatrix projMat;
    yyMatrix::LookAtLH(&viewMat, &pos, &at, &up);
    yyMatrix::PerspectiveLH(&projMat, 1.0f, -m_viewHeight / m_viewWidth, 1.0f, 32000.0f);

    SetViewMat(viewMat);
    SetProjMat(projMat);
    m_isViewDirty = false;
}

void SerializeMatrix(yyMatrix* _m, IBuffer* _buffer)
{
    for (int i = 0; i < 16; ++i)
    {
        _buffer->Write(_m->m[i]);
    }
}

void DeSerializeMatrix(yyMatrix* _m, IBuffer* _buffer)
{
    for (int i = 0; i < 16; ++i)
    {
        _m->m[i] = _buffer->ReadFloat();
    }
}

void CCamera::Serialize(IBuffer* _buffer)
{
    _buffer->Write((int32)m_ID);
    SerializeMatrix(&m_projMat, _buffer);
    SerializeMatrix(&m_viewMat, _buffer);
    SerializeMatrix(&m_viewProjMat, _buffer);
    SerializeMatrix(&m_invProjMat, _buffer);
    SerializeMatrix(&m_invViewMat, _buffer);
    SerializeMatrix(&m_invViewProjMat, _buffer);
    _buffer->Write(m_viewX);
    _buffer->Write(m_viewY);
    _buffer->Write(m_viewWidth);
    _buffer->Write(m_viewHeight);
    _buffer->Write(m_viewSpeedX);
    _buffer->Write(m_viewSpeedY);
    _buffer->Write(m_viewBorderX);
    _buffer->Write(m_viewBorderY);
    _buffer->Write(m_viewAngle);
    _buffer->Write((int32)m_targetInstance);
    _buffer->Write((int32)m_beginScriptID);
    _buffer->Write((int32)m_endScriptID);
    _buffer->Write((int32)m_updateScriptID);
    _buffer->Write(m_is2D);
    _buffer->Write(m_isViewDirty);
}

void CCamera::DeSerialize(IBuffer* _buffer)
{
    m_ID = _buffer->ReadS32();
    DeSerializeMatrix(&m_projMat, _buffer);
    DeSerializeMatrix(&m_viewMat, _buffer);
    DeSerializeMatrix(&m_viewProjMat, _buffer);
    DeSerializeMatrix(&m_invProjMat, _buffer);
    DeSerializeMatrix(&m_invViewMat, _buffer);
    DeSerializeMatrix(&m_invViewProjMat, _buffer);
    m_viewX          = _buffer->ReadFloat();
    m_viewY          = _buffer->ReadFloat();
    m_viewWidth      = _buffer->ReadFloat();
    m_viewHeight     = _buffer->ReadFloat();
    m_viewSpeedX     = _buffer->ReadFloat();
    m_viewSpeedY     = _buffer->ReadFloat();
    m_viewBorderX    = _buffer->ReadFloat();
    m_viewBorderY    = _buffer->ReadFloat();
    m_viewAngle      = _buffer->ReadFloat();
    m_targetInstance = _buffer->ReadS32();
    m_beginScriptID  = _buffer->ReadS32();
    m_endScriptID    = _buffer->ReadS32();
    m_updateScriptID = _buffer->ReadS32();
    m_is2D           = _buffer->ReadBool();
    m_isViewDirty    = _buffer->ReadBool();
}

void CCamera::CopyFrom(CCamera* _pFrom)
{
    m_projMat        = _pFrom->m_projMat;
    m_viewMat        = _pFrom->m_viewMat;
    m_viewProjMat    = _pFrom->m_viewProjMat;
    m_invProjMat     = _pFrom->m_invProjMat;
    m_invViewMat     = _pFrom->m_invViewMat;
    m_invViewProjMat = _pFrom->m_invViewProjMat;
    m_viewX          = _pFrom->m_viewX;
    m_viewY          = _pFrom->m_viewY;
    m_viewWidth      = _pFrom->m_viewWidth;
    m_viewHeight     = _pFrom->m_viewHeight;
    m_viewAngle      = _pFrom->m_viewAngle;
}

// ============================================================================
// CCameraManager implementation
// ============================================================================

CCameraManager::CCameraManager()
{
    m_currCameraID    = 0;
    m_activeCamera    = NULL;
    m_pScriptInstance = NULL;
    m_cameras         = (CCamera**)MemoryManager::Alloc(sizeof(CCamera*), "Files/Graphics/Graphics_Support.cpp", 1089, true);
    m_roomcameras     = (CCamera**)MemoryManager::Alloc(9 * sizeof(CCamera*), "Files/Graphics/Graphics_Support.cpp", 1091, true);
    m_cameraListSize  = 1;
    m_cameraListCurr  = 0;
    m_lastCamPos      = 0;
}

CCameraManager::~CCameraManager()
{
    Clean();
    MemoryManager::Free(m_cameras);
    MemoryManager::Free(m_roomcameras);
}

void CCameraManager::Clean()
{
    for (int i = 0; i < m_cameraListCurr; ++i)
    {
        MemoryManager::Free(m_cameras[i]);
    }
    m_currCameraID    = 0;
    m_activeCamera    = NULL;
    m_pScriptInstance = NULL;
    m_cameraListCurr  = 0;
    m_lastCamPos      = 0;
}

void CCameraManager::AddCameraToList(CCamera* _pCam, int _cameraID)
{
    if (_pCam == NULL)
    {
        return;
    }

    int id = _cameraID;
    if (id == -1)
    {
        id = m_currCameraID++;
    }
    _pCam->SetID(id);

    if (m_cameraListCurr == m_cameraListSize)
    {
        m_cameraListSize *= 2;
        m_cameras = (CCamera**)MemoryManager::ReAlloc(m_cameras, (size_t)m_cameraListSize * sizeof(CCamera*));
    }
    m_cameras[m_cameraListCurr++] = _pCam;
}

int CCameraManager::FindCameraInList(int _id)
{
    if (_id == -1)
    {
        return -1;
    }

    if ((m_lastCamPos < m_cameraListCurr) &&
        (m_cameras[m_lastCamPos] != NULL) &&
        (m_cameras[m_lastCamPos]->GetID() == _id))
    {
        return m_lastCamPos;
    }

    for (int i = 0; i < m_cameraListCurr; ++i)
    {
        CCamera* pCam = m_cameras[i];
        if (pCam != NULL)
        {
            int camID = pCam->GetID();
            if (camID == _id)
            {
                m_lastCamPos = i;
                return i;
            }
            if (camID > _id)
            {
                return -1;
            }
        }
    }

    return -1;
}

void CCameraManager::BuildRoomCameraList()
{
    int defIdx = FindCameraInList(g_DefaultCameraID);
    if ((defIdx >= 0) && (defIdx < m_cameraListCurr))
    {
        m_roomcameras[0] = m_cameras[defIdx];
    }
    else
    {
        m_roomcameras[0] = NULL;
    }

    for (int i = 0; i < 8; ++i)
    {
        int camID = (Run_Room != NULL && Run_Room->r_view[i] != NULL) ? Run_Room->r_view[i]->cameraID : -1;
        int idx   = FindCameraInList(camID);
        if ((idx >= 0) && (idx < m_cameraListCurr))
        {
            m_roomcameras[i + 1] = m_cameras[idx];
        }
        else
        {
            m_roomcameras[i + 1] = NULL;
        }
    }
}

CCamera* CCameraManager::CreateCamera()
{
    CCamera* pCam = (CCamera*)MemoryManager::Alloc(sizeof(CCamera), "Files/Graphics/Graphics_Support.cpp", 2095, true);
    if (pCam != NULL)
    {
        new (pCam) CCamera();
        AddCameraToList(pCam, -1);
    }
    return pCam;
}

CCamera* CCameraManager::CreateCameraFromView(YYRoomView* _pView)
{
    if (_pView == NULL)
    {
        return NULL;
    }

    CCamera* pCam = CreateCamera();
    pCam->SetViewX((float)_pView->xview);
    pCam->SetViewY((float)_pView->yview);
    pCam->SetViewWidth((float)_pView->wview);
    pCam->SetViewHeight((float)_pView->hview);
    pCam->SetViewSpeedX((float)_pView->hspeed);
    pCam->SetViewSpeedY((float)_pView->vspeed);
    pCam->SetViewBorderX((float)_pView->hborder);
    pCam->SetViewBorderY((float)_pView->vborder);
    pCam->SetViewAngle(0.0f);
    pCam->SetTargetInstance(_pView->index);
    pCam->Build2DView((float)_pView->xview + ((float)_pView->wview * 0.5f),
                      (float)_pView->yview + ((float)_pView->hview * 0.5f));
    return pCam;
}

CCamera* CCameraManager::CloneCamera(int _id)
{
    CCamera* pSrc = GetCamera(_id);
    if (pSrc == NULL)
    {
        return NULL;
    }

    CCamera* pDst = CreateCamera();
    pDst->SetViewX(pSrc->GetViewX());
    pDst->SetViewY(pSrc->GetViewY());
    pDst->SetViewWidth(pSrc->GetViewWidth());
    pDst->SetViewHeight(pSrc->GetViewHeight());
    pDst->SetViewSpeedX(pSrc->GetViewSpeedX());
    pDst->SetViewSpeedY(pSrc->GetViewSpeedY());
    pDst->SetViewBorderX(pSrc->GetViewBorderX());
    pDst->SetViewBorderY(pSrc->GetViewBorderY());
    pDst->SetViewAngle(pSrc->GetViewAngle());
    pDst->SetTargetInstance(pSrc->GetTargetInstance());
    pDst->SetBeginScript(pSrc->GetBeginScript());
    pDst->SetEndScript(pSrc->GetEndScript());
    pDst->SetUpdateScript(pSrc->GetUpdateScript());

    yyMatrix viewMat = pSrc->GetViewMat();
    yyMatrix projMat = pSrc->GetProjMat();
    pDst->SetViewMat(viewMat);
    pDst->SetProjMat(projMat);

    return pDst;
}

void CCameraManager::DestroyCamera(int _id)
{
    int idx = FindCameraInList(_id);
    if (idx != -1)
    {
        CCamera* pCam = m_cameras[idx];
        if (pCam == m_activeCamera)
        {
            m_activeCamera = NULL;
        }
        MemoryManager::Free(pCam);
        --m_cameraListCurr;
        for (int i = idx; i < m_cameraListCurr; ++i)
        {
            m_cameras[i] = m_cameras[i + 1];
        }
        BuildRoomCameraList();
    }
}

CCamera* CCameraManager::GetCamera(int _id)
{
    for (int i = 0; i < 9; ++i)
    {
        CCamera* pCam = m_roomcameras[i];
        if ((pCam != NULL) && (pCam->GetID() == _id))
        {
            return pCam;
        }
    }

    int idx = FindCameraInList(_id);
    if (idx != -1)
    {
        return m_cameras[idx];
    }
    return NULL;
}

void CCameraManager::SetActiveCamera(int _id)
{
    m_activeCamera = GetCamera(_id);
}

CCamera* CCameraManager::GetActiveCamera()
{
    return m_activeCamera;
}

void CCameraManager::StartRoom()
{
    if (m_pScriptInstance == NULL)
    {
        m_pScriptInstance = new CInstance(0.0f, 0.0f, 0, -1, false);
    }
    BuildRoomCameraList();
}

void CCameraManager::EndRoom()
{
    if (m_pScriptInstance != NULL)
    {
        delete m_pScriptInstance;
        m_pScriptInstance = NULL;
    }
}

void CCameraManager::Serialize(IBuffer* _buffer)
{
    _buffer->Write((int32)m_cameraListCurr);
    for (int i = 0; i < m_cameraListCurr; ++i)
    {
        CCamera* pCam = m_cameras[i];
        if (pCam != NULL)
        {
            _buffer->Write(true);
            pCam->Serialize(_buffer);
        }
        else
        {
            _buffer->Write(false);
        }
    }
}

bool CCameraManager::DeSerialize(IBuffer* _buffer)
{
    int count = m_cameraListCurr;
    for (int i = 0; i < count; ++i)
    {
        DestroyCamera(m_cameras[0]->GetID());
    }

    int numCams = _buffer->ReadS32();
    for (int i = 0; i < numCams; ++i)
    {
        if (_buffer->ReadBool())
        {
            CCamera* pCam = (CCamera*)MemoryManager::Alloc(sizeof(CCamera), "Files/Graphics/Graphics_Support.cpp", 2081, true);
            if (pCam != NULL)
            {
                new (pCam) CCamera();
            }
            pCam->DeSerialize(_buffer);
            AddCameraToList(pCam, pCam->GetID());
        }
    }

    return true;
}

// ============================================================================
// GML camera_* and view_* runtime functions (Graphics_Support.cpp:1158-1880)
// ============================================================================

void F_CameraCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show("camera_create() - doesn't take any arguments", false);
        return;
    }

    CCamera* pCam = g_CM.CreateCamera();
    Result.val = (double)pCam->GetID();
}

void F_CameraCreateView(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc < 4)
    {
        Error_Show("camera_create_view() - must have at least 4 arguments", false);
        return;
    }

    CCamera* pCam = g_CM.CreateCamera();
    Result.val = (double)pCam->GetID();
    if (pCam != NULL)
    {
        pCam->SetViewX(YYGetFloat(arg, 0));
        pCam->SetViewY(YYGetFloat(arg, 1));
        pCam->SetViewWidth(YYGetFloat(arg, 2));
        pCam->SetViewHeight(YYGetFloat(arg, 3));

        float angle   = (argc >= 5)  ? YYGetFloat(arg, 4) : 0.0f;
        int   target  = (argc >= 6)  ? YYGetInt32(arg, 5) : -1;
        float speedX  = (argc >= 7)  ? YYGetFloat(arg, 6) : -1.0f;
        float speedY  = (argc >= 8)  ? YYGetFloat(arg, 7) : -1.0f;
        float borderX = (argc >= 9)  ? YYGetFloat(arg, 8) : 0.0f;
        float borderY = (argc >= 10) ? YYGetFloat(arg, 9) : 0.0f;

        pCam->SetViewAngle(angle);
        pCam->SetTargetInstance(target);
        pCam->SetViewSpeedX(speedX);
        pCam->SetViewSpeedY(speedY);
        pCam->SetViewBorderX(borderX);
        pCam->SetViewBorderY(borderY);

        float cx = pCam->GetViewX() + (pCam->GetViewWidth() * 0.5f);
        float cy = pCam->GetViewY() + (pCam->GetViewHeight() * 0.5f);
        if (pCam->IsOrthoProj())
        {
            pCam->Build2DView(cx, cy);
        }
        else
        {
            pCam->Build3DView(cx, cy);
        }
    }
}

void F_CameraDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_destroy() - wrong number of arguments", false);
        return;
    }

    int camID = YYGetInt32(arg, 0);
    CCamera* pCam = g_CM.GetCamera(camID);
    if (pCam != NULL)
    {
        if (g_CM.GetActiveCamera() == pCam)
        {
            g_CM.SetActiveCamera(-1);
        }
        g_CM.DestroyCamera(pCam->GetID());
    }
}

void F_CameraApply(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_apply() - wrong number of arguments", false);
        return;
    }

    int camID = YYGetInt32(arg, 0);
    CCamera* pCam = g_CM.GetCamera(camID);
    if (pCam != NULL)
    {
        pCam->ApplyMatrices();
    }
}

void F_CameraGetActive(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    CCamera* pCam = g_CM.GetActiveCamera();
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetID();
    }
}

void F_CameraGetDefault(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (g_CM.GetCamera(g_DefaultCameraID) != NULL)
    {
        Result.val = (double)g_DefaultCameraID;
    }
}

void F_CameraSetDefault(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int camID = YYGetInt32(arg, 0);
    if (g_CM.GetCamera(camID) != NULL)
    {
        g_DefaultCameraID = camID;
    }
}

void F_CameraSetViewMat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("camera_set_view_mat() - wrong number of arguments", false);
        return;
    }

    int camID = YYGetInt32(arg, 0);
    CCamera* pCam = g_CM.GetCamera(camID);
    if (pCam != NULL)
    {
        if (arg[1].pRefArray != NULL)
        {
            if (arg[1].pRefArray->pArray->length == 16)
            {
                yyMatrix mat;
                for (int i = 0; i < 16; ++i)
                {
                    mat.m[i] = YYGetFloat(arg[1].pRefArray->pArray->arr, i);
                }
                pCam->SetViewMat(mat);
            }
            else
            {
                Error_Show_Action("camera_set_view_mat() - must be 16 entries in array", false);
            }
        }
        else
        {
            Error_Show_Action("camera_set_view_mat() - array invalid (has it been created properly?)", false);
        }
    }
}

void F_CameraSetProjMat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("camera_set_proj_mat() - wrong number of arguments", false);
        return;
    }

    int camID = YYGetInt32(arg, 0);
    CCamera* pCam = g_CM.GetCamera(camID);
    if (pCam != NULL)
    {
        if (arg[1].pRefArray != NULL)
        {
            if (arg[1].pRefArray->pArray->length == 16)
            {
                yyMatrix mat;
                for (int i = 0; i < 16; ++i)
                {
                    mat.m[i] = YYGetFloat(arg[1].pRefArray->pArray->arr, i);
                }
                pCam->SetProjMat(mat);
            }
            else
            {
                // Preserves exact original GMS 1.4.9999 diagnostic string
                Error_Show_Action("camera_set_view_mat() - must be 16 entries in array", false);
            }
        }
        else
        {
            // Preserves exact original GMS 1.4.9999 diagnostic string
            Error_Show_Action("camera_set_view_mat() - array invalid (has it been created properly?)", false);
        }
    }
}

void F_CameraSetViewTarget(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("camera_set_view_target() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        pCam->SetTargetInstance(YYGetInt32(arg, 1));
    }
}

void F_CameraSetUpdateScript(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("camera_set_update_script() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        pCam->SetUpdateScript(YYGetInt32(arg, 1));
    }
}

void F_CameraSetBeginScript(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("camera_set_begin_script() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        pCam->SetBeginScript(YYGetInt32(arg, 1));
    }
}

void F_CameraSetEndScript(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("camera_set_end_script() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        pCam->SetEndScript(YYGetInt32(arg, 1));
    }
}

void F_CameraSetView(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 11)
    {
        Error_Show("camera_set_view() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        pCam->SetViewX(YYGetFloat(arg, 1));
        pCam->SetViewY(YYGetFloat(arg, 2));
        pCam->SetViewWidth(YYGetFloat(arg, 3));
        pCam->SetViewHeight(YYGetFloat(arg, 4));
        pCam->SetViewSpeedX(YYGetFloat(arg, 5));
        pCam->SetViewSpeedY(YYGetFloat(arg, 6));
        pCam->SetViewBorderX(YYGetFloat(arg, 7));
        pCam->SetViewBorderY(YYGetFloat(arg, 8));
        pCam->SetViewAngle(YYGetFloat(arg, 9));
        pCam->SetTargetInstance(YYGetInt32(arg, 10));
        pCam->SetViewDirty();
    }
}

void F_CameraSetViewPos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 3)
    {
        Error_Show("camera_set_view_pos() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        pCam->SetViewX(YYGetFloat(arg, 1));
        pCam->SetViewY(YYGetFloat(arg, 2));
        pCam->SetViewDirty();
    }
}

void F_CameraSetViewSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 3)
    {
        Error_Show("camera_set_view_size() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        pCam->SetViewWidth(YYGetFloat(arg, 1));
        pCam->SetViewHeight(YYGetFloat(arg, 2));
        pCam->SetViewDirty();
    }
}

void F_CameraSetViewSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 3)
    {
        Error_Show("camera_set_view_speed() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        pCam->SetViewSpeedX(YYGetFloat(arg, 1));
        pCam->SetViewSpeedY(YYGetFloat(arg, 2));
    }
}

void F_CameraSetViewBorder(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 3)
    {
        Error_Show("camera_set_view_border() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        pCam->SetViewBorderX(YYGetFloat(arg, 1));
        pCam->SetViewBorderY(YYGetFloat(arg, 2));
    }
}

void F_CameraSetViewAngle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("camera_set_view_angle() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        pCam->SetViewAngle(YYGetFloat(arg, 1));
        pCam->SetViewDirty();
    }
}

void F_CameraGetViewMat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_mat() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        yyMatrix mat = pCam->GetViewMat();
        Result.kind = VALUE_ARRAY;
        Result.pRefArray = ARRAY_RefAlloc(&Result);
        Result.pRefArray->length = 1;
        Result.pRefArray->pArray = (DynamicArrayOfRValue*)MemoryManager::Alloc(sizeof(DynamicArrayOfRValue), "Files/Graphics/Graphics_Support.cpp", 1600, true);
        Result.pRefArray->pArray->arr = (RValue*)MemoryManager::Alloc(16 * sizeof(RValue), "Files/Graphics/Graphics_Support.cpp", 1601, true);
        Result.pRefArray->pArray->length = 16;
        for (int i = 0; i < 16; ++i)
        {
            Result.pRefArray->pArray->arr[i].kind = VALUE_REAL;
            Result.pRefArray->pArray->arr[i].val  = (double)mat.m[i];
        }
    }
}

void F_CameraGetProjMat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_proj_mat() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        yyMatrix mat = pCam->GetProjMat();
        Result.kind = VALUE_ARRAY;
        Result.pRefArray = ARRAY_RefAlloc(&Result);
        Result.pRefArray->length = 1;
        Result.pRefArray->pArray = (DynamicArrayOfRValue*)MemoryManager::Alloc(sizeof(DynamicArrayOfRValue), "Files/Graphics/Graphics_Support.cpp", 1631, true);
        Result.pRefArray->pArray->arr = (RValue*)MemoryManager::Alloc(16 * sizeof(RValue), "Files/Graphics/Graphics_Support.cpp", 1632, true);
        Result.pRefArray->pArray->length = 16;
        for (int i = 0; i < 16; ++i)
        {
            Result.pRefArray->pArray->arr[i].kind = VALUE_REAL;
            Result.pRefArray->pArray->arr[i].val  = (double)mat.m[i];
        }
    }
}

void F_CameraGetViewTarget(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_target() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetTargetInstance();
    }
}

void F_CameraGetUpdateScript(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_update_script() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetUpdateScript();
    }
}

void F_CameraGetBeginScript(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_begin_script() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetBeginScript();
    }
}

void F_CameraGetEndScript(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_end_script() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetEndScript();
    }
}

void F_CameraGetViewX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_x() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetViewX();
    }
}

void F_CameraGetViewY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_y() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetViewY();
    }
}

void F_CameraGetViewWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_width() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetViewWidth();
    }
}

void F_CameraGetViewHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_height() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetViewHeight();
    }
}

void F_CameraGetViewSpeedX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_speed_x() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetViewSpeedX();
    }
}

void F_CameraGetViewSpeedY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_speed_y() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetViewSpeedY();
    }
}

void F_CameraGetViewBorderX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_border_x() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetViewBorderX();
    }
}

void F_CameraGetViewBorderY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_border_y() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetViewBorderY();
    }
}

void F_CameraGetViewAngle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("camera_get_view_angle() - wrong number of arguments", false);
        return;
    }

    CCamera* pCam = g_CM.GetCamera(YYGetInt32(arg, 0));
    if (pCam != NULL)
    {
        Result.val = (double)pCam->GetViewAngle();
    }
}

void F_ViewGetVisible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    GV_ViewVisible(selfinst, ind, &Result);
}

void F_ViewGetXport(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    GV_ViewXport(selfinst, ind, &Result);
}

void F_ViewGetYport(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    GV_ViewYport(selfinst, ind, &Result);
}

void F_ViewGetWport(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    GV_ViewWport(selfinst, ind, &Result);
}

void F_ViewGetHport(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    GV_ViewHport(selfinst, ind, &Result);
}

void F_ViewGetSurfaceId(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    GV_ViewSurfaceID(selfinst, ind, &Result);
}

void F_ViewGetCamera(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    GV_ViewCamera(selfinst, ind, &Result);
}

void F_ViewSetVisible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    RValue val;
    val.kind = VALUE_REAL;
    val.val  = YYGetReal(arg, 1);
    int ind  = YYGetInt32(arg, 0);
    SV_ViewVisible(selfinst, ind, &val);
}

void F_ViewSetXport(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    RValue val;
    val.kind = VALUE_REAL;
    val.val  = YYGetReal(arg, 1);
    int ind  = YYGetInt32(arg, 0);
    SV_ViewXport(selfinst, ind, &val);
}

void F_ViewSetYport(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    RValue val;
    val.kind = VALUE_REAL;
    val.val  = YYGetReal(arg, 1);
    int ind  = YYGetInt32(arg, 0);
    SV_ViewYport(selfinst, ind, &val);
}

void F_ViewSetWport(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    RValue val;
    val.kind = VALUE_REAL;
    val.val  = YYGetReal(arg, 1);
    int ind  = YYGetInt32(arg, 0);
    SV_ViewWport(selfinst, ind, &val);
}

void F_ViewSetHport(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    RValue val;
    val.kind = VALUE_REAL;
    val.val  = YYGetReal(arg, 1);
    int ind  = YYGetInt32(arg, 0);
    SV_ViewHport(selfinst, ind, &val);
}

void F_ViewSetSurfaceId(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    RValue val;
    val.kind = VALUE_REAL;
    val.val  = YYGetReal(arg, 1);
    int ind  = YYGetInt32(arg, 0);
    SV_ViewSurfaceID(selfinst, ind, &val);
}

void F_ViewSetCamera(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    RValue val;
    val.kind = VALUE_REAL;
    val.val  = YYGetReal(arg, 1);
    int ind  = YYGetInt32(arg, 0);
    SV_ViewCamera(selfinst, ind, &val);
}

void CCameraManager::SetupGMLFunctions()
{
    Function_Add("camera_create",           F_CameraCreate,          0, true);
    Function_Add("camera_create_view",      F_CameraCreateView,      4, true);
    Function_Add("camera_destroy",          F_CameraDestroy,         1, true);
    Function_Add("camera_apply",            F_CameraApply,           1, true);
    Function_Add("camera_get_active",       F_CameraGetActive,       0, true);
    Function_Add("camera_get_default",      F_CameraGetDefault,      0, true);
    Function_Add("camera_set_default",      F_CameraSetDefault,      1, true);
    Function_Add("camera_set_view_mat",     F_CameraSetViewMat,      2, true);
    Function_Add("camera_set_proj_mat",     F_CameraSetProjMat,      2, true);
    Function_Add("camera_set_update_script",F_CameraSetUpdateScript, 2, true);
    Function_Add("camera_set_begin_script", F_CameraSetBeginScript,  2, true);
    Function_Add("camera_set_end_script",   F_CameraSetEndScript,    2, true);
    Function_Add("camera_set_view_pos",     F_CameraSetViewPos,      3, true);
    Function_Add("camera_set_view_size",    F_CameraSetViewSize,     3, true);
    Function_Add("camera_set_view_speed",   F_CameraSetViewSpeed,    3, true);
    Function_Add("camera_set_view_border",  F_CameraSetViewBorder,   3, true);
    Function_Add("camera_set_view_angle",   F_CameraSetViewAngle,    2, true);
    Function_Add("camera_set_view_target",  F_CameraSetViewTarget,   2, true);
    Function_Add("camera_get_view_mat",     F_CameraGetViewMat,      1, true);
    Function_Add("camera_get_proj_mat",     F_CameraGetProjMat,      1, true);
    Function_Add("camera_get_update_script",F_CameraGetUpdateScript, 1, true);
    Function_Add("camera_get_begin_script", F_CameraGetBeginScript,  1, true);
    Function_Add("camera_get_end_script",   F_CameraGetEndScript,    1, true);
    Function_Add("camera_get_view_x",       F_CameraGetViewX,        1, true);
    Function_Add("camera_get_view_y",       F_CameraGetViewY,        1, true);
    Function_Add("camera_get_view_width",   F_CameraGetViewWidth,    1, true);
    Function_Add("camera_get_view_height",  F_CameraGetViewHeight,   1, true);
    Function_Add("camera_get_view_speed_x", F_CameraGetViewSpeedX,   1, true);
    Function_Add("camera_get_view_speed_y", F_CameraGetViewSpeedY,   1, true);
    Function_Add("camera_get_view_border_x",F_CameraGetViewBorderX,  1, true);
    Function_Add("camera_get_view_border_y",F_CameraGetViewBorderY,  1, true);
    Function_Add("camera_get_view_angle",   F_CameraGetViewAngle,    1, true);
    Function_Add("camera_get_view_target",  F_CameraGetViewTarget,   1, true);
    Function_Add("view_get_camera",         F_ViewGetCamera,         1, true);
    Function_Add("view_get_visible",        F_ViewGetVisible,        1, true);
    Function_Add("view_get_xport",          F_ViewGetXport,          1, true);
    Function_Add("view_get_yport",          F_ViewGetYport,          1, true);
    Function_Add("view_get_wport",          F_ViewGetWport,          1, true);
    Function_Add("view_get_hport",          F_ViewGetHport,          1, true);
    Function_Add("view_get_surface_id",     F_ViewGetSurfaceId,      1, true);
    Function_Add("view_set_camera",         F_ViewSetCamera,         2, true);
    Function_Add("view_set_visible",        F_ViewSetVisible,        2, true);
    Function_Add("view_set_xport",          F_ViewSetXport,          2, true);
    Function_Add("view_set_yport",          F_ViewSetYport,          2, true);
    Function_Add("view_set_wport",          F_ViewSetWport,          2, true);
    Function_Add("view_set_hport",          F_ViewSetHport,          2, true);
    Function_Add("view_set_surface_id",     F_ViewSetSurfaceId,      2, true);
}
