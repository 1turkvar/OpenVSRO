#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LVector<T>::Type (the real pooled vector, 0x10 control block)

// CCameraWorking (vftable 0xD81A90, sole slot the virtual dtor; object extent 0x118, allocated with a
// plain operator new) — a camera keyframe animator. It holds one position track and four scalar tracks
// (three of them angle channels, the fourth a distance/FOV channel). Each track is a Catmull-Rom spline
// over its own pooled key vector; Evaluate samples a track at a time value, remembering the last segment.
//
// The three spline helpers are free C functions in the binary (still unported, index kind "free"); they
// are leaf float math, declared here as typed cdecl externs and stored in each track's function pointers.

// vec3 Catmull-Rom sampler: out = spline(p0,p1,p2,p3) at t in [0,1]; the first arg (the track) is unused.
float* sub_4E0920(void* pTrack, float t, float* pOut,
                  float* p0, float* p1, float* p2, float* p3);   // 0x4E0920 (CatmullRom, vec3)
// scalar Catmull-Rom sampler, same shape into a single float.
float* sub_4DF7D0(void* pTrack, float t, float* pOut,
                  float* p0, float* p1, float* p2, float* p3);   // 0x4DF7D0 (CatmullRom, scalar)
// angle pre-processor: unwraps the 4 control-point angles in place so interpolation takes the short arc.
void   sub_4DEEE0(float* p0, float* p1, float* p2, float* p3);   // 0x4DEEE0 (UnwrapAngleKeys)

typedef float* (*PFN_CamKeyInterp)(void* pTrack, float t, float* pOut,
                                   float* p0, float* p1, float* p2, float* p3);
typedef void   (*PFN_CamKeyPrepare)(float* p0, float* p1, float* p2, float* p3);

// One position keyframe (0x10): a point plus its time.
struct SPosKey
{
    float x, y, z;   // +0x00
    float time;      // +0x0C
};

// One scalar keyframe (0x08): a value plus its time.
struct SScalarKey
{
    float value;     // +0x00
    float time;      // +0x04
};

// Position track (0x34): a vec3 Catmull-Rom spline over a vector of SPosKey.
struct SCameraVecTrack
{
    // 0x4E6A40 / init 0x4E62D0: empty keys, pfnPrepare none, pfnInterpolate = the vec3 sampler.
    SCameraVecTrack();

    // 0x4E55E0: sample the spline at time t (clamped to the first/last key outside the range). Returns a
    // pointer to the cached result[3].
    const float* Evaluate(float t);

    // 0x4E4530: evaluate one segment (seg = the left key index), optionally running pfnPrepare on copies
    // of the 4 control points first. Writes result[3]; returns it.
    const float* EvaluateSegment(float alpha, int seg);

    // 0x4E6040 (index name InsertVec3Key): insert the key (pPosition, t) before the first key later than
    // t (keys of equal time keep their order). Returns its index.
    int InsertKey(float t, const float* pPosition);

    float                    m_initMinusOne;   // +0x00  = -1.0f (set by ctor; not read in dumped code)
    float                    m_initZero0;      // +0x04
    float                    m_initZero1;      // +0x08
    PFN_CamKeyPrepare        pfnPrepare;       // +0x0C  0, or the angle unwrapper on angle tracks
    PFN_CamKeyInterp         pfnInterpolate;   // +0x10  the spline sampler
    LVector<SPosKey>::Type   keys;             // +0x14  keyframes
    int                      cursor;           // +0x24  last matched key index (search hint)
    float                    result[3];        // +0x28  last evaluated position
};

// Scalar track (0x2C): a scalar Catmull-Rom spline over a vector of SScalarKey.
struct SCameraScalarTrack
{
    // 0x4E6AB0 / init 0x4E6320: empty keys, pfnPrepare none, pfnInterpolate = the scalar sampler.
    SCameraScalarTrack();

    // 0x4E5770: sample the spline at time t (clamped outside the range). Returns a pointer to result.
    const float* Evaluate(float t);

    // 0x4E4770: evaluate one segment (seg = the left key index), optionally running pfnPrepare first.
    const float* EvaluateSegment(float alpha, int seg);

    // 0x4E6170 (index name InsertFloatKey): insert the key (*pValue, t) before the first key later than
    // t. Returns its index.
    int InsertKey(float t, const float* pValue);

