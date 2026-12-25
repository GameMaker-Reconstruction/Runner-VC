// ============================================================================
// Files/Animation/SkeletonAnimation_Class.cpp
// Implements the Spine skeletal animation runtime bridge:
//   - Spine C atlas texture & file callbacks (_spAtlasPage_createTexture,
//     _spAtlasPage_disposeTexture, _spUtil_readFile) and event callback
//   - CSkeletonSprite loading (embedded WAD buffer & external JSON/atlas files),
//     XOR/LCG buffer decoding, skeleton / region / mesh / collision rendering,
//     and animation / skin / slot metadata inspection
//   - CSkeletonInstance playback, animation mixing, skin/attachment overrides,
//     dynamic sprite-to-attachment creation & cloning, bone data/state DS-map
//     accessors, and bounding-box / skeleton / sprite / geometric collisions
// ============================================================================

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Event/Event_Main.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/IO/LoadSave.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Room/Room_Class.h"
#include "Files/Run/Run_Global.h"
#include "Files/Runner/YYFile.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Animation/SkeletonAnimation_Class.h"


#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Graphics_API/PNG_main.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Graphics/Graphics_Draw.h"
#include "Files/Support/Support_Data_Structures.h"


extern int g_Generic_EventData;

// Internal spine-c mix entry structs (spine-c/src/spine/AnimationStateData.c)
struct _ToEntry
{
    /* +0x0000 */ spAnimation*     animation;
    /* +0x0004 */ float            duration;
    /* +0x0008 */ struct _ToEntry* next;
};
YY_LAYOUT_ASSERT(sizeof(_ToEntry) == 12, "_ToEntry size mismatch");

struct _FromEntry
{
    /* +0x0000 */ spAnimation*       animation;
    /* +0x0004 */ struct _ToEntry*   toEntries;
    /* +0x0008 */ struct _FromEntry* next;
};
YY_LAYOUT_ASSERT(sizeof(_FromEntry) == 12, "_FromEntry size mismatch");

// ============================================================================
// Global & file-scope state (SkeletonAnimation_Class.cpp:36-117)
// ============================================================================

CInstance*    CSkeletonSprite::ms_drawInstance = NULL;
bool          g_bFreeingSpineSprite            = false;

static char*  gs_pTextureData  = NULL;
static uint32 gs_textureSize   = 0;
static uint32 gs_textureWidth  = 0;
static uint32 gs_textureHeight = 0;

// ============================================================================
// Spine callbacks (SkeletonAnimation_Class.cpp:53-140)
// ============================================================================

void _spAnimationCallback(spAnimationState* state, int trackIndex, spEventType type, spEvent* event, int loopCount)
{
    CSkeletonInstance* pInst = (CSkeletonInstance*)state->rendererObject;
    pInst->EventCallback(trackIndex, type, event, loopCount);
}

void CSkeletonInstance::EventCallback(int trackIndex, spEventType type, spEvent* event, int loopCount)
{
    (void)loopCount;

    if (type != SP_ANIMATION_EVENT || event == NULL || event->data == NULL || CSkeletonSprite::ms_drawInstance == NULL)
    {
        return;
    }

    const char* pEventName = (event->data->name != NULL) ? event->data->name : "";
    const char* pEventStr  = (event->stringValue != NULL) ? event->stringValue : event->data->stringValue;
    if (pEventStr == NULL)
    {
        pEventStr = "";
    }

    g_Generic_EventData = CreateDsMap(
        5,
        "name",    0.0,                        pEventName,
        "track",   (double)trackIndex,         (const char*)NULL,
        "integer", (double)event->intValue,    (const char*)NULL,
        "float",   (double)event->floatValue,  (const char*)NULL,
        "string",  0.0,                        pEventStr);

    Perform_Event(CSkeletonSprite::ms_drawInstance, CSkeletonSprite::ms_drawInstance, 7, 59);

    if (g_Generic_EventData >= 0)
    {
        DS_AutoMutex lock;
        CDS_Map* pMap = themaps.arr[g_Generic_EventData];
        if (pMap != NULL)
        {
            delete pMap;
        }
        themaps.arr[g_Generic_EventData] = NULL;
    }
    g_Generic_EventData = -1;
}

extern "C" void _spAtlasPage_createTexture(spAtlasPage* self, const char* path)
{
    if (gs_pTextureData != NULL)
    {
        int width  = 0;
        int height = 0;
        unsigned char* pPixels = ReadPNGFile(gs_pTextureData, (int)gs_textureSize, &width, &height, false);
        if (pPixels != NULL)
        {
            self->width          = (int)gs_textureWidth;
            self->height         = (int)gs_textureHeight;
            int texId            = GR_Texture_Create_And_Fill(width, height, pPixels, (uint32)(4 * width * height));
            self->rendererObject = (void*)(intptr_t)texId;
            FreePNGFile();
        }
        return;
    }

    int   fileSize  = 0;
    char* pFileData = NULL;
    if (LoadSave::SaveFileExists(path))
    {
        pFileData = LoadSave::ReadSaveFile(path, &fileSize);
    }
    else if (LoadSave::BundleFileExists(path))
    {
        pFileData = LoadSave::ReadBundleFile(path, &fileSize);
    }

    if (pFileData != NULL)
    {
        int width  = 0;
        int height = 0;
        unsigned char* pPixels = ReadPNGFile(pFileData, fileSize, &width, &height, false);
        if (pPixels != NULL)
        {
            self->width          = width;
            self->height         = height;
            int texId            = GR_Texture_Create_And_Fill(width, height, pPixels, (uint32)(4 * width * height));
            self->rendererObject = (void*)(intptr_t)texId;
            FreePNGFile();
        }
    }

    MemoryManager::Free(pFileData);
}

extern "C" void _spAtlasPage_disposeTexture(spAtlasPage* self)
{
    if (self->rendererObject != NULL && g_bFreeingSpineSprite)
    {
        GR_Texture_Free((int)(intptr_t)self->rendererObject);
    }
}

extern "C" char* _spUtil_readFile(const char* path, int* length)
{
    return _readFile(path, length);
}

// ============================================================================
// CSkeletonSprite lifecycle & loading
// ============================================================================

CSkeletonSprite::CSkeletonSprite(
    char*  _pData,
    uint32 _jsonSize,
    uint32 _atlasSize,
    uint32 _textureSize,
    uint32 _atlasWidth,
    uint32 _atlasHeight)
{
    m_skeletonJson = NULL;
    m_skeletonData = NULL;
    m_atlas        = NULL;

    gs_pTextureData  = _pData + _jsonSize + _atlasSize;
    gs_textureSize   = _textureSize;
    gs_textureWidth  = _atlasWidth;
    gs_textureHeight = _atlasHeight;

    SimpleDecode((Byte*)_pData, (int)_jsonSize);
    SimpleDecode((Byte*)(_pData + _jsonSize), (int)_atlasSize);

    m_atlas        = spAtlas_create(_pData + _jsonSize, (int)_atlasSize, "", NULL);
    m_skeletonJson = spSkeletonJson_create(m_atlas);
    m_skeletonData = spSkeletonJson_readSkeletonData(m_skeletonJson, _pData);
}

void CSkeletonSprite::SimpleDecode(Byte* _pData, int _length)
{
    int key = 42;
    for (int i = 0; i < _length; ++i)
    {
        _pData[i] = (Byte)(_pData[i] - key);
        key *= (key + 1);
    }
}

