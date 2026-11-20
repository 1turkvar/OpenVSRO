#pragma once

#include <windows.h>
#include <list>
#include <map>

#include "BSLib/ChunkAllocator.h"

class CGObjChar;
class CParam;

// GParamKeeper.cpp: the parameters of a character (CParamKeeper, a member of CGObjChar at
// +0x1EC). A parameter (CParam) has a value computed from its base value and up to four
// categories of modifiers (CParamElementCategory); every modifier is a value under a key (the
// source that set it). A parameter can be linked to other parameters: its value is then set as
// a modifier of the linked ones, under the source parameter as the key. The value is clamped to
// the minimum / maximum of its definition (g_aParamDef, 0xC64110).

// ---------------------------------------------------------------------------------------------
// The parameter definitions (0xC64110, 20 bytes each, ended by ID 0xFFFF). sub_4B3960 puts
// them into g_mapParamDef by ID; CParamKeeper::GetParam initializes a new parameter from them.

struct PARAM_DEF
{
    WORD    wID;            // +00
    int     nMin;           // +04
    int     nMax;           // +08
    int     nBase;          // +0C
    int     nNeutral;       // +10 a modifier with this value is not set (CParam::SetModifier)
};

C_ASSERT(sizeof(PARAM_DEF) == 0x14);

typedef std::map<WORD, const PARAM_DEF*> ParamDefMap;

// 0xC64110
extern const PARAM_DEF g_aParamDef[];
// 0xCD3110 (dynamic initializer sub_4B3F70, atexit sub_4B3FE0)
extern ParamDefMap g_mapParamDef;

// The modifier categories: how CParamElementCategory::Calc sums its modifiers and how
// CParam::Calc combines the four results.
enum
{
    PARAM_CATEGORY_BASE         = 0,    // the sum replaces the base value
    PARAM_CATEGORY_RATE         = 1,    // percent added to the base value
    PARAM_CATEGORY_MULTIPLY     = 2,    // product of (1 + value / 100)
    PARAM_CATEGORY_PERCENT      = 3,    // product of value / 100, starting at 100
    PARAM_CATEGORY_COUNT        = 4,
};

// The parameters whose removal notifies the owner (slot 314) unless the key is 6.
enum
{
    PARAM_ID_17 = 0x17,
    PARAM_ID_18 = 0x18,
    PARAM_ID_MAX = 0x200,
};

// ---------------------------------------------------------------------------------------------
// CParamElementCategory (vftable 0xAECEB8, 0x20 bytes): the modifiers of one category of a
// parameter. Pooled (s_Pool).

// A modifier: its key once more and its value (map node +0x10).
struct PARAM_ELEMENT
{
    DWORD   dwKey;          // +00
    float   fValue;         // +04
};

typedef std::map<DWORD, PARAM_ELEMENT> ParamElementMap;

class CParamElementCategory
{
public:
    // sub_4B60A0 (pool block constructor of sub_4B5A10): the map only.
    CParamElementCategory()
    {
    }
    // sub_4B5120 (not virtual: the vftable has the one slot)
    ~CParamElementCategory()
    {
    }

    // CParamElementCategory::vf00 (0x4B2C80): back to the pool when in use, else logged.
    virtual void Release();                                                 // 0

    // sub_4B2C50 (__thiscall, ecx unused): a category from the pool, marked in use.
    static CParamElementCategory* Create();
    // sub_4B2C60 (pointer in esi): releases the category when it is in use and clears the
    // pointer.
    static void Destroy(CParamElementCategory** ppCategory);

    // sub_4B2D10 (kind in eax, category in esi): asserts an empty map.
    void Init(int nKind);
    // sub_4B2D60 (__stdcall): sets the modifier of the key.
    void Set(DWORD dwKey, float fValue);
    // sub_4B2E00 (category in edi): drops the modifier of the key; 0 when there is none, else
    // the kind + 1 (BYTE).
    BYTE Remove(DWORD dwKey);
    // sub_4B2E60 (category in esi): the sum of the modifiers by the kind, cached until the
    // next change.
    float Calc();
    // sub_4B30D0 (category in eax): the modifier of the key, 0 when there is none.
    float Get(DWORD dwKey);

public:
    bool            m_bInUse;       // +04
    int             m_nKind;        // +08 PARAM_CATEGORY_*
    ParamElementMap m_mapElement;   // +0C
    BYTE            m_bDirty;       // +18
    float           m_fValue;       // +1C

