#include "CCameraWorking.h"

// The time epsilon below which a segment is treated as zero-length (float constant 1e-4, as in 0x4E55E0
// / 0x4E5770); written as the exact widened value the binary compares against.
static const float kTimeEpsilon = 0.00009999999747378752f;
// The side of a region in world units (Advance carries the position across the region edges).
static const float kRegionSize = 1920.0f;

// ---------------- SCameraVecTrack ----------------

// 0x4E6A40 / init 0x4E62D0
SCameraVecTrack::SCameraVecTrack()
    : m_initMinusOne(-1.0f),
      m_initZero0(0.0f),
      m_initZero1(0.0f),
      pfnPrepare(0),
      pfnInterpolate(sub_4E0920),   // vec3 Catmull-Rom (the default when the ctor arg is null)
      cursor(0)
{
    result[0] = result[1] = result[2] = 0.0f;
}

// 0x4E55E0
const float* SCameraVecTrack::Evaluate(float t)
{
    const int n = (int)keys.size();
    // Verified from the binary: the cursor is rewound whenever the key count is >= it (i.e. almost
    // always), so in practice the search restarts at 0 each call. Kept faithful.
    if ( n >= cursor || cursor < 0 )
        cursor = 0;
    if ( cursor > 0 && keys[cursor - 1].time > t )
        cursor = 0;

    int i = cursor;
    if ( i >= n )   // at/after the end -> clamp to the last key
    {
        const SPosKey& last = keys[n - 1];
        result[0] = last.x; result[1] = last.y; result[2] = last.z;
        return result;
    }
    for ( ;; )
    {
        if ( keys[i].time >= t )
            break;
        if ( ++i >= n )   // t is past the last key -> clamp to the last key
        {
            const SPosKey& last = keys[n - 1];
            result[0] = last.x; result[1] = last.y; result[2] = last.z;
            return result;
        }
    }
    cursor = i;
    if ( i == 0 )   // t is before the first key -> clamp to the first key
    {
        const SPosKey& first = keys[0];
        result[0] = first.x; result[1] = first.y; result[2] = first.z;
        return result;
    }

    const SPosKey& prev = keys[i - 1];
    const float span  = keys[i].time - prev.time;
    const float alpha = ( span <= kTimeEpsilon ) ? 0.0f : ( t - prev.time ) / span;
    return EvaluateSegment(alpha, i - 1);
}

// 0x4E4530
const float* SCameraVecTrack::EvaluateSegment(float alpha, int seg)
{
    const int n = (int)keys.size();
    if ( seg < 0 )              // before the first segment -> clamp to the first key
    {
        const SPosKey& k = keys[0];
        result[0] = k.x; result[1] = k.y; result[2] = k.z;
        return result;
    }
    if ( seg >= n - 1 )         // past the last segment -> clamp to the last key
    {
        const SPosKey& k = keys[n - 1];
        result[0] = k.x; result[1] = k.y; result[2] = k.z;
        return result;
    }

    // Catmull-Rom neighbourhood around the segment [seg, seg+1], clamped at the ends.
    SPosKey& p0 = keys[seg > 0 ? seg - 1 : 0];
    SPosKey& p1 = keys[seg];
    SPosKey& p2 = keys[seg + 1];
    SPosKey& p3 = keys[(seg == n - 2) ? seg + 1 : seg + 2];

    if ( pfnPrepare )
    {
        // Angle tracks: unwrap copies of the control points before interpolating (the keys stay intact).
        float c0[3] = { p0.x, p0.y, p0.z };
        float c1[3] = { p1.x, p1.y, p1.z };
        float c2[3] = { p2.x, p2.y, p2.z };
        float c3[3] = { p3.x, p3.y, p3.z };
        pfnPrepare(c0, c1, c2, c3);
        pfnInterpolate(this, alpha, result, c0, c1, c2, c3);
    }
    else
    {
        pfnInterpolate(this, alpha, result,
                       (float*)&p0, (float*)&p1, (float*)&p2, (float*)&p3);
    }
    return result;
}

// 0x4E6040
int SCameraVecTrack::InsertKey(float t, const float* pPosition)
{
    SPosKey key;
    key.x = pPosition[0];
    key.y = pPosition[1];
    key.z = pPosition[2];
    key.time = t;
    int nIndex = 0;
    LVector<SPosKey>::Type::iterator it = keys.begin();
    for ( ; it != keys.end(); ++it, ++nIndex )
    {
        if ( it->time - t > 0.0f )
            break;
    }
    keys.insert(it, key);
    return nIndex;
}

// ---------------- SCameraScalarTrack ----------------

// 0x4E6AB0 / init 0x4E6320
SCameraScalarTrack::SCameraScalarTrack()
    : m_initMinusOne(-1.0f),
      m_initZero0(0.0f),
      m_initZero1(0.0f),
      pfnPrepare(0),
      pfnInterpolate(sub_4DF7D0),   // scalar Catmull-Rom
      cursor(0),
      result(0.0f)
{
}

// 0x4E5770
const float* SCameraScalarTrack::Evaluate(float t)
{
    const int n = (int)keys.size();
    if ( n >= cursor || cursor < 0 )
        cursor = 0;
    if ( cursor > 0 && keys[cursor - 1].time > t )
        cursor = 0;

    int i = cursor;
    if ( i >= n )
    {
        result = keys[n - 1].value;
        return &result;
    }
    for ( ;; )
    {
        if ( keys[i].time >= t )
            break;
        if ( ++i >= n )
        {
            result = keys[n - 1].value;
            return &result;
        }
    }
    cursor = i;
    if ( i == 0 )
    {
        result = keys[0].value;
        return &result;
    }

    const SScalarKey& prev = keys[i - 1];
    const float span  = keys[i].time - prev.time;
    const float alpha = ( span <= kTimeEpsilon ) ? 0.0f : ( t - prev.time ) / span;
    return EvaluateSegment(alpha, i - 1);
}