CSkeletonSprite::CSkeletonSprite(char* _jsonPath)
{
    m_skeletonJson = NULL;
    m_skeletonData = NULL;
    m_atlas        = NULL;

    int   len   = (int)strlen(_jsonPath);
    int   end   = len;
    char* fname = NULL;
    char* ext   = NULL;
    char* path  = NULL;

    for (int i = len; i >= 0; --i)
    {
        if (ext == NULL && _jsonPath[i] == '.')
        {
            int extLen = end - i;
            ext = (char*)malloc((size_t)extLen);
            strncpy(ext, _jsonPath + i + 1, (size_t)(extLen - 1));
            ext[extLen - 1] = '\0';
            end = i;
        }
        if (_jsonPath[i] == '/' || _jsonPath[i] == '\\')
        {
            int nameLen = end - i;
            fname = (char*)malloc((size_t)nameLen);
            strncpy(fname, _jsonPath + i + 1, (size_t)nameLen);
            fname[nameLen - 1] = '\0';

            path = (char*)malloc((size_t)(i + 2));
            strncpy(path, _jsonPath, (size_t)(i + 1));
            path[i + 1] = '\0';
            break;
        }
    }

    gs_pTextureData = NULL;
    LoadFromFile(fname, path);
    free(fname);
    free(ext);
    free(path);
}

bool CSkeletonSprite::LoadFromFile(char* _fname, char* _path)
{
    char* pFullPath = (char*)malloc(strlen(_path) + strlen(_fname) + 7);
    sprintf(pFullPath, "%s%s.atlas", _path, _fname);

    int   atlasSize  = 0;
    int   jsonSize   = 0;
    char* pAtlasData = NULL;
    char* pJsonData  = NULL;

    if (LoadSave::SaveFileExists(pFullPath))
    {
        pAtlasData = LoadSave::ReadSaveFile(pFullPath, &atlasSize);
    }
    else if (LoadSave::BundleFileExists(pFullPath))
    {
        pAtlasData = LoadSave::ReadBundleFile(pFullPath, &atlasSize);
    }

    sprintf(pFullPath, "%s%s.json", _path, _fname);
    if (LoadSave::SaveFileExists(pFullPath))
    {
        pJsonData = LoadSave::ReadSaveFile(pFullPath, &jsonSize);
    }
    else if (LoadSave::BundleFileExists(pFullPath))
    {
        pJsonData = LoadSave::ReadBundleFile(pFullPath, &jsonSize);
    }

    bool ok = false;
    if (pAtlasData != NULL && pJsonData != NULL)
    {
        m_atlas = spAtlas_create(pAtlasData, atlasSize, "", NULL);
        dbg_csol.Output("First region name: %s, x: %d, y: %d\n", m_atlas->regions->name, m_atlas->regions->x, m_atlas->regions->y);
        dbg_csol.Output("First page name: %s, size: %d, %d\n", m_atlas->pages->name, m_atlas->pages->width, m_atlas->pages->height);

        m_skeletonJson = spSkeletonJson_create(m_atlas);
        m_skeletonData = spSkeletonJson_readSkeletonData(m_skeletonJson, pJsonData);
        if (m_skeletonData != NULL)
        {
            dbg_csol.Output("Default skin name: %s\n", m_skeletonData->defaultSkin->name);
            ok = true;
        }
        else
        {
            dbg_csol.Output("Error: %s\n", m_skeletonJson->error);
            ok = false;
        }
    }

    MemoryManager::Free(pAtlasData);
    MemoryManager::Free(pJsonData);
    free(pFullPath);
    return ok;
}

CSkeletonSprite::~CSkeletonSprite()
{
    if (m_skeletonData != NULL)
    {
        spSkeletonData_dispose(m_skeletonData);
    }
    if (m_skeletonJson != NULL)
    {
        spSkeletonJson_dispose(m_skeletonJson);
    }
    g_bFreeingSpineSprite = true;
    if (m_atlas != NULL)
    {
        spAtlas_dispose(m_atlas);
    }
    g_bFreeingSpineSprite = false;
}

bool CSkeletonSprite::HasData()
{
    return (m_skeletonJson != NULL && m_skeletonData != NULL && m_atlas != NULL);
}

// ============================================================================
// CSkeletonSprite drawing & metadata queries
// ============================================================================

void CSkeletonSprite::Draw(int ind, float x, float y, float xscale, float yscale, float angle, TColor color, float alpha)
{
    if (ms_drawInstance != NULL && ms_drawInstance->SkeletonAnimation() != NULL)
    {
        spBone_setYDown(1);
        CSkeletonInstance* pInst = ms_drawInstance->SkeletonAnimation();
        if (pInst->m_skeleton != NULL)
        {
            pInst->SetAnimationTransform(ind, x, y, xscale, yscale, angle, ms_drawInstance);
            DrawSkeleton(pInst->m_skeleton, color, alpha);
            if (pInst->m_drawCollisionData)
            {
                DrawCollisionBounds(pInst->m_skeletonBounds);
            }
        }
    }
    else
    {
        Draw(NULL, NULL, ind, x, y, xscale, yscale, angle, color, alpha, NULL);
    }
}

void CSkeletonSprite::Draw(
    String     _animation,
    String     _skin,
    int        frame,
    float      x,
    float      y,
    float      xs,
    float      ys,
    float      angle,
    TColor     col,
    float      alpha,
    CInstance* selfinst)
{
    spBone_setYDown(1);

    CSkeletonInstance* pInst = NULL;
    bool owned = false;
    if (selfinst != NULL && selfinst->SkeletonAnimation() != NULL)
    {
        pInst = selfinst->SkeletonAnimation();
    }
    else
    {
        pInst = new CSkeletonInstance(this);
        owned = true;
    }

    if (_animation == NULL || strcmp(pInst->GetAnimation(0), _animation) != 0)
    {
        pInst->SelectAnimation(_animation);
    }

    if (_skin == NULL || strcmp(pInst->GetSkin(), _skin) != 0)
    {
        pInst->SelectSkin(_skin);
    }

    pInst->SetAnimationTransform(frame, x, y, xs, ys, angle, NULL);
    if (pInst->m_skeleton != NULL)
    {
        DrawSkeleton(pInst->m_skeleton, col, alpha);
    }

    if (owned && pInst != NULL)
    {
        delete pInst;
    }
}

void CSkeletonSprite::DrawTime(
    String _animation,
    String _skin,
    float  time,
    float  x,
    float  y,
    float  xs,
    float  ys,
    float  angle,
    TColor col,
    float  alpha)
{
    spBone_setYDown(1);

    CSkeletonInstance* pInst = new CSkeletonInstance(this);
    pInst->SelectAnimation(_animation);
    pInst->SelectSkin(_skin);
    pInst->SetAnimationTransformTime(time, x, y, xs, ys, angle);
    DrawSkeleton(pInst->m_skeleton, col, alpha);
    delete pInst;
}

void CSkeletonSprite::DrawFrame(
    CSkeletonInstance* _skelinst,
    String             _animation,
    String             _skin,
    float              frame,
    float              x,
    float              y,
    float              xs,
    float              ys,
    float              angle,
    TColor             col,
    float              alpha)
{
    spBone_setYDown(1);

    CSkeletonInstance* pCopy = new CSkeletonInstance(_skelinst);
    pCopy->SelectAnimation(_animation);
    pCopy->SelectSkin(_skin);
    pCopy->SetAnimationTransform((int)frame, x, y, xs, ys, angle, NULL);

    spSkeleton* pSrcSkel = _skelinst->m_skeleton;
    for (int i = 0; i < pSrcSkel->slotsCount; ++i)
    {
        spSlot* pSlot = pSrcSkel->slots[i];
        if (pSlot != NULL)
        {
            const char* pSlotName = pSrcSkel->data->slots[i]->name;
            const char* pAttName  = (pSlot->attachment != NULL) ? pSlot->attachment->name : NULL;
            pCopy->SetAttachment(pSlotName, pAttName, true);
        }
    }

    DrawSkeleton(pCopy->m_skeleton, col, alpha);
    delete pCopy;
}

