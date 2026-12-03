#include "CEventGuideManagerCore.h"

#include <stdlib.h>                              // malloc / free (CRT; the original operator new maps here)

#include "gfx/gfxmainframe/StringProcessW.h"     // CStringProcessW::ReadInt / ReadToken (ported)
#include "gfx/gfxmainframe/StringSeparatorsW.h"  // STRING_SEPARATORS_W
#include "Data/RefShopLookups.h"                 // g_GlobalDataManager, SItemDataView, GetItemData (0x93F5F0)

// ---------------------------------------------------------------------------
// Foreign objects and helpers (unported; typed externs / views).
// ---------------------------------------------------------------------------

// The local player object the collectors read. Foreign class; only the fields the guide collectors
// touch are named, the rest is padding to reach the real offsets. (Same global 0xEEF5EC that other
// client files view with their own field subsets.)
struct SGuidePlayerView
{
    BYTE  _pad000[0x7C];
    WORD  wRegion;                  // +0x07C  current region (low byte = sector X, high byte = sector Y)
    BYTE  _pad07E[0x2C4 - 0x7E];
    DWORD dwFlag2C4;                // +0x2C4  character condition flag (push 3)
    BYTE  _pad2C8[0x458 - 0x2C8];
    DWORD dwStatHpMax;              // +0x458  HP-ratio denominator (max HP)
    DWORD dwStat45C;                // +0x45C
    DWORD dwStat460;                // +0x460
    BYTE  _pad464[0x868 - 0x464];
    BYTE  byCharLevel;              // +0x868  character level (item level-ref selection)
    BYTE  _pad869[0x880 - 0x869];
    DWORD dwFlag880;                // +0x880  character condition flag (push 4)
    BYTE  _pad884[0x886 - 0x884];
    BYTE  byFlag886;                // +0x886  character condition flag (==5 -> push 1)
};
C_ASSERT(FIELD_OFFSET(SGuidePlayerView, wRegion)     == 0x07C);
C_ASSERT(FIELD_OFFSET(SGuidePlayerView, dwFlag2C4)   == 0x2C4);
C_ASSERT(FIELD_OFFSET(SGuidePlayerView, dwStatHpMax) == 0x458);
C_ASSERT(FIELD_OFFSET(SGuidePlayerView, dwStat460)   == 0x460);
C_ASSERT(FIELD_OFFSET(SGuidePlayerView, byCharLevel) == 0x868);
C_ASSERT(FIELD_OFFSET(SGuidePlayerView, dwFlag880)   == 0x880);
C_ASSERT(FIELD_OFFSET(SGuidePlayerView, byFlag886)   == 0x886);

extern SGuidePlayerView* g_pLocalPlayer;   // 0xEEF5EC (dword_EEF5EC)

// Fuller view of the foreign item record (RefObjItem row) than Data/RefShopLookups.h's SItemDataView:
// the guide item collector also reads the representative-name string and the level-ref table.
struct SGuideItemLevelRef
{
    BYTE  byLevel;                  // +0x00  required character level
    BYTE  _pad01[3];
    DWORD dwRefId;                  // +0x04  the item ref-id for this level band
    BYTE  _pad08[0x18];             // +0x08 .. +0x1F
};
C_ASSERT(sizeof(SGuideItemLevelRef) == 0x20);

struct SGuideItemView
{
    WORD    wFlags;                 // +0x000  packed type/flag bitfield
    BYTE    _pad002[0x320 - 2];
    LWString strRepName;            // +0x320  representative-item name (empty -> use the ref container)
    BYTE    _pad33C[0x548 - 0x33C]; // +0x33C .. +0x547
    LVector<SGuideItemLevelRef>::Type vecLevelRefs;   // +0x548  level -> ref-id table
};
C_ASSERT(FIELD_OFFSET(SGuideItemView, strRepName)   == 0x320);
C_ASSERT(FIELD_OFFSET(SGuideItemView, vecLevelRefs) == 0x548);

// 0x978140 SEventGuideCondition::Read(pStr, pSeparators): the entry-row parser (foreign, 150 bytes).
// Fills dwCategory / dwCondition (via 0x977E80) / dwGuideId / dwRepeatable and builds qwMask. Returns 1
// on success. thiscall (the row object is in ecx at the call site). Name kept sub_ (owner unresolved).
extern int (__thiscall* sub_978140)(SEventGuideCondition* pEntry, CStringProcessW* pStr,
                                     STRING_SEPARATORS_W* pSeparators);