// 0x4E4770
const float* SCameraScalarTrack::EvaluateSegment(float alpha, int seg)
{
    const int n = (int)keys.size();
    if ( seg < 0 )
    {
        result = keys[0].value;
        return &result;
    }
    if ( seg >= n - 1 )
    {
        result = keys[n - 1].value;
        return &result;
    }

    SScalarKey& p0 = keys[seg > 0 ? seg - 1 : 0];
    SScalarKey& p1 = keys[seg];
    SScalarKey& p2 = keys[seg + 1];
    SScalarKey& p3 = keys[(seg == n - 2) ? seg + 1 : seg + 2];

    if ( pfnPrepare )
    {
        float c0 = p0.value, c1 = p1.value, c2 = p2.value, c3 = p3.value;
        pfnPrepare(&c0, &c1, &c2, &c3);
        pfnInterpolate(this, alpha, &result, &c0, &c1, &c2, &c3);
    }
    else
    {
        pfnInterpolate(this, alpha, &result,
                       &p0.value, &p1.value, &p2.value, &p3.value);
    }
    return &result;
}

// 0x4E6170
int SCameraScalarTrack::InsertKey(float t, const float* pValue)
{
    SScalarKey key;
    key.value = *pValue;
    key.time = t;
    int nIndex = 0;
    LVector<SScalarKey>::Type::iterator it = keys.begin();
    for ( ; it != keys.end(); ++it, ++nIndex )
    {
        if ( it->time - t > 0.0f )
            break;
    }
    keys.insert(it, key);
    return nIndex;
}

// ---------------- CCameraWorking ----------------

// 0x4E6C40
CCameraWorking::CCameraWorking()
{
    // The three angle channels (0..2) get the short-arc unwrapper; channel 3 (distance/FOV) does not.
    scalarTrack[0].pfnPrepare = sub_4DEEE0;
    scalarTrack[1].pfnPrepare = sub_4DEEE0;
    scalarTrack[2].pfnPrepare = sub_4DEEE0;
    baseRegionId = 0;
    regionId     = 0;
    Reset();
}

// 0x4E6D10 (scalar deleting dtor 0x4E6E10)
CCameraWorking::~CCameraWorking()
{
    // The five key vectors tear themselves down (pool-free their storage).
}

// 0x4E6630
void CCameraWorking::Reset()
{
    posTrack.keys.clear();   // erase(begin,end): drops the keys, keeps the capacity
    posTrack.cursor = 0;
    for ( int i = 0; i < 4; ++i )
    {
        scalarTrack[i].keys.clear();
        scalarTrack[i].cursor = 0;
    }
    pos[0] = pos[1] = pos[2] = 0.0f;
    trackValue[0] = trackValue[1] = trackValue[2] = 0.0f;
    trackValue[3] = 10.0f;
    curTime  = 0.0f;
    loop     = 0;
    duration = 0.0f;
    // baseRegionId and regionId are intentionally left untouched.
}

// 0x7834E0
void CCameraWorking::OffsetPositions(const float* offset)
{
    for ( LVector<SPosKey>::Type::iterator it = posTrack.keys.begin();
          it != posTrack.keys.end(); ++it )
    {
        it->x += offset[0];
        it->y += offset[1];
        it->z += offset[2];
    }
}

// 0x4E67B0
int CCameraWorking::AddKey(float fTime, const float* pPosition, const float* pTrack)
{
    for ( int i = 0; i < 4; ++i )
        scalarTrack[i].InsertKey(fTime, &pTrack[i]);
    duration = scalarTrack[0].keys.empty() ? 0.0f : scalarTrack[0].keys.back().time;
    if ( posTrack.keys.empty() )
    {
        pos[0] = pPosition[0];
        pos[1] = pPosition[1];
        pos[2] = pPosition[2];
        for ( int i = 0; i < 4; ++i )
            trackValue[i] = pTrack[i];
    }
    return posTrack.InsertKey(fTime, pPosition);
}

// 0x4E5BF0
void CCameraWorking::Advance(float fSeconds)
{
    curTime += fSeconds;
    if ( duration < curTime )
    {
        if ( loop )
        {
            do
                curTime -= duration;
            while ( duration < curTime );
        }
        else
        {
            curTime = duration;
        }
    }

    const float* pSampled = posTrack.Evaluate(curTime);
    pos[0] = pSampled[0];
    pos[1] = pSampled[1];
    pos[2] = pSampled[2];
    for ( int i = 0; i < 4; ++i )
        trackValue[i] = *scalarTrack[i].Evaluate(curTime);

    // Carry the position into its region (x sector in the low byte, z sector in the high byte).
    regionId = baseRegionId;
    if ( regionId && !(regionId & 0x8000) )
    {
        BYTE bySectorX = LOBYTE(regionId);
        BYTE bySectorZ = HIBYTE(regionId);
        for ( ; pos[0] >= kRegionSize; pos[0] -= kRegionSize )
            ++bySectorX;
        for ( ; pos[2] >= kRegionSize; pos[2] -= kRegionSize )
            ++bySectorZ;
        for ( ; pos[0] < 0.0f; pos[0] += kRegionSize )
            --bySectorX;
        for ( ; pos[2] < 0.0f; pos[2] += kRegionSize )
            --bySectorZ;
        regionId = MAKEWORD(bySectorX, bySectorZ);
    }
}