void CSkeletonSprite::DrawCollision(
    String _animation,
    int    ind,
    float  x,
    float  y,
    float  xscale,
    float  yscale,
    float  angle,
    TColor color)
{
    (void)color;

    spBone_setYDown(1);
    CSkeletonInstance* pInst = new CSkeletonInstance(this);
    pInst->SelectAnimation(_animation);
    pInst->SetAnimationTransform(ind, x, y, xscale, yscale, angle, NULL);
    DrawCollisionBounds(pInst->m_skeletonBounds);
    delete pInst;
}

void CSkeletonSprite::DrawSkeleton(spSkeleton* _skeleton, TColor color, float alpha)
{
    for (int i = 0; i < _skeleton->slotsCount; ++i)
    {
        spSlot*       pSlot = _skeleton->drawOrder[i];
        spAttachment* pAtt  = pSlot->attachment;
        if (pAtt == NULL)
        {
            continue;
        }

        uint8 r = (uint8)(int)(_skeleton->r * pSlot->r * ((float)(color & 0xFFU) / 255.0f) * 255.0f);
        uint8 g = (uint8)(int)(_skeleton->g * pSlot->g * ((float)((color >> 8) & 0xFFU) / 255.0f) * 255.0f);
        uint8 b = (uint8)(int)(_skeleton->b * pSlot->b * ((float)((color >> 16) & 0xFFU) / 255.0f) * 255.0f);
        int   a = (int)(_skeleton->a * pSlot->a * alpha * 255.0f);
#if defined(_WIN32)
        unsigned int packedCol = ((unsigned int)a << 24) | ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)b;
#else
        unsigned int packedCol = ((unsigned int)a << 24) | ((unsigned int)b << 16) | ((unsigned int)g << 8) | (unsigned int)r;
#endif

        if (pAtt->type == SP_ATTACHMENT_MESH)
        {
            DrawMesh(pSlot, packedCol);
        }
        else if (pAtt->type == SP_ATTACHMENT_REGION)
        {
            DrawRegion(pSlot, packedCol);
        }
    }
}

void CSkeletonSprite::DrawCollisionBounds(spSkeletonBounds* _skeletonBounds)
{
    GR_Draw_Line(_skeletonBounds->minX, _skeletonBounds->minY, _skeletonBounds->minX, _skeletonBounds->maxY);
    GR_Draw_Line(_skeletonBounds->minX, _skeletonBounds->maxY, _skeletonBounds->maxX, _skeletonBounds->maxY);
    GR_Draw_Line(_skeletonBounds->maxX, _skeletonBounds->maxY, _skeletonBounds->maxX, _skeletonBounds->minY);
    GR_Draw_Line(_skeletonBounds->maxX, _skeletonBounds->minY, _skeletonBounds->minX, _skeletonBounds->minY);

    for (int i = 0; i < _skeletonBounds->count; ++i)
    {
        spPolygon* pPoly = _skeletonBounds->polygons[i];
        int numPts = pPoly->count / 2;
        for (int j = 0; j < numPts; ++j)
        {
            int nextIdx = (j == numPts - 1) ? 0 : (j + 1);
            GR_Draw_Line(
                pPoly->vertices[j * 2],
                pPoly->vertices[j * 2 + 1],
                pPoly->vertices[nextIdx * 2],
                pPoly->vertices[nextIdx * 2 + 1]);
        }
    }
}

void CSkeletonSprite::DrawRegion(spSlot* _slot, unsigned int col)
{
    spRegionAttachment* pReg = (spRegionAttachment*)_slot->attachment;
    float vertices[8];
    spRegionAttachment_computeWorldVertices(pReg, _slot->bone, vertices);

    spAtlasRegion* pAtlasReg = (spAtlasRegion*)pReg->rendererObject;
    int texId = (int)(intptr_t)pAtlasReg->page->rendererObject;
    SVertex* pVerts = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, tex_textures.arr[texId]->tex, sizeof(SVertex), 6);

    pVerts[0].x = vertices[2]; pVerts[0].y = vertices[3]; pVerts[0].z = GR_Depth; pVerts[0].color = col;
    pVerts[0].u = pReg->uvs[2]; pVerts[0].v = pReg->uvs[3];

    pVerts[1].x = vertices[4]; pVerts[1].y = vertices[5]; pVerts[1].z = GR_Depth; pVerts[1].color = col;
    pVerts[1].u = pReg->uvs[4]; pVerts[1].v = pReg->uvs[5];

    pVerts[2].x = vertices[6]; pVerts[2].y = vertices[7]; pVerts[2].z = GR_Depth; pVerts[2].color = col;
    pVerts[2].u = pReg->uvs[6]; pVerts[2].v = pReg->uvs[7];

    pVerts[3].x = vertices[6]; pVerts[3].y = vertices[7]; pVerts[3].z = GR_Depth; pVerts[3].color = col;
    pVerts[3].u = pReg->uvs[6]; pVerts[3].v = pReg->uvs[7];

    pVerts[4].x = vertices[0]; pVerts[4].y = vertices[1]; pVerts[4].z = GR_Depth; pVerts[4].color = col;
    pVerts[4].u = pReg->uvs[0]; pVerts[4].v = pReg->uvs[1];

    pVerts[5].x = vertices[2]; pVerts[5].y = vertices[3]; pVerts[5].z = GR_Depth; pVerts[5].color = col;
    pVerts[5].u = pReg->uvs[2]; pVerts[5].v = pReg->uvs[3];
}

void CSkeletonSprite::DrawMesh(spSlot* _slot, unsigned int col)
{
    spMeshAttachment* pMesh = (spMeshAttachment*)_slot->attachment;
    float* pWorldVerts = (float*)MemoryManager::Alloc((size_t)(pMesh->super.verticesCount * 4), __FILE__, __LINE__, true);
    spMeshAttachment_computeWorldVertices(pMesh, _slot, pWorldVerts);

    spAtlasRegion* pAtlasReg = (spAtlasRegion*)pMesh->rendererObject;
    int texId = (int)(intptr_t)pAtlasReg->page->rendererObject;
    SVertex* pVerts = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, tex_textures.arr[texId]->tex, sizeof(SVertex), pMesh->trianglesCount);

    for (int i = 0; i < pMesh->trianglesCount; ++i)
    {
        int idx = pMesh->triangles[i];
        pVerts[i].x     = pWorldVerts[idx * 2];
        pVerts[i].y     = pWorldVerts[idx * 2 + 1];
        pVerts[i].u     = pMesh->uvs[idx * 2];
        pVerts[i].v     = pMesh->uvs[idx * 2 + 1];
        pVerts[i].z     = GR_Depth;
        pVerts[i].color = col;
    }

    MemoryManager::Free(pWorldVerts);
}

void CSkeletonSprite::GetAnimationList(CDS_List* _list)
{
    if (_list == NULL || m_skeletonData == NULL)
    {
        return;
    }

    for (int i = 0; i < m_skeletonData->animationsCount; ++i)
    {
        RValue val;
        YYSetString(&val, m_skeletonData->animations[i]->name);
        _list->Add(&val);
        FREE_RValue(&val);
    }
}

void CSkeletonSprite::GetSkinList(CDS_List* _list)
{
    if (_list == NULL)
    {
        return;
    }

    for (int i = 0; i < m_skeletonData->skinsCount; ++i)
    {
        RValue val;
        YYSetString(&val, m_skeletonData->skins[i]->name);
        _list->Add(&val);
        FREE_RValue(&val);
    }
}

