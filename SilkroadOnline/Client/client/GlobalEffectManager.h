#pragma once

// GlobalEffectManager.h: CGlobalEffectManager (RTTI .?AVCGlobalEffectManager@@, vftable 0xDE7B4C,
// 1 slot), size 0x40, source GlobalEffectManager.cpp (the path of its assert helper 0xA7B2F0). The
// one instance is the static object g_GlobalEffectManager (0x0110AF80). Its two containers use the
// client's two pools: the set allocates its 0x14-byte nodes from the unlocked pool
// (std::allocator_nonthread, 0x402AE0), the hash_map's list nodes (0x24: key + wide string) and
// bucket vector from the locked one (the client's std::allocator, 0x406700 / 0x40F7B0), its wide
// strings again from the unlocked one. Member names ours; the key types are only known to be 4
// bytes wide (DWORD here).
//
// The effect tables themselves are file-scope containers of GlobalEffectManager.cpp
// (0x0110AB30..0x0110ACB0); the member functions below fill, search and clear them (they do not
// use `this` except LoadSkillEffectTables, which sets m_bAniSet2).

#include <windows.h>
#include <d3dx9math.h>              // D3DXVECTOR3

#include <functional>
#include <hash_map>
#include <set>

#include "BSLib/PoolStl.h"          // LWString, std::allocator_nonthread

class CStringProcessW;
struct SCharLodData;
struct SObjectDefinition;

class CGlobalEffectManager
{
public:
    typedef std::set<DWORD, std::less<DWORD>, std::allocator_nonthread<DWORD> > IDSet;
    typedef stdext::hash_map<DWORD, LWString> NameMap;

    // 0xA9F220: both containers, then m_bAniSet2 = 0 and m_fValue = -2.0f.
    CGlobalEffectManager();
    // 0xA9EA70 (scalar deleting dtor 0xA9F2C0): the set is cleared first, then the members'
    // destructors run.
    virtual ~CGlobalEffectManager();                                            // 0

    // 0xA9EB60 (CGame::LoadGameData): textdata\skilleffect.txt of Media.pk2: the rows of each
    // "#section" (characterInfo, light, skillaniset / skillaniset2, skilleffectset, env) go to their
    // readers, then the tables are finalised and the hit-count textures loaded.
    void LoadSkillEffectTables();
    // 0xA9F2E0 (CGame::LoadGameData): resinfo\itemoption.txt (an option number per item code name,
    // passed on to the weapons / shields sharing that item's OrgObjCodeName) and
    // resinfo\itemtypenumber.txt (SItemTypeNumberRecord rows per type number).
    void LoadItemOptionAndTypeNumberTables();
    // 0xAA0270 (CGame::LoadGameData: resinfo\itemrare.txt, resinfo\itemoptionefp.txt):
    // SItemOptionVariantRecord rows per item code name, shared by the weapons / shields with that
    // item's OrgObjCodeName.
    void LoadItemOptionVariantTable(const char* pszPath);
    // 0xA95D30: the character effect record of dwRefObjId; on a miss the one of pFallback's
    // dwOrgObjID, then the default record. NULL when there is no default record.
    SCharLodData* FindCharLodData(DWORD dwRefObjId, const SObjectDefinition* pFallback);

    // CGame::ShutdownGame 0x844180:
    // 0xA95A70 (index ClearGlobalModelRecords): the item option map and the type-number table.
    void ClearItemOptionTables();
    // 0xA95BB0 (index ClearGlobalAnimationRecords): the option variant tables.
    void ClearItemOptionVariantTables();
    // 0xA991C0 (index ClearGlobalVisualAssets): the tables of skilleffect.txt, then the hit-count
    // resources and the two skill name registries.
    void ClearSkillEffectTables();

public:
    IDSet       m_setID;        // +04
    bool        m_bAniSet2;     // +10 the last "#section" was skillaniset2 (skillaniset: false)
    float       m_fValue;       // +14 -2.0f
    NameMap     m_mapName;      // +18
};

C_ASSERT(sizeof(CGlobalEffectManager::IDSet) == 0x0C);
C_ASSERT(sizeof(CGlobalEffectManager::NameMap) == 0x28);
C_ASSERT(sizeof(CGlobalEffectManager) == 0x40);

extern CGlobalEffectManager g_GlobalEffectManager;   // 0x0110AF80

// 0xA7B2F0 (index GlobalEffectManagerAssertFail): the assert of GlobalEffectManager.cpp ("LINE:%d
// <%s> <%s>": the skilleffect.txt line being read, pszExpression, the current effect name).
void GlobalEffectAssert(const char* pszExpression);

// 0xA7B330: "a,r,g,b" of the effect text as one ARGB value (the first number in the high byte).
DWORD ReadPackedEffectColor(CStringProcessW* pStr);
// 0xA7F5A0: "none" (*pvOut zeroed, FALSE) or "x,y,z" into *pvOut (TRUE).
BOOL ReadOptionalEffectVector(CStringProcessW* pStr, D3DXVECTOR3* pvOut);