    // 0xCD3120 (dynamic initializer sub_4B4150, "CParamElementCategory", 500 per block; atexit
    // sub_4B4210).
    static CChunkAllocatorST<CParamElementCategory> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CParamElementCategory, m_bInUse) == 0x04);
C_ASSERT(FIELD_OFFSET(CParamElementCategory, m_nKind) == 0x08);
C_ASSERT(FIELD_OFFSET(CParamElementCategory, m_mapElement) == 0x0C);
C_ASSERT(FIELD_OFFSET(CParamElementCategory, m_bDirty) == 0x18);
C_ASSERT(FIELD_OFFSET(CParamElementCategory, m_fValue) == 0x1C);
C_ASSERT(sizeof(CParamElementCategory) == 0x20);
C_ASSERT(FIELD_OFFSET(CChunkAllocatorST<CParamElementCategory>, m_strName) == 0x40);

// ---------------------------------------------------------------------------------------------
// CParam (vftable 0xAECEC0, 0x3C bytes): one parameter. Pooled (s_Pool).

// A link of a parameter: the category the value goes to in the linked parameter (map node
// +0x10).
struct PARAM_LINK
{
    int     nKind;          // +00
    DWORD   dw04;           // +04 always 0
    CParam* pTarget;        // +08 the key once more
};

typedef std::map<CParam*, PARAM_LINK> ParamLinkMap;

class CParam
{
public:
    // sub_4B6100 (pool block constructor of sub_4B5D30): the map only; Init sets the rest.
    CParam()
    {
    }
    // sub_4B5170 (not virtual: the vftable has the one slot)
    ~CParam()
    {
    }

    // CParam::vf00 (0x4B2CE0): back to the pool when in use, else logged.
    virtual void Release();                                                 // 0

    // sub_4B2CB0 (__thiscall, ecx unused): a parameter from the pool, marked in use.
    static CParam* Create();
    // sub_4B2CC0 (pointer in esi): releases the parameter when it is in use and clears the
    // pointer.
    static void Destroy(CParam** ppParam);

    // sub_4B2F40 (parameter in eax, ID in dx): the definition, no categories.
    void Init(WORD wID, float fMin, float fMax, float fBase, float fNeutral);
    // sub_4B2F80 (__stdcall): the categories go back to the pool, the ID and the links are
    // cleared.
    void Reset();
    // sub_4B3000 (__thiscall): sets the modifier of the key in the category (created when
    // needed) and passes the new value to the links; nothing for the neutral value.
    void SetModifier(int nKind, DWORD dwKey, float fValue);
    // sub_4B3060 (parameter in eax): links pTarget (category nKind) once.
    void AddLink(CParam* pTarget, int nKind);
    // sub_4B3130 (parameter in ebx): the value goes to every linked parameter.
    void UpdateLinks();
    // sub_4B31A0 (__stdcall): drops the modifiers of the key from every category; nonzero when
    // one was dropped (then the links are updated when there are any).
    BYTE Remove(DWORD dwKey);
    // sub_4B3210 (parameter in ebx): recomputes the value when dirty and clamps it.
    void Calc();
    // sub_4B33A0 (parameter in eax): the value (recomputed when dirty).
    float GetValue()
    {
        if (m_bDirty)
            Calc();
        return m_fValue;
    }
    // sub_4B33C0 (parameter in eax, key in ecx): the modifier of the key in the base category,
    // 0 without one.
    float GetBaseModifier(DWORD dwKey);

public:
    bool                    m_bInUse;                           // +04
    CParamElementCategory*  m_apCategory[PARAM_CATEGORY_COUNT]; // +08
    WORD                    m_wID;                              // +18
    BYTE                    m_bDirty;                           // +1A
    float                   m_fValue;                           // +1C
    float                   m_fMin;                             // +20
    float                   m_fMax;                             // +24
    float                   m_fBase;                            // +28
    float                   m_fNeutral;                         // +2C
    ParamLinkMap            m_mapLink;                          // +30

    // 0xCD3180 (dynamic initializer sub_4B43D0, "CParam", 500 per block; atexit sub_4B4490).
    static CChunkAllocatorST<CParam> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CParam, m_apCategory) == 0x08);
C_ASSERT(FIELD_OFFSET(CParam, m_wID) == 0x18);
C_ASSERT(FIELD_OFFSET(CParam, m_bDirty) == 0x1A);
C_ASSERT(FIELD_OFFSET(CParam, m_fValue) == 0x1C);
C_ASSERT(FIELD_OFFSET(CParam, m_fNeutral) == 0x2C);
C_ASSERT(FIELD_OFFSET(CParam, m_mapLink) == 0x30);
C_ASSERT(sizeof(CParam) == 0x3C);