void CSkeletonSprite::GetSlotData(CDS_List* _list)
{
    if (_list == NULL)
    {
        return;
    }

    for (int i = 0; i < m_skeletonData->slotsCount; ++i)
    {
        spSlotData* pSlotData = m_skeletonData->slots[i];
        const char* pAttName  = (pSlotData->attachmentName != NULL) ? pSlotData->attachmentName : "(none)";

        int mapId = CreateDsMap(
            3,
            "name",       0.0, pSlotData->name,
            "bone",       0.0, pSlotData->boneData->name,
            "attachment", 0.0, pAttName);

        RValue val;
        val.kind = VALUE_REAL;
        val.val  = (double)mapId;
        _list->Add(&val);
        FREE_RValue(&val);
    }
}

// ============================================================================
// CSkeletonInstance constructors, setup & destructor
// ============================================================================

CSkeletonInstance::CSkeletonInstance(CSkeletonSprite* _skeletonSprite)
{
    m_lastFrame           = 0;
    m_drawCollisionData   = false;
    m_forceUpdate         = false;
    m_attachmentCount     = 0;
    m_ppAttachments       = NULL;
    m_ppAttachmentAtlases = NULL;
    m_skeleton            = NULL;
    m_skeletonBounds      = NULL;
    m_animationState      = NULL;
    m_animationStateData  = NULL;
    m_skeletonData        = NULL;

    if (_skeletonSprite->m_skeletonData != NULL)
    {
        SetupSkeletonData(_skeletonSprite->m_skeletonData);
    }
}

void CSkeletonInstance::SetupSkeletonData(spSkeletonData* _skeletonData)
{
    m_skeletonData = _skeletonData;
    m_skeleton     = spSkeleton_create(_skeletonData);
    if (m_skeleton == NULL)
    {
        return;
    }

    m_skeletonScale[0]   = m_skeleton->root->scaleX;
    m_skeletonScale[1]   = m_skeleton->root->scaleY;
    m_animationStateData = spAnimationStateData_create(m_skeleton->data);
    if (m_animationStateData == NULL)
    {
        return;
    }

    m_animationState = spAnimationState_create(m_animationStateData);
    if (m_animationState == NULL)
    {
        return;
    }

    m_animationState->rendererObject = this;
    m_animationState->listener       = _spAnimationCallback;

    if (_skeletonData->animationsCount > 0)
    {
        SelectAnimation(NULL);
    }
    SelectSkin(NULL);
    m_skeletonBounds = spSkeletonBounds_create();
}

CSkeletonInstance::CSkeletonInstance(CSkeletonInstance* _copy)
{
    SetupSkeletonData(_copy->m_skeletonData);

    // Preserve original Runner loop calling SelectAnimation(_copy->GetAnimation(0))
    for (int i = 0; i < _copy->m_animationState->tracksCount; ++i)
    {
        SelectAnimation(_copy->GetAnimation(0));
    }

    SelectSkin(_copy->GetSkin());

    m_ppAttachments       = NULL;
    m_ppAttachmentAtlases = NULL;
    m_attachmentCount     = 0;
    for (int i = 0; i < _copy->m_attachmentCount; ++i)
    {
        CloneAttachment(_copy->m_ppAttachments[i], _copy->m_ppAttachmentAtlases[i]);
    }

    for (int i = 0; i < m_skeletonData->slotsCount; ++i)
    {
        const char* pSlotName = _copy->m_skeletonData->slots[i]->name;
        spSlot*     pSrcSlot  = spSkeleton_findSlot(_copy->m_skeleton, pSlotName);
        if (pSrcSlot->attachment != NULL)
        {
            SetAttachment(pSlotName, pSrcSlot->attachment->name, false);
        }
    }

    // Preserve original Runner behavior reading m_animationStateData->entries
    for (const _FromEntry* pFrom = (const _FromEntry*)m_animationStateData->entries; pFrom != NULL; pFrom = pFrom->next)
    {
        for (const _ToEntry* pTo = pFrom->toEntries; pTo != NULL; pTo = pTo->next)
        {
            SetAnimationMix(pFrom->animation->name, pTo->animation->name, pTo->duration);
        }
    }

    m_drawCollisionData = _copy->m_drawCollisionData;
    m_skeleton->x       = -_copy->m_skeleton->x;
    SetAnimationTransform(
        _copy->m_lastFrame,
        _copy->m_skeleton->x,
        _copy->m_skeleton->y,
        _copy->m_skeleton->root->scaleX,
        _copy->m_skeleton->root->scaleY,
        _copy->m_skeleton->root->rotation,
        NULL);
    m_forceUpdate = false;
}

CSkeletonInstance::~CSkeletonInstance()
{
    if (m_animationState != NULL)
    {
        spAnimationState_dispose(m_animationState);
        spAnimationStateData_dispose(m_animationStateData);
    }

    if (m_skeleton != NULL)
    {
        spSkeletonBounds_dispose(m_skeletonBounds);
        spSkeleton_dispose(m_skeleton);
    }

    for (int i = 0; i < m_attachmentCount; ++i)
    {
        spAtlas_dispose(m_ppAttachmentAtlases[i]);
        spAttachment_dispose(m_ppAttachments[i]);
    }

    MemoryManager::Free(m_ppAttachments);
    MemoryManager::Free(m_ppAttachmentAtlases);
}

// ============================================================================
// CSkeletonInstance animation, skin & attachment control
// ============================================================================

int CSkeletonInstance::FrameCount(int _track)
{
    if (_track < 0 || m_animationState == NULL || _track >= m_animationState->tracksCount)
    {
        return 0;
    }

    if (m_animationState->tracks[_track] == NULL)
    {
        return 0;
    }

    int fps = 30;
    if (g_isZeus)
    {
        fps = (int)g_GameTimer.GetFPS();
    }
    else if (Run_Room != NULL)
    {
        fps = Run_Room->r_speed;
    }

    if (m_animationState != NULL && _track < m_animationState->tracksCount)
    {
        spTrackEntry* pEntry = m_animationState->tracks[_track];
        if (pEntry != NULL && pEntry->animation != NULL)
        {
            return (int)((float)fps * pEntry->animation->duration + 0.5f);
        }
    }

    return 0;
}

float CSkeletonInstance::ImageIndex(int _track)
{
    if (_track < 0 || m_animationState == NULL || _track >= m_animationState->tracksCount)
    {
        return 0.0f;
    }

    spTrackEntry* pEntry = m_animationState->tracks[_track];
    if (pEntry == NULL)
    {
        return 0.0f;
    }

    int fps = 30;
    if (g_isZeus)
    {
        fps = (int)g_GameTimer.GetFPS();
    }
    else if (Run_Room != NULL)
    {
        fps = Run_Room->r_speed;
    }

    if (fps <= 0)
    {
        return 0.0f;
    }

    pEntry = m_animationState->tracks[_track];
    return fwrap(pEntry->time * (float)fps, pEntry->animation->duration * (float)fps);
}

void CSkeletonInstance::SetImageIndex(int _track, float _index)
{
    if (_track < 0 || m_animationState == NULL || _track >= m_animationState->tracksCount)
    {
        return;
    }

    spTrackEntry* pEntry = m_animationState->tracks[_track];
    if (pEntry == NULL)
    {
        return;
    }

    int fps = 30;
    if (g_isZeus)
    {
        fps = (int)g_GameTimer.GetFPS();
    }
    else if (Run_Room != NULL)
    {
        fps = Run_Room->r_speed;
    }

    if (fps <= 0)
    {
        return;
    }

    pEntry = m_animationState->tracks[_track];
    float fFps    = (float)fps;
    float wrapped = fwrap(_index, pEntry->animation->duration * fFps);
    m_animationState->tracks[_track]->time = wrapped / fFps;
    m_forceUpdate = true;
}