// Item-flag predicates over the item / record flag bitfield (foreign, 64 bytes each). Names kept sub_.
extern int sub_666DA0(SGuideItemView* pItem);   // 0x666DA0  "is a representative/avatar set item"
extern int sub_666B80(void* pRefRecord);        // 0x666B80  predicate on the resolved ref record
extern int sub_666BC0(void* pRefRecord);        // 0x666BC0  predicate on the resolved ref record
// 0x93F630: maps a ref-id to its ref record (chains 0x93F370 / 0x971210). stdcall. Name kept sub_.
extern void* __stdcall sub_93F630(DWORD dwRefId);
// 0x9C7880: min(this[+0x460], this[+0x458]) for the player (current HP). thiscall. Name kept sub_.
extern DWORD (__thiscall* sub_9C7880)(SGuidePlayerView* pPlayer);

// CheckContext (0x977040, foreign entry method): category-4 entries require a non-zero shown-mask.
static bool ConditionMatchesContext(const SEventGuideCondition* pEntry, unsigned __int64 qwShownMask)
{
    return !(pEntry->dwCategory == 4
             && static_cast<DWORD>(qwShownMask) == 0
             && static_cast<DWORD>(qwShownMask >> 32) == 0);
}

// ---------------------------------------------------------------------------
// Candidate collectors (file-static, __cdecl free functions in the original).
// Each appends candidate condition ids for the query; an empty result gets a 0 pushed.
// ---------------------------------------------------------------------------

// 0x979160
static void CollectRegionConditions(DWORD dwSub, LVector<int>::Type& out)
{
    switch (dwSub)
    {
    case 1: out.push_back(1); break;
    case 2: out.push_back(2); break;
    case 5: out.push_back(5); break;
    case 6: out.push_back(6); break;
    case 3:
        if (g_pLocalPlayer)
        {
            // Town/safe sectors: the five rectangles below. "In field" (outside all of them) -> push 3.
            static const struct { BYTE x0, x1, y0, y1; } s_safeSectors[] =
            {
                { 0xA7, 0xA9, 0x61, 0x62 },
                { 0x4D, 0x50, 0x67, 0x6B },
                { 0x6B, 0x6C, 0x6A, 0x6B },
                { 0x86, 0x88, 0x5B, 0x5E },
                { 0x98, 0x99, 0x66, 0x67 },
            };
            BYTE sectorX = static_cast<BYTE>(g_pLocalPlayer->wRegion & 0xFF);
            BYTE sectorY = static_cast<BYTE>(g_pLocalPlayer->wRegion >> 8);
            bool bInSafe = false;
            for (int i = 0; i < 5; ++i)
            {
                if (sectorX >= s_safeSectors[i].x0 && sectorX <= s_safeSectors[i].x1
                    && sectorY >= s_safeSectors[i].y0 && sectorY <= s_safeSectors[i].y1)
                {
                    bInSafe = true;
                    break;
                }
            }
            if (!bInSafe)
                out.push_back(3);
        }
        break;
    default:
        break;
    }
    if (out.empty())
        out.push_back(0);
}