    float                      m_initMinusOne;   // +0x00  = -1.0f
    float                      m_initZero0;      // +0x04
    float                      m_initZero1;      // +0x08
    PFN_CamKeyPrepare          pfnPrepare;       // +0x0C
    PFN_CamKeyInterp           pfnInterpolate;   // +0x10
    LVector<SScalarKey>::Type  keys;             // +0x14
    int                        cursor;           // +0x24
    float                      result;           // +0x28
};

class CCameraWorking
{
public:
    // 0x4E6C40: build the five tracks, set the angle unwrapper on scalar tracks 0..2, then Reset().
    CCameraWorking();

    // 0x4E6D10 (sole vftable slot via the scalar deleting dtor 0x4E6E10): the key vectors tear down.
    virtual ~CCameraWorking();

    // 0x4E6630: clear every track's keys and reset the sampled state (region ids are left untouched).
    void Reset();

    // 0x7834E0: shift every position keyframe by an offset (the sampled pos is not updated until the next
    // Advance). Caller: CGInterface::OffsetCameraPosition.
    void OffsetPositions(const float* offset);

    // 0x4E67B0 (index name AddCameraKey): a key of all five tracks at fTime (pTrack: pitch, yaw, roll,
    // distance); the duration becomes the last key time of track 0. The first position key also sets
    // the sampled state. Returns the position key's index.
    int AddKey(float fTime, const float* pPosition, const float* pTrack);
    // 0x4E5BF0 (index name UpdateCameraPath): advance the time by fSeconds (wrapping when looping, else
    // stopping at the duration) and sample every track; the position is then carried into the region it
    // lies in (regionId) when the base region is a field region.
    void Advance(float fSeconds);

public:
    SCameraVecTrack    posTrack;         // +0x04
    SCameraScalarTrack scalarTrack[4];   // +0x38 / 0x64 / 0x90 / 0xBC
    float              curTime;          // +0xE8
    BYTE               loop;             // +0xEC
    float              duration;         // +0xF0
    WORD               baseRegionId;     // +0xF4
    float              pos[3];           // +0xF8  sampled position
    float              trackValue[4];    // +0x104 sampled scalar channels (default {0,0,0,10})
    WORD               regionId;         // +0x114 low byte = x sector, high byte = z sector
};

C_ASSERT(sizeof(SPosKey)             == 0x10);
C_ASSERT(offsetof(SPosKey, time)     == 0x0C);
C_ASSERT(sizeof(SScalarKey)          == 0x08);
C_ASSERT(offsetof(SScalarKey, time)  == 0x04);
C_ASSERT(offsetof(SCameraVecTrack, pfnPrepare)     == 0x0C);
C_ASSERT(offsetof(SCameraVecTrack, keys)           == 0x14);
C_ASSERT(offsetof(SCameraVecTrack, cursor)         == 0x24);
C_ASSERT(offsetof(SCameraVecTrack, result)         == 0x28);
C_ASSERT(sizeof(SCameraVecTrack)                   == 0x34);
C_ASSERT(offsetof(SCameraScalarTrack, keys)        == 0x14);
C_ASSERT(offsetof(SCameraScalarTrack, cursor)      == 0x24);
C_ASSERT(offsetof(SCameraScalarTrack, result)      == 0x28);
C_ASSERT(sizeof(SCameraScalarTrack)                == 0x2C);
C_ASSERT(offsetof(CCameraWorking, posTrack)     == 0x04);
C_ASSERT(offsetof(CCameraWorking, scalarTrack)  == 0x38);
C_ASSERT(offsetof(CCameraWorking, curTime)      == 0xE8);
C_ASSERT(offsetof(CCameraWorking, loop)         == 0xEC);
C_ASSERT(offsetof(CCameraWorking, duration)     == 0xF0);
C_ASSERT(offsetof(CCameraWorking, baseRegionId) == 0xF4);
C_ASSERT(offsetof(CCameraWorking, pos)          == 0xF8);
C_ASSERT(offsetof(CCameraWorking, trackValue)   == 0x104);
C_ASSERT(offsetof(CCameraWorking, regionId)     == 0x114);
C_ASSERT(sizeof(CCameraWorking)                 == 0x118);
