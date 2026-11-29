#pragma once

// GlobalEffectManager.h: CGlobalEffectManager (RTTI .?AVCGlobalEffectManager@@, vftable 0xDE7B4C,
// 1 slot), size 0x40, obj GEffSound.cpp. Only the constructor 0xA9F220, the destructor 0xA9EA70
// and the scalar deleting destructor 0xA9F2C0 are known; the rest of the obj belongs to other
// classes. Its two containers use the client's two pools: the set allocates its 0x14-byte nodes
// from the unlocked pool (std::allocator_nonthread, 0x402AE0), the hash_map's list nodes (0x24:
// key + wide string) and bucket vector from the locked one (the client's std::allocator,
// 0x406700 / 0x40F7B0), its wide strings again from the unlocked one. Member names ours; the key
// types are only known to be 4 bytes wide (DWORD here).

#include <windows.h>

#include <functional>
#include <hash_map>
#include <set>

#include "BSLib/PoolStl.h"          // LWString, std::allocator_nonthread

class CGlobalEffectManager
{
public:
    typedef std::set<DWORD, std::less<DWORD>, std::allocator_nonthread<DWORD> > IDSet;
    typedef stdext::hash_map<DWORD, LWString> NameMap;

    // 0xA9F220: both containers, then m_bFlag = 0 and m_fValue = -2.0f.
    CGlobalEffectManager();
    // 0xA9EA70 (scalar deleting dtor 0xA9F2C0): the set is cleared first, then the members'
    // destructors run.
    virtual ~CGlobalEffectManager();                                            // 0

public:
    IDSet       m_setID;        // +04
    bool        m_bFlag;        // +10
    float       m_fValue;       // +14 -2.0f
    NameMap     m_mapName;      // +18
};

C_ASSERT(sizeof(CGlobalEffectManager::IDSet) == 0x0C);
C_ASSERT(sizeof(CGlobalEffectManager::NameMap) == 0x28);
C_ASSERT(sizeof(CGlobalEffectManager) == 0x40);
