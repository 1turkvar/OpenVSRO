#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LMap

// CEEBlend<T, B> (RTTI .?AV?$CEEBlend@...; 1-slot vftable = the deleting destructor; sizeof 0x18). A
// key-framed curve of the effect parameters (the scale and diffuse graphs of CEFCScaleGraph /
// CEFCDiffuseGraph, SEEParameter<CEEBlend<..>>): values keyed by time in [m_fMinTime, m_fMaxTime],
// evaluated by blending the two keys around a time with the policy B. Instantiations: <Vector,
// defblend<Vector>> (Vector = D3DXVECTOR3 here), <float, defblend<float>>, <unsigned char,
// defblend<unsigned char>>, <unsigned long, diffuseblend> (deleting destructors 0xC9E4B0 / 0xCC03B0 /
// 0xCC0410 / 0xC9D6F0).
template <class T, class B>
class CEEBlend
{
public:
    typedef typename LMap<float, T>::Type KeyMap;

    CEEBlend()
        : m_fMinTime(0.0f), m_fMaxTime(0.0f)
    {
    }

    virtual ~CEEBlend()
    {
    }

    // 0xC89140 (Vector): the value at fTime into *pOut: the first key before m_fMinTime, the last one
    // from m_fMaxTime on, a key's own value at its time, else the blend of the two keys around fTime
    // (weighted by the distance to the other key). false when there is no key (or no key after
    // fTime inside the range).
    bool Evaluate(float fTime, T* pOut) const
    {
        if (m_keys.empty())
            return false;
        if (fTime < m_fMinTime)
        {
            *pOut = m_keys.begin()->second;
            return true;
        }
        if (fTime >= m_fMaxTime)
        {
            *pOut = m_keys.rbegin()->second;
            return true;
        }

        typename KeyMap::const_iterator itPrev = m_keys.begin();
        for (typename KeyMap::const_iterator it = m_keys.begin(); it != m_keys.end(); itPrev = it, ++it)
        {
            if (fTime == itPrev->first)
            {
                *pOut = itPrev->second;
                return true;
            }
            if (fTime < it->first)
            {
                // (On the first pass itPrev == it: m_fMinTime is the time of the first key, so fTime is
                // never below it there.)
                float fSpan = it->first - itPrev->first;
                *pOut = B::Blend(itPrev->second, it->second, (it->first - fTime) / fSpan,
                                 (fTime - itPrev->first) / fSpan);
                return true;
            }
        }
        return false;
    }

public:
    float   m_fMinTime;     // +0x04 the time of the first key
    float   m_fMaxTime;     // +0x08 the time of the last key
    KeyMap  m_keys;         // +0x0C
};