void CSkeletonInstance::SelectAnimation(const char* _name)
{
    if (m_skeletonData == NULL)
    {
        return;
    }

    const char* pName = _name;
    if (pName == NULL)
    {
        if (m_skeletonData->animationsCount <= 0)
        {
            return;
        }
        pName = m_skeletonData->animations[0]->name;
    }

    spAnimation* pAnim = spSkeletonData_findAnimation(m_skeletonData, pName);
    if (pAnim != NULL)
    {
        m_lastFrame = 0;
        m_animation = pAnim;
        spAnimationState_setAnimation(m_animationState, 0, pAnim, 1);
    }
}

void CSkeletonInstance::SetAnimationMix(const char* _from, const char* _to, float _duration)
{
    if (m_animationStateData != NULL)
    {
        spAnimationStateData_setMixByName(m_animationStateData, _from, _to, _duration);
    }
}

void CSkeletonInstance::SelectAnimationExt(const char* _name, int _track)
{
    if (m_skeletonData == NULL)
    {
        return;
    }

    const char* pName = _name;
    if (pName == NULL && _track == 0)
    {
        if (m_skeletonData->animationsCount <= 0)
        {
            return;
        }
        pName = m_skeletonData->animations[0]->name;
    }

    spAnimation* pAnim = spSkeletonData_findAnimation(m_skeletonData, pName);
    if (pAnim != NULL)
    {
        if (_track == 0)
        {
            m_lastFrame = 0;
            m_animation = pAnim;
        }
        spAnimationState_setAnimation(m_animationState, _track, pAnim, 1);
    }
}

void CSkeletonInstance::ClearAnimation(int _track)
{
    if (_track >= 0 && _track < m_animationState->tracksCount)
    {
        spAnimationState_clearTrack(m_animationState, _track);
    }
}

void CSkeletonInstance::SelectSkin(const char* _name)
{
    const char* pName = _name;
    if (pName == NULL)
    {
        if (m_skeletonData->defaultSkin != NULL)
        {
            pName = m_skeletonData->defaultSkin->name;
        }
    }
    if (pName != NULL)
    {
        spSkeleton_setSkinByName(m_skeleton, pName);
    }
    spSkeleton_setSlotsToSetupPose(m_skeleton);
}

void CSkeletonInstance::SetAttachment(const char* _slotName, const char* _attachmentName, bool _customOnly)
{
    spSlot* pSlot = spSkeleton_findSlot(m_skeleton, _slotName);
    if (pSlot == NULL)
    {
        return;
    }

    if (_attachmentName == NULL)
    {
        spSlot_setAttachment(pSlot, NULL);
        return;
    }

    int slotIndex = spSkeleton_findSlotIndex(m_skeleton, _slotName);
    if (!_customOnly)
    {
        const spSkin* pCurSkin = m_skeleton->skin;
        spAttachment* pAtt     = spSkin_getAttachment(pCurSkin, slotIndex, _attachmentName);
        if (pAtt != NULL)
        {
            spSlot_setAttachment(pSlot, pAtt);
            return;
        }

        for (int i = 0; i < m_skeletonData->skinsCount; ++i)
        {
            const spSkin* pSkin = m_skeletonData->skins[i];
            if (pSkin != pCurSkin)
            {
                pAtt = spSkin_getAttachment(pSkin, slotIndex, _attachmentName);
                if (pAtt != NULL)
                {
                    spSlot_setAttachment(pSlot, pAtt);
                    return;
                }
            }
        }
    }

    for (int i = 0; i < m_attachmentCount; ++i)
    {
        if (strcmp(m_ppAttachments[i]->name, _attachmentName) == 0)
        {
            spSlot_setAttachment(pSlot, m_ppAttachments[i]);
            return;
        }
    }
}

const char* CSkeletonInstance::FindAttachment(const char* _slotName, const char* _attachmentName)
{
    int slotIndex = spSkeleton_findSlotIndex(m_skeleton, _slotName);
    for (int i = 0; i < m_skeletonData->skinsCount; ++i)
    {
        if (spSkin_getAttachment(m_skeletonData->skins[i], slotIndex, _attachmentName) != NULL)
        {
            if (_attachmentName != NULL)
            {
                return _attachmentName;
            }
            break;
        }
    }

    for (int i = 0; i < m_attachmentCount; ++i)
    {
        if (strcmp(m_ppAttachments[i]->name, _attachmentName) == 0)
        {
            return _attachmentName;
        }
    }

    return NULL;
}

void CSkeletonInstance::StoreAttachment(spAttachment* _attachment, spAtlas* _atlas)
{
    MemoryManager::SetLength((void**)&m_ppAttachments,       (size_t)(m_attachmentCount + 1) * sizeof(spAttachment*), __FILE__, __LINE__);
    MemoryManager::SetLength((void**)&m_ppAttachmentAtlases, (size_t)(m_attachmentCount + 1) * sizeof(spAtlas*),      __FILE__, __LINE__);
    m_ppAttachments[m_attachmentCount]       = _attachment;
    m_ppAttachmentAtlases[m_attachmentCount] = _atlas;
    ++m_attachmentCount;
}

void CSkeletonInstance::CreateAttachment(
    String _attachmentName,
    String _sprName,
    int16  tp,
    int    width,
    int    height,
    float  u,
    float  v,
    float  u2,
    float  v2,
    float  _xo,
    float  _yo,
    float  _xs,
    float  _ys,
    float  _angle)
{
    RTexture* pTex = tex_textures.arr[tp];

    spAtlas dummyAtlas;
    spAtlasPage* pPage    = spAtlasPage_create(&dummyAtlas, _sprName);
    pPage->rendererObject = (void*)(intptr_t)tp;
    pPage->width          = pTex->w;
    pPage->height         = pTex->h;
    pPage->next           = NULL;

    spAtlasRegion* pReg = spAtlasRegion_create();
    char* pNameBuf      = (char*)_malloc(strlen(_attachmentName) + 1, __FILE__, __LINE__);
    strcpy(pNameBuf, _attachmentName);
    pReg->name           = pNameBuf;
    pReg->x              = 0;
    pReg->y              = 0;
    pReg->width          = width;
    pReg->height         = height;
    pReg->u              = u;
    pReg->v              = v;
    pReg->u2             = u2;
    pReg->v2             = v2;
    pReg->offsetX        = 0;
    pReg->offsetY        = 0;
    pReg->originalWidth  = width;
    pReg->originalHeight = height;
    pReg->rotate         = 0;
    pReg->index          = 0;
    pReg->splits         = NULL;
    pReg->flip           = 0;
    pReg->pads           = NULL;
    pReg->page           = pPage;
    pReg->next           = NULL;

    spAtlas* pAtlas = (spAtlas*)_calloc(1, sizeof(spAtlas), __FILE__, __LINE__);
    pAtlas->pages   = pPage;
    pAtlas->regions = pReg;

    spAtlasAttachmentLoader* pLoader = spAtlasAttachmentLoader_create(pAtlas);
    spRegionAttachment* pAtt = (spRegionAttachment*)spAttachmentLoader_createAttachment(
        &pLoader->super,
        m_skeletonData->skins[0],
        SP_ATTACHMENT_REGION,
        _attachmentName,
        _attachmentName);

    pAtt->width    = (float)pReg->width;
    pAtt->height   = (float)pReg->height;
    pAtt->scaleX   = _xs;
    pAtt->scaleY   = _ys;
    pAtt->x        = _xo;
    pAtt->y        = _yo;
    pAtt->rotation = _angle;
    spRegionAttachment_updateOffset(pAtt);

    StoreAttachment(&pAtt->super, pAtlas);
    spAttachmentLoader_dispose(&pLoader->super);
}