// ---------------------------------------------------------------------------------------------
// CParamKeeper (0x814 bytes, CGObjChar +0x1EC): the parameters of a character by ID and in the
// order they were made.

typedef std::list<CParam*> ParamList;

class CParamKeeper
{
public:
    // sub_4B33E0 (__stdcall): the list, then the table is cleared.
    CParamKeeper();
    // sub_4A6640 (__stdcall; CGObjChar::dtor): Reset, then the list.
    ~CParamKeeper()
    {
        Reset();
    }

    // sub_4B3450 (keeper in eax, owner in ecx; CGObjChar::vf212): TRUE.
    BYTE Init(CGObjChar* pOwner)
    {
        m_bDirty = 0;
        m_pOwner = pOwner;
        return TRUE;
    }
    // sub_4B3460 (__stdcall; CGObjChar::vf214): every parameter goes back to the pool.
    void Reset();
    // sub_4B3510 (ID in edi, keeper in esi): sets the modifier of the parameter.
    void Set(WORD wID, int nKind, DWORD dwKey, float fValue);
    // sub_4B3540 (IDs in bx / di, keeper in esi; CGObjPC::vf346): links the second parameter to
    // the first.
    void Link(WORD wID, WORD wTargetID, int nKind);
    // sub_4B3570 (keeper in edi): drops the modifiers of the key from the parameter (asserted
    // below 0x200 and present) and notifies the owner.
    void Remove(WORD wID, DWORD dwKey);
    // sub_4B3600 (__stdcall): drops the modifiers of the key from every parameter.
    void RemoveFromAll(DWORD dwKey);
    // sub_4B3660 (__stdcall): the same, then notifies the owner once.
    void RemoveFromAllAndNotify(DWORD dwKey);
    // sub_4B3740 (ID in ax, keeper in edi): the value of the parameter (made when needed).
    float GetValue(WORD wID);
    // sub_4B3780 (__stdcall): recomputes every parameter when dirty; NULL entries are logged
    // and dropped.
    void Update();
    // sub_4B3830 (ID in ax, keeper in ecx): the base modifier of the key, 0 without the
    // parameter.
    float GetBaseModifier(WORD wID, DWORD dwKey);
    // sub_4B3850 (keeper in eax): makes the parameter of the ID from its definition when it is
    // not there yet; asserts an unknown ID or a failed allocation.
    void GetParam(WORD wID);

public:
    CGObjChar*  m_pOwner;                   // +000
    CParam*     m_apParam[PARAM_ID_MAX];    // +004
    ParamList   m_listParam;                // +804
    BYTE        m_bDirty;                   // +810
};

C_ASSERT(FIELD_OFFSET(CParamKeeper, m_apParam) == 0x004);
C_ASSERT(FIELD_OFFSET(CParamKeeper, m_listParam) == 0x804);
C_ASSERT(FIELD_OFFSET(CParamKeeper, m_bDirty) == 0x810);
C_ASSERT(sizeof(CParamKeeper) == 0x814);

// The register-convention entry points the other parts call (the block is CGObjChar +0x1EC).
// sub_4B3570 (block in edi): drops the modifier of the parameter (asserted below 0x200).
void ParamBlock_Remove(void* pBlock, WORD wParam, int nKind);
// sub_4B3740: GObjChar_GetRefParam, declared in GObjExtern.h.

// sub_4B3510 (ID in edi, keeper in esi; GItemEquip.cpp, GCharAbnormalStatusMgr.cpp): an entry
// of the parameter keeper (nMode 0 .. 3; pSource the key: the item, NULL or a small constant).
void ParamKeeper_SetEntry(int nID, void* pKeeper, int nMode, void* pSource, float fValue);
// sub_4B3830 (ID in ax, keeper in ecx; CParamKeeper::GetBaseModifier): the base modifier of
// the key, 0 without the parameter.
float ParamKeeper_GetBaseModifier(WORD wID, BYTE* pKeeper, void* pKey);

// ---------------------------------------------------------------------------------------------
// Provided by GS34 .. GS37 (CGObjChar): the calls of the keeper into its owner.

void GObjChar_UpdateSpeed(CGObjChar* pChar);                                // +0x4E8
void GObjChar_SendCharStats(CGObjChar* pChar);                              // +0x538