// 0x979360
static void CollectItemConditions(DWORD dwItemRefId, LVector<int>::Type& out)
{
    SItemDataView* pRaw = g_GlobalDataManager.GetItemData(dwItemRefId);   // 0x93F5F0
    if (pRaw)
    {
        SGuideItemView* pItem = reinterpret_cast<SGuideItemView*>(pRaw);
        WORD w = pItem->wFlags;
        if (!(w & 2) && (w & 0x1C) == 0xC && (w & 0x60) == 0x20)
        {
            out.push_back(1);
        }
        else if (sub_666DA0(pItem))   // 0x666DA0
        {
            // Resolve the representative ref-id for this item.
            DWORD dwRepRef = 0;
            if (pItem->strRepName.empty())
            {
                // quirk: the empty-name path iterates the item's item-ref container via 0x573B50 /
                // 0x573520 and takes [iter+4]; the container's offset within the item and the exact
                // iterator semantics are UNPROVEN in the analysis, so this branch is left unresolved
                // (dwRepRef stays 0 -> no push 2/3). Named-name items use the level-ref table below.
            }
            else
            {
                // Walk the level-ref table: keep the ref of the last record whose required level is at
                // or below the player's level; fall back to the first record.
                LVector<SGuideItemLevelRef>::Type& refs = pItem->vecLevelRefs;
                if (!refs.empty())
                {
                    BYTE byPlayerLevel = g_pLocalPlayer ? g_pLocalPlayer->byCharLevel : 0;
                    dwRepRef = refs.front().dwRefId;
                    for (LVector<SGuideItemLevelRef>::Type::iterator it = refs.begin(); it != refs.end(); ++it)
                    {
                        if (it->byLevel <= byPlayerLevel)
                            dwRepRef = it->dwRefId;
                    }
                }
            }

            void* pRefRecord = sub_93F630(dwRepRef);   // 0x93F630
            if (pRefRecord)
            {
                if (sub_666B80(pRefRecord) == 1)
                    out.push_back(2);
                else if (sub_666BC0(pRefRecord) == 1)
                    out.push_back(3);
            }
        }
    }
    if (out.empty())
        out.push_back(0);
}

// 0x9794E0
static void CollectCharacterConditions(DWORD dwSub, LVector<int>::Type& out)
{
    if (!g_pLocalPlayer || dwSub != 0)
    {
        out.push_back(static_cast<int>(dwSub));
        return;
    }

    if (g_pLocalPlayer->byFlag886 == 5)
        out.push_back(1);
    if (g_pLocalPlayer->dwFlag880 != 0)
        out.push_back(4);

    // quirk: HP ratio divides by the max-HP stat (+0x458) with no zero check. When it is 0 the result
    // is +inf/NaN; the <= 0.99 compare is false either way, so the branch is simply skipped. BUG(CL-1002).
    double dRatio = static_cast<double>(sub_9C7880(g_pLocalPlayer))
                  / static_cast<double>(g_pLocalPlayer->dwStatHpMax);
    if (dRatio <= 0.99)
        out.push_back(2);

    if (g_pLocalPlayer->dwFlag2C4 != 0)
        out.push_back(3);

    if (out.empty())
        out.push_back(0);
}

// 0x979690: dispatch the collector for the category; the default category pushes the raw sub value.
static void CollectConditions(DWORD dwCategory, DWORD dwSubArg, LVector<int>::Type& out)
{
    out.clear();
    switch (dwCategory)
    {
    case 4: CollectItemConditions(dwSubArg, out);      break;
    case 6: CollectCharacterConditions(dwSubArg, out); break;
    case 9: CollectRegionConditions(dwSubArg, out);    break;
    default: out.push_back(static_cast<int>(dwSubArg)); break;
    }
}

// ---------------------------------------------------------------------------
// CEventGuideManagerCore
// ---------------------------------------------------------------------------

CEventGuideManagerCore::CEventGuideManagerCore()
{
    // POD base: no base ctor call in the original; just zero the two state fields and let the map
    // default-construct empty.
    nState = 0;
    qwMask = 0;
}

CEventGuideManagerCore::~CEventGuideManagerCore()
{
    qwMask = 0;
    for (ConditionMap::iterator outer = m_mapConditions.begin(); outer != m_mapConditions.end(); ++outer)
    {
        InnerConditionMap& inner = outer->second;
        for (InnerConditionMap::iterator it = inner.begin(); it != inner.end(); ++it)
        {
            // Owned raw record: operator new(0x18) in ReadCondition pairs with free in this CRT.
            free(it->second);
            it->second = 0;
        }
        inner.clear();
    }
    m_mapConditions.clear();
}

int CEventGuideManagerCore::GetGuide(DWORD dwCategory, DWORD dwSubArg)
{
    int nRepeatable = 0;
    int nGuideId = GetGuideForCondition(dwCategory, dwSubArg, &nRepeatable);   // slot 2 (virtual)
    OnGuideSelected(nGuideId, nRepeatable);                                     // slot 3 (virtual)
    return nGuideId;
}