void CSkeletonInstance::CreateAttachment(
    String   _attachmentName,
    CSprite* _spr,
    int      _ind,
    float    _xo,
    float    _yo,
    float    _xs,
    float    _ys,
    float    _angle)
{
    if (_spr->i_ppTPE == NULL)
    {
        dbg_csol.Output("ERROR: Sprite '%s' is not valid for use as an attachment\n", _spr->m_name);
        return;
    }

    YYTPageEntry* pTPE = _spr->i_ppTPE[_ind % _spr->i_numb];
    int16         tp   = pTPE->tp;
    RTexture*     pTex = tex_textures.arr[tp];

    CreateAttachment(
        _attachmentName,
        _spr->m_name,
        tp,
        pTPE->w,
        pTPE->h,
        (float)pTPE->x * pTex->wt,
        (float)pTPE->y * pTex->ht,
        (float)(pTPE->x + pTPE->w) * pTex->wt,
        (float)(pTPE->y + pTPE->h) * pTex->ht,
        _xo - (float)pTPE->XOffset,
        _yo - (float)pTPE->YOffset,
        _xs,
        _ys,
        _angle);
}

void CSkeletonInstance::CloneAttachment(spAttachment* _cloneAttachment, spAtlas* _cloneAtlas)
{
    if (_cloneAttachment->type == SP_ATTACHMENT_REGION)
    {
        spRegionAttachment* pRegAtt = (spRegionAttachment*)_cloneAttachment;
        spAtlasRegion*      pReg    = _cloneAtlas->regions;
        CreateAttachment(
            pReg->name,
            pReg->page->name,
            (int16)(intptr_t)pReg->page->rendererObject,
            pReg->width,
            pReg->height,
            pReg->u,
            pReg->v,
            pReg->u2,
            pReg->v2,
            pRegAtt->x,
            pRegAtt->y,
            pRegAtt->scaleX,
            pRegAtt->scaleY,
            pRegAtt->rotation);
    }
}

// ============================================================================
// CSkeletonInstance const queries
// ============================================================================

const char* CSkeletonInstance::GetSkin() const
{
    if (m_skeleton != NULL && m_skeleton->skin != NULL)
    {
        return m_skeleton->skin->name;
    }
    return "";
}

const char* CSkeletonInstance::GetAnimation(int _track) const
{
    if (_track >= 0 && m_animationState != NULL && _track < m_animationState->tracksCount)
    {
        spTrackEntry* pEntry = m_animationState->tracks[_track];
        if (pEntry != NULL && pEntry->animation != NULL)
        {
            return pEntry->animation->name;
        }
    }
    return "";
}

const char* CSkeletonInstance::GetAttachment(char* _slotName) const
{
    spSlot* pSlot = spSkeleton_findSlot(m_skeleton, _slotName);
    if (pSlot != NULL && pSlot->attachment != NULL)
    {
        return pSlot->attachment->name;
    }
    return "";
}

double CSkeletonInstance::GetDuration(char* _name) const
{
    spAnimation* pAnim = spSkeletonData_findAnimation(m_skeletonData, _name);
    if (pAnim != NULL)
    {
        return (double)pAnim->duration;
    }
    dbg_csol.Output("WARNING: Could not find animation \"%s\"\n", _name);
    return 0.0;
}

int CSkeletonInstance::GetFrames(char* _name) const
{
    spAnimation* pAnim = spSkeletonData_findAnimation(m_skeletonData, _name);
    if (pAnim == NULL)
    {
        dbg_csol.Output("WARNING: Could not find animation \"%s\"\n", _name);
        return 0;
    }

    int fps = 30;
    if (g_isZeus)
    {
        fps = (int)g_GameTimer.GetFPS();
    }
    else if (Run_Room != NULL)
    {
        fps = Run_Room->r_speed;
    }

    return (int)((float)fps * pAnim->duration + 0.5f);
}

// ============================================================================
// CSkeletonInstance transforms & bounding boxes
// ============================================================================

void CSkeletonInstance::SetAnimationTransform(
    int        _ind,
    float      _x,
    float      _y,
    float      _scalex,
    float      _scaley,
    float      _angle,
    CInstance* _pEventInstance)
{
    if (m_skeleton == NULL)
    {
        return;
    }

    float absScaleX = fabsf(m_skeletonScale[0] * _scalex);
    float absScaleY = fabsf(m_skeletonScale[1] * _scaley);

    bool needsUpdate = m_forceUpdate
                    || (m_lastFrame != _ind)
                    || (m_skeleton->x != _x)
                    || (m_skeleton->y != _y)
                    || (m_skeleton->root->scaleX != absScaleX)
                    || (m_skeleton->root->scaleY != absScaleY)
                    || (m_skeleton->root->rotation != _angle);

    if (!needsUpdate)
    {
        if (_pEventInstance == NULL)
        {
            return;
        }
    }
    else
    {
        int frameCount = FrameCount(0);
        if (frameCount > 0)
        {
            int curFrame  = _ind % frameCount;
            int prevFrame = m_lastFrame % frameCount;
            int wrapAdj   = (prevFrame - curFrame >= frameCount - 1) ? frameCount : 0;
            float dt      = ((float)(wrapAdj + curFrame - prevFrame) / (float)frameCount) * m_animation->duration;
            spAnimationState_update(m_animationState, dt);
            spAnimationState_apply(m_animationState, m_skeleton);
        }

        m_lastFrame              = _ind;
        m_skeleton->x            = _x;
        m_skeleton->y            = _y;
        m_skeleton->flipX        = (_scalex * m_skeletonScale[0] < 0.0f) ? 1 : 0;
        m_skeleton->flipY        = (_scaley * m_skeletonScale[1] < 0.0f) ? 1 : 0;
        m_skeleton->root->scaleX = absScaleX;
        m_skeleton->root->scaleY = absScaleY;
        m_skeleton->root->rotation = _angle;
        m_forceUpdate            = false;
    }

    if (_pEventInstance != NULL)
    {
        Perform_Event(_pEventInstance, _pEventInstance, 7, 58);
    }

    spSkeleton_updateWorldTransform(m_skeleton);
    spSkeletonBounds_update(m_skeletonBounds, m_skeleton, 1);
}

void CSkeletonInstance::SetAnimationTransformTime(
    float _time,
    float _x,
    float _y,
    float _scalex,
    float _scaley,
    float _angle)
{
    int frameCount = FrameCount(0);
    int frame      = (int)(((_time / m_animation->duration) * (float)frameCount) + 0.5f);
    SetAnimationTransform(frame, _x, _y, _scalex, _scaley, _angle, NULL);
}

bool CSkeletonInstance::ComputeBoundingBox(
    YYRECT* _pRect,
    int     _ind,
    float   _x,
    float   _y,
    float   _scalex,
    float   _scaley,
    float   _angle)
{
    if (m_skeletonBounds == NULL || m_skeletonBounds->count <= 0)
    {
        return false;
    }

    SetAnimationTransform(_ind, _x, _y, _scalex, _scaley, _angle, NULL);
    _pRect->left   = (int)(m_skeletonBounds->minX + 0.5f);
    _pRect->top    = (int)(m_skeletonBounds->minY + 0.5f);
    _pRect->right  = (int)(m_skeletonBounds->maxX + 0.5f);
    _pRect->bottom = (int)(m_skeletonBounds->maxY + 0.5f);
    return true;
}

