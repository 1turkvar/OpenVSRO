#pragma once

#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"

// The scheduler of a game object (RTTI CScheduledCallbacker<CGObjChar, M>, 0x14 bytes): member
// callbacks of T that run every fPeriod seconds of accumulated update time. The framework's
// CScheduledCallbacker (BSNet/Maintainer.h) counts milliseconds; this one counts seconds in
// floats and stores the pointer to member 8-byte aligned (24-byte entries).
template <class T>
class CScheduledCallbackerM
{
public:
    typedef void (T::*PFN_CALLBACK)();

    struct SCHEDULE
    {
        float           fElapsed;       // +00
        float           fPeriod;        // +04
        T*              pObject;        // +08
        DWORD           dw0C;           // +0C never written
        PFN_CALLBACK    pfnCallback;    // +10 the function and the this adjustment
    };

    // sub_4AB540 (__stdcall)
    CScheduledCallbackerM() {}
    // CScheduledCallbacker_CGObjChar_M::dtor (0x4AB590, deleting vf00 0x4AB880)
    virtual ~CScheduledCallbackerM() {}                                    // 0

    // sub_4AB640 (__stdcall): a period of 0 or less asserts and is added anyway.
    void Add(T* pObject, float fPeriod, PFN_CALLBACK pfnCallback)
    {
        if (fPeriod <= 0.0f)
            BSAssertFail();
        SCHEDULE s;
        s.fElapsed = 0.0f;
        s.fPeriod = fPeriod;
        s.pObject = pObject;
        s.pfnCallback = pfnCallback;
        m_vecSchedules.push_back(s);                                    // sub_4AB8A0
    }

    // sub_4AB690 (scheduler in ebx): adds the time to every entry and runs the ones that
    // reached their period (once per call, the remainder is kept).
    void Tick(float fElapsed)
    {
        if (0.0f == fElapsed)
            return;
        for (size_t i = 0; i < m_vecSchedules.size(); ++i)
        {
            SCHEDULE& s = m_vecSchedules.at(i);
            float fTime = s.fElapsed + fElapsed;
            s.fElapsed = fTime;
            if (s.fPeriod <= fTime)
            {
                s.fElapsed = fTime - s.fPeriod;
                (s.pObject->*s.pfnCallback)();
            }
        }
    }

    // sub_4AB600 (scheduler in eax): every entry is dropped.
    void Clear()
    {
        m_vecSchedules.erase(m_vecSchedules.begin(), m_vecSchedules.end());
    }

public:
    std::vector<SCHEDULE>   m_vecSchedules;     // +04
};