int CEventGuideManagerCore::GetGuideForCondition(DWORD dwCategory, DWORD dwSubArg, int* pOutRepeatable)
{
    DWORD dwCondition = SelectCondition(dwCategory, dwSubArg);
    SEventGuideCondition* pEntry = FindCondition(dwCategory, dwCondition);
    if (!pEntry || !ConditionMatchesContext(pEntry, qwMask))
        return 0;   // quirk: *pOutRepeatable left untouched on the 0 paths (GetGuide pre-zeroes it)
    *pOutRepeatable = static_cast<int>(pEntry->dwRepeatable);
    return static_cast<int>(pEntry->dwGuideId);
}

void CEventGuideManagerCore::OnGuideSelected(int /*nGuideId*/, int /*nRepeatable*/)
{
    // no-op hook in Core; the derived CEventGuideManager sends the "mark guide shown" request here.
}

BOOL CEventGuideManagerCore::CheckConditionMask(const SEventGuideCondition* pEntry) const
{
    // A null entry, a non-overlapping shown-mask, or a repeatable (dwRepeatable != 0) entry all pass.
    return !pEntry
        || (qwMask & pEntry->qwMask) == 0
        || pEntry->dwRepeatable != 0;   // 0x977060 IsUnconditional() == (dwRepeatable == 0)
}

SEventGuideCondition* CEventGuideManagerCore::FindCondition(DWORD dwCategory, DWORD dwConditionId)
{
    ConditionMap::iterator outer = m_mapConditions.find(dwCategory);
    if (outer == m_mapConditions.end())
        return 0;
    InnerConditionMap& inner = outer->second;
    InnerConditionMap::iterator it = inner.find(dwConditionId);
    if (it == inner.end())
        return 0;
    return it->second;
}

BOOL CEventGuideManagerCore::CheckCondition(DWORD dwCategory, DWORD dwConditionId)
{
    SEventGuideCondition* pEntry = FindCondition(dwCategory, dwConditionId);
    if (!pEntry)
        return FALSE;
    if (!ConditionMatchesContext(pEntry, qwMask))
        return FALSE;
    return CheckConditionMask(pEntry);
}

DWORD CEventGuideManagerCore::SelectCondition(DWORD dwCategory, DWORD dwSubArg)
{
    LVector<int>::Type candidates;
    CollectConditions(dwCategory, dwSubArg, candidates);

    // Special case: region category 9 / sub 4 with nState == 1 forces the single candidate 4.
    if (dwCategory == 9 && dwSubArg == 4 && nState == 1)
    {
        candidates.clear();
        candidates.push_back(4);
    }

    for (LVector<int>::Type::iterator it = candidates.begin(); it != candidates.end(); ++it)
    {
        if (CheckCondition(dwCategory, static_cast<DWORD>(*it)))
            return static_cast<DWORD>(*it);   // first passing candidate wins (collector push order)
    }
    return 0xFFFFFFFF;   // none
}

BOOL CEventGuideManagerCore::AddCondition(SEventGuideCondition* pEntry)
{
    if (!pEntry)
        return TRUE;
    // map[category][condition] = pEntry. The inner map is created on demand; the insert is a unique
    // insert, so a duplicate (category, condition) leaves the new record unowned. BUG(CL-1002).
    m_mapConditions[pEntry->dwCategory].insert(
        std::make_pair(pEntry->dwCondition, pEntry));
    return TRUE;
}

BOOL CEventGuideManagerCore::ReadCondition(CStringProcessW* pStr, STRING_SEPARATORS_W* pSeparators)
{
    // GameGuideData.cpp asserts "NULL != pStr" / "NULL != pStrEnd" (the second param is the separators).
    if (!pStr || !pSeparators)
        return FALSE;

    if (!pStr->ReadInt(0, true))   // first column = enable flag; 0 skips the row
        return FALSE;

    LWString strSkip;
    pStr->ReadToken(&strSkip, pSeparators, true, false);   // skip the name column
    pStr->ReadToken(&strSkip, pSeparators, true, false);   // skip the second column

    // operator new(0x18) in the original -> malloc in this CRT (POD record, no ctor); freed with free.
    SEventGuideCondition* pEntry = static_cast<SEventGuideCondition*>(malloc(sizeof(SEventGuideCondition)));
    if (pEntry)
    {
        if (sub_978140(pEntry, pStr, pSeparators) == 1)   // 0x978140 (entry parser)
            AddCondition(pEntry);
        else
            free(pEntry);   // quirk: parse failure silently drops the row (still returns TRUE)
    }
    return TRUE;   // quirk: TRUE even when the allocation or the parse failed
}