bool CSkeletonInstance::GetBoundingBox(float& _minX, float& _minY, float& _maxX, float& _maxY)
{
    if (m_skeletonBounds == NULL || m_skeletonBounds->count <= 0)
    {
        return false;
    }

    spSkeleton_updateWorldTransform(m_skeleton);
    spSkeletonBounds_update(m_skeletonBounds, m_skeleton, 1);
    _minX = m_skeletonBounds->minX;
    _minY = m_skeletonBounds->minY;
    _maxX = m_skeletonBounds->maxX;
    _maxY = m_skeletonBounds->maxY;
    return true;
}

int CSkeletonInstance::GetNumBoundingBoxAttachments()
{
    spSkeletonBounds_update(m_skeletonBounds, m_skeleton, 1);
    if (m_skeletonBounds != NULL)
    {
        return m_skeletonBounds->count;
    }
    return 0;
}

bool CSkeletonInstance::GetBoundingBoxAttachment(int _index, const char** _ppName, int* _pNumPoints, float* _pPoints)
{
    if (m_skeletonBounds == NULL || _index < 0 || _index >= m_skeletonBounds->count)
    {
        return false;
    }

    if (_ppName != NULL && m_skeletonBounds->boundingBoxes != NULL)
    {
        *_ppName = m_skeletonBounds->boundingBoxes[_index]->super.super.name;
    }

    spSkeleton_updateWorldTransform(m_skeleton);
    spSkeletonBounds_update(m_skeletonBounds, m_skeleton, 1);

    spPolygon* pPoly = m_skeletonBounds->polygons[_index];
    if (_pNumPoints != NULL)
    {
        *_pNumPoints = pPoly->count / 2;
    }

    if (_pPoints != NULL)
    {
        for (int i = 0; i < pPoly->count; ++i)
        {
            _pPoints[i] = pPoly->vertices[i];
        }
    }

    return true;
}

// ============================================================================
// CSkeletonInstance collision routines
// ============================================================================

bool CSkeletonInstance::SkeletonCollision(
    int                _ind,
    float              _x,
    float              _y,
    float              _scalex,
    float              _scaley,
    float              _angle,
    CSkeletonInstance* _skel,
    int                _ind2,
    float              _x2,
    float              _y2,
    float              _scale2x,
    float              _scale2y,
    float              _angle2)
{
    SetAnimationTransform(_ind, _x, _y, _scalex, _scaley, _angle, NULL);
    _skel->SetAnimationTransform(_ind2, _x2, _y2, _scale2x, _scale2y, _angle2, NULL);

    spSkeletonBounds* pOtherBounds = _skel->m_skeletonBounds;
    for (int i = 0; i < pOtherBounds->count; ++i)
    {
        spPolygon* pPoly  = pOtherBounds->polygons[i];
        int        numPts = pPoly->count / 2;
        for (int j = 0; j < numPts; ++j)
        {
            int nextIdx = (j == numPts - 1) ? 0 : (j + 1);
            if (spSkeletonBounds_intersectsSegment(
                    m_skeletonBounds,
                    pPoly->vertices[j * 2],
                    pPoly->vertices[j * 2 + 1],
                    pPoly->vertices[nextIdx * 2],
                    pPoly->vertices[nextIdx * 2 + 1]) != NULL)
            {
                return true;
            }
        }
    }

    return false;
}

bool CSkeletonInstance::SpriteCollision(
    int      _ind,
    float    _x,
    float    _y,
    float    _scalex,
    float    _scaley,
    float    _angle,
    CSprite* _spr,
    YYRECT*  _bb2,
    int      _ind2,
    float    _x2,
    float    _y2,
    float    _scale2x,
    float    _scale2y,
    float    _angle2)
{
    SetAnimationTransform(_ind, _x, _y, _scalex, _scaley, _angle, NULL);
    if (_spr == NULL || _spr->i_numb <= 0 || m_skeletonBounds == NULL)
    {
        return false;
    }

    _spr->UnpackWADMask(_ind2);
    int maskLen = _spr->i_colmask.length;
    int img     = (maskLen > 0) ? (_ind2 % maskLen) : _ind2;
    if (img < 0)
    {
        img += maskLen;
    }

    int left   = (int)fmaxf(m_skeletonBounds->minX, (float)_bb2->left);
    int right  = (int)fminf(m_skeletonBounds->maxX, (float)_bb2->right);
    int top    = (int)fmaxf(m_skeletonBounds->minY, (float)_bb2->top);
    int bottom = (int)fminf(m_skeletonBounds->maxY, (float)_bb2->bottom);

    float rad  = _angle2 * -0.017453292f;
    float ss   = sinf(rad);
    float cc   = cosf(rad);
    float invX = 1.0f / _scale2x;
    float invY = 1.0f / _scale2y;

    for (int xx = left; xx <= right; ++xx)
    {
        float dx = (float)xx - _x2;
        for (int yy = top; yy <= bottom; ++yy)
        {
            float dy = (float)yy - _y2;
            int   sx = (int)((float)_spr->i_xorig + (cc * dx + ss * dy) * invX);
            if (sx < 0 || sx >= _spr->i_w)
            {
                continue;
            }
            int sy = (int)((float)_spr->i_yorig + (cc * dy - ss * dx) * invY);
            if (sy < 0 || sy >= _spr->i_h)
            {
                continue;
            }
            if (!_spr->i_maskcreated || _spr->i_colmask.arr[img].arr[sx + sy * _spr->i_w])
            {
                if (spSkeletonBounds_containsPoint(m_skeletonBounds, (float)xx, (float)yy) != NULL)
                {
                    return true;
                }
            }
        }
    }

    return false;
}

bool CSkeletonInstance::PointCollision(
    int   _ind,
    float _x,
    float _y,
    float _scalex,
    float _scaley,
    float _angle,
    float _x1,
    float _y1)
{
    SetAnimationTransform(_ind, _x, _y, _scalex, _scaley, _angle, NULL);
    return (spSkeletonBounds_containsPoint(m_skeletonBounds, _x1, _y1) != NULL);
}

bool CSkeletonInstance::LineCollision(
    int   _ind,
    float _x,
    float _y,
    float _scalex,
    float _scaley,
    float _angle,
    float _x1,
    float _y1,
    float _x2,
    float _y2)
{
    SetAnimationTransform(_ind, _x, _y, _scalex, _scaley, _angle, NULL);
    return (spSkeletonBounds_intersectsSegment(m_skeletonBounds, _x1, _y1, _x2, _y2) != NULL);
}

bool CSkeletonInstance::RectangleCollision(
    int   _ind,
    float _x,
    float _y,
    float _scalex,
    float _scaley,
    float _angle,
    float _x1,
    float _y1,
    float _x2,
    float _y2)
{
    SetAnimationTransform(_ind, _x, _y, _scalex, _scaley, _angle, NULL);

    if (spSkeletonBounds_intersectsSegment(m_skeletonBounds, _x1, _y1, _x2, _y2) != NULL)
    {
        return true;
    }
    if (spSkeletonBounds_intersectsSegment(m_skeletonBounds, _x1, _y1, _x2, _y1) != NULL)
    {
        return true;
    }
    if (spSkeletonBounds_intersectsSegment(m_skeletonBounds, _x2, _y1, _x2, _y2) != NULL)
    {
        return true;
    }
    if (spSkeletonBounds_intersectsSegment(m_skeletonBounds, _x2, _y2, _x1, _y2) != NULL)
    {
        return true;
    }
    return (spSkeletonBounds_intersectsSegment(m_skeletonBounds, _x1, _y2, _x1, _y1) != NULL);
}

