#ifndef __SKELETONANIMATION_CLASS_H__
#define __SKELETONANIMATION_CLASS_H__

// ============================================================================
// Files/Animation/SkeletonAnimation_Class.h
// Declares the Spine 3.4 skeletal animation bridge classes (`CSkeletonSprite`
// and `CSkeletonInstance`) and the animation event callback.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include <spine/spine.h>
#include <spine/extension.h>

#ifndef __defined_TColor__
#define __defined_TColor__
typedef unsigned int TColor;
#endif

// ============================================================================
// Forward declarations for engine classes
// ============================================================================

class CInstance;
class CSprite;
class CDS_List;
class CSkeletonInstance;

extern bool g_bFreeingSpineSprite;

void _spAnimationCallback(spAnimationState* state, int trackIndex, spEventType type, spEvent* event, int loopCount);

// ============================================================================
// CSkeletonSprite (Files/Animation/SkeletonAnimation_Class.h:23, sizeof == 12)
// Shared Spine skeleton asset owned by a CSprite resource.
// ============================================================================

class CSkeletonSprite
{
public:
    static CInstance* ms_drawInstance;

    spSkeletonJson* m_skeletonJson;
    spSkeletonData* m_skeletonData;
    spAtlas*        m_atlas;

    void SimpleDecode(Byte* _pData, int _length);

    static void       SetDrawInstance(CInstance* _pInst) { ms_drawInstance = _pInst; }
    static CInstance* GetDrawInstance()                  { return ms_drawInstance; }

    CSkeletonSprite(char* _jsonPath);
    CSkeletonSprite(char* _pData, uint32 _jsonSize, uint32 _atlasSize, uint32 _textureSize, uint32 _atlasWidth, uint32 _atlasHeight);
    ~CSkeletonSprite();

    bool HasData();

    void Draw(String _animation, String _skin, int frame, float x, float y, float xs, float ys, float angle, TColor col, float alpha, CInstance* selfinst = NULL);
    void DrawTime(String _animation, String _skin, float time, float x, float y, float xs, float ys, float angle, TColor col, float alpha);
    void DrawFrame(CSkeletonInstance* _skelinst, String _animation, String _skin, float frame, float x, float y, float xs, float ys, float angle, TColor col, float alpha);
    void Draw(int ind, float x, float y, float xscale, float yscale, float angle, TColor color, float alpha);
    void DrawCollision(String _animation, int ind, float x, float y, float xscale, float yscale, float angle, TColor color);

    void GetAnimationList(CDS_List* _list);
    void GetSkinList(CDS_List* _list);
    void GetSlotData(CDS_List* _list);

    bool LoadFromFile(char* _fname, char* _path);

    void DrawSkeleton(spSkeleton* _skeleton, TColor color, float alpha);
    void DrawCollisionBounds(spSkeletonBounds* _skeletonBounds);
    void DrawRegion(spSlot* _slot, unsigned int col);
    void DrawMesh(spSlot* _slot, unsigned int col);
    void DrawSkinnedMesh(spSlot* _slot, unsigned int col);
};

// ============================================================================
// CSkeletonInstance (Files/Animation/SkeletonAnimation_Class.h:89, sizeof == 52)
// Per-instance Spine animation playback, attachment, bone, and collision state.
// ============================================================================

class CSkeletonInstance
{
public:
    int                   m_lastFrame;
    bool                  m_drawCollisionData;
    bool                  m_forceUpdate;
    float                 m_skeletonScale[2];
    int                   m_attachmentCount;
    spAttachment**        m_ppAttachments;
    spAtlas**             m_ppAttachmentAtlases;
    spSkeleton*           m_skeleton;
    spSkeletonBounds*     m_skeletonBounds;
    spAnimation*          m_animation;
    spAnimationState*     m_animationState;
    spAnimationStateData* m_animationStateData;
    spSkeletonData*       m_skeletonData;

    CSkeletonInstance(CSkeletonSprite* _skeletonSprite);
    CSkeletonInstance(CSkeletonInstance* _copy);
    ~CSkeletonInstance();

    int   FrameCount(int _track = 0);
    float ImageIndex(int _track = 0);
    void  SetImageIndex(int _track, float _index);

    void  EventCallback(int trackIndex, spEventType type, spEvent* event, int loopCount);

    void        SelectAnimation(const char* _name);
    void        SetAnimationMix(const char* _from, const char* _to, float _duration);
    void        SelectAnimationExt(const char* _name, int _track);
    void        SelectSkin(const char* _name);
    void        SetAttachment(const char* _slotName, const char* _attachmentName, bool _customOnly = false);
    const char* FindAttachment(const char* _slotName, const char* _attachmentName);
    void        ClearAnimation(int _track);

    void CreateAttachment(String _attachmentName, CSprite* _spr, int _ind, float _xo, float _yo, float _xs, float _ys, float _angle);
    void CloneAttachment(spAttachment* _cloneAttachment, spAtlas* _cloneAtlas);

    void SetDrawCollision(bool _draw) { m_drawCollisionData = _draw; }

    const char* GetSkin() const;
    const char* GetAnimation(int _track = 0) const;
    const char* GetAttachment(char* _slotName) const;
    double      GetDuration(char* _name) const;
    int         GetFrames(char* _name) const;

    bool ComputeBoundingBox(YYRECT* _pRect, int _ind, float _x, float _y, float _scalex, float _scaley, float _angle);
    bool GetBoundingBox(float& _minX, float& _minY, float& _maxX, float& _maxY);
    int  GetNumBoundingBoxAttachments();
    bool GetBoundingBoxAttachment(int _index, const char** _ppName, int* _pNumPoints, float* _pPoints);

    bool SkeletonCollision(int _ind, float _x, float _y, float _scalex, float _scaley, float _angle,
                           CSkeletonInstance* _skel, int _ind2, float _x2, float _y2, float _scale2x, float _scale2y, float _angle2);
    bool SpriteCollision(int _ind, float _x, float _y, float _scalex, float _scaley, float _angle,
                         CSprite* _spr, YYRECT* _bb2, int _ind2, float _x2, float _y2, float _scale2x, float _scale2y, float _angle2);
    bool PointCollision(int _ind, float _x, float _y, float _scalex, float _scaley, float _angle, float _x1, float _y1);
    bool LineCollision(int _ind, float _x, float _y, float _scalex, float _scaley, float _angle, float _x1, float _y1, float _x2, float _y2);
    bool RectangleCollision(int _ind, float _x, float _y, float _scalex, float _scaley, float _angle, float _x1, float _y1, float _x2, float _y2);
    bool EllipseCollision(int _ind, float _x, float _y, float _scalex, float _scaley, float _angle, YYRECT* _rr);

    bool GetBoneData(String _boneName, int _dsMap);
    bool SetBoneData(String _boneName, int _dsMap);
    bool GetBoneState(String _boneName, int _dsMap);
    bool SetBoneState(String _boneName, int _dsMap);

    void SetAnimationTransform(int _ind, float _x, float _y, float _scalex, float _scaley, float _angle, CInstance* _pEventInstance = NULL);
    void SetAnimationTransformTime(float _time, float _x, float _y, float _scalex, float _scaley, float _angle);

    void SetupSkeletonData(spSkeletonData* _skeletonData);
    void StoreAttachment(spAttachment* _attachment, spAtlas* _atlas);
    void CreateAttachment(String _attachmentName, String _sprName, int16 tp, int width, int height,
                          float u, float v, float u2, float v2,
                          float _xo, float _yo, float _xs, float _ys, float _angle);
};

#endif // __SKELETONANIMATION_CLASS_H__