bool CSkeletonInstance::EllipseCollision(
    int     _ind,
    float   _x,
    float   _y,
    float   _scalex,
    float   _scaley,
    float   _angle,
    YYRECT* _rr)
{
    SetAnimationTransform(_ind, _x, _y, _scalex, _scaley, _angle, NULL);

    float minX = m_skeletonBounds->minX;
    float minY = m_skeletonBounds->minY;
    float maxX = m_skeletonBounds->maxX;
    float maxY = m_skeletonBounds->maxY;

    int left   = (int)fmaxf(minX, (float)_rr->left);
    int right  = (int)fminf(maxX, (float)_rr->right);
    int top    = (int)fmaxf(minY, (float)_rr->top);
    int bottom = (int)fminf(maxY, (float)_rr->bottom);

    float cx = (float)((_rr->right + _rr->left) / 2);
    float cy = (float)((_rr->bottom + _rr->top) / 2);
    float rx = (float)((_rr->right - _rr->left) / 2);
    float ry = (float)((_rr->bottom - _rr->top) / 2);

    float width  = maxX - minX;
    float height = maxY - minY;
    float xorig  = m_skeleton->x - minX;
    float yorig  = m_skeleton->y - minY;

    if (_scalex != 1.0f || _scaley != 1.0f || fabsf(_angle) >= 0.0001f)
    {
        float rad = (_angle * -3.1415927f) / 180.0f;
        float ss  = sinf(rad);
        float cc  = cosf(rad);

        for (int xx = left; xx <= right; ++xx)
        {
            float ex  = ((float)xx - cx) / rx;
            float ex2 = ex * ex;
            float dx  = (float)xx - _x;
            for (int yy = top; yy <= bottom; ++yy)
            {
                float ey = ((float)yy - cy) / ry;
                if (ey * ey + ex2 <= 1.0f)
                {
                    float dy = (float)yy - _y;
                    int   px = (int)floorf((cc * dx + ss * dy) / _scalex + xorig);
                    int   py = (int)floorf((cc * dy - ss * dx) / _scaley + yorig);
                    if (px >= 0 && py >= 0 && (float)px < width && (float)py < height)
                    {
                        if (spSkeletonBounds_containsPoint(m_skeletonBounds, (float)xx, (float)yy) != NULL)
                        {
                            return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    int baseX = (int)(_x - xorig - 0.5f);
    int baseY = (int)(_y - yorig - 0.5f);

    for (int xx = left; xx <= right; ++xx)
    {
        int px = xx - baseX;
        if (px < 0)
        {
            continue;
        }
        float ex  = ((float)xx - cx) / rx;
        float ex2 = ex * ex;
        for (int yy = top; yy <= bottom; ++yy)
        {
            float ey = ((float)yy - cy) / ry;
            int   py = yy - baseY;
            if (ey * ey + ex2 <= 1.0f && py >= 0 && (float)px < width && (float)py < height)
            {
                if (spSkeletonBounds_containsPoint(m_skeletonBounds, (float)xx, (float)yy) != NULL)
                {
                    return true;
                }
            }
        }
    }

    return false;
}

// ============================================================================
// CSkeletonInstance bone data & state DS-map accessors
// ============================================================================

bool CSkeletonInstance::GetBoneData(String _boneName, int _dsMap)
{
    spBone* pBone = spSkeleton_findBone(m_skeleton, _boneName);
    if (pBone == NULL)
    {
        return false;
    }

    DS_AutoMutex lock;
    CDS_Map* pMap = themaps.arr[_dsMap];
    if (pMap == NULL)
    {
        return false;
    }

    pMap->Clear();
    pMap->Add("length", (double)pBone->data->length,   NULL);
    pMap->Add("x",      (double)pBone->data->x,        NULL);
    pMap->Add("y",      (double)pBone->data->y,        NULL);
    pMap->Add("angle",  (double)pBone->data->rotation, NULL);
    pMap->Add("xscale", (double)pBone->data->scaleX,   NULL);
    pMap->Add("yscale", (double)pBone->data->scaleY,   NULL);
    pMap->Add("parent", 0.0,                           pBone->data->parent->name);
    return true;
}

bool CSkeletonInstance::SetBoneData(String _boneName, int _dsMap)
{
    spBone* pBone = spSkeleton_findBone(m_skeleton, _boneName);
    if (pBone == NULL)
    {
        return false;
    }

    DS_AutoMutex lock;
    CDS_Map* pMap = themaps.arr[_dsMap];
    if (pMap == NULL)
    {
        return false;
    }

    spBoneData* pData = const_cast<spBoneData*>(pBone->data);

    RValue key;
    YYSetString(&key, "length");
    MapStore* pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pData->length = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    YYSetString(&key, "x");
    pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pData->x = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    YYSetString(&key, "y");
    pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pData->y = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    YYSetString(&key, "angle");
    pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pData->rotation = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    YYSetString(&key, "xscale");
    pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pData->scaleX = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    YYSetString(&key, "yscale");
    pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pData->scaleY = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    return true;
}

bool CSkeletonInstance::GetBoneState(String _boneName, int _dsMap)
{
    spBone* pBone = spSkeleton_findBone(m_skeleton, _boneName);
    if (pBone == NULL)
    {
        return false;
    }

    DS_AutoMutex lock;
    CDS_Map* pMap = themaps.arr[_dsMap];
    if (pMap == NULL)
    {
        return false;
    }

    pMap->Clear();
    pMap->Add("x",            (double)pBone->x,                        NULL);
    pMap->Add("y",            (double)pBone->y,                        NULL);
    pMap->Add("angle",        (double)pBone->rotation,                 NULL);
    pMap->Add("xscale",       (double)pBone->scaleX,                   NULL);
    pMap->Add("yscale",       (double)pBone->scaleY,                   NULL);
    pMap->Add("worldX",       (double)pBone->worldX,                   NULL);
    pMap->Add("worldY",       (double)pBone->worldY,                   NULL);
    pMap->Add("worldAngleX",  (double)spBone_getWorldRotationX(pBone), NULL);
    pMap->Add("worldAngleY",  (double)spBone_getWorldRotationY(pBone), NULL);
    pMap->Add("worldScaleX",  (double)spBone_getWorldScaleX(pBone),    NULL);
    pMap->Add("worldScaleY",  (double)spBone_getWorldScaleY(pBone),    NULL);
    pMap->Add("appliedAngle", (double)pBone->appliedRotation,          NULL);
    pMap->Add("worldSignX",   (double)pBone->worldSignX,               NULL);
    pMap->Add("worldSignY",   (double)pBone->worldSignY,               NULL);
    if (pBone->parent != NULL && pBone->parent->data != NULL)
    {
        pMap->Add("parent", 0.0, pBone->parent->data->name);
    }

    return true;
}

bool CSkeletonInstance::SetBoneState(String _boneName, int _dsMap)
{
    spBone* pBone = spSkeleton_findBone(m_skeleton, _boneName);
    if (pBone == NULL)
    {
        return false;
    }

    DS_AutoMutex lock;
    CDS_Map* pMap = themaps.arr[_dsMap];
    if (pMap == NULL)
    {
        return false;
    }

    RValue key;
    YYSetString(&key, "x");
    MapStore* pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pBone->x = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    YYSetString(&key, "y");
    pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pBone->y = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    YYSetString(&key, "angle");
    pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pBone->rotation = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    YYSetString(&key, "xscale");
    pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pBone->scaleX = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    YYSetString(&key, "yscale");
    pFound = pMap->Find(&key);
    if (pFound != NULL)
    {
        pBone->scaleY = (float)pFound->value.val;
    }
    FREE_RValue(&key);

    return true;
}
