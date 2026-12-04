#pragma once

#include <windows.h>                // DWORD, WORD, BYTE, C_ASSERT, FIELD_OFFSET

#include "BSLib/PoolStl.h"          // LMap<K,V>::Type, LWString
#include "CSOItem.h"                // CSOItem (the item slots of SCOSInfo)

class CMsgStreamBuffer;             // the inbound packet reader (MsgStreamBuffer.h)

// ---------------------------------------------------------------------------------------------------
// COS (companion / transport system) client data.
//
// Source file per the original asserts: D:\vss-od\Silkroad\Client\client\COSDataMgr.cpp.
// RTTI .?AVCCOSDataMgr@@, vftable 0xDE1674 (1 slot = the scalar deleting destructor).
//
// The record struct SCOSInfo is folded into this header (it lives with its reader/manager): it is the
// pooled per-COS record the manager owns, keyed by COS id in m_mapCos. SCOSInfo's OWN constructor
// (0x9a14c0) and destructor (0x9a1330) are a separate pending port and are NOT reproduced here; the
// global pool's New()/Delete() run SCOSInfo's compiler-generated ctor/dtor for now, so the fields the
// original ctor seeds (wHunger default, dwField60 = 7, dwField163D0 = -1, ...) are not pre-set by this
// file. ReadCosInfo explicitly fills every field it needs after New(), which is the behaviour the
// manager relies on.
// ---------------------------------------------------------------------------------------------------

// One item slot of a COS is a CSOItem (0x1D0, CSOItem.h). Its ctor (0x8BEF90) / dtor (0x8BEDD0) /
// Read (0x8BE4F0) belong to the unported CSOItem class. Access goes through SCOSInfo_GetItemSlot +
// CSOItem_Read (see the .cpp).

// One entry of SCOSInfo::m_mapCooldown: a heap object (operator new 0xC, freed with free()) owned by
// the record. Fields past the remaining-seconds timer are not recovered. Not touched by any of the
// CCOSDataMgr methods; modelled for the record's layout/sizeof only.
struct SCosCooldown
{
    DWORD dwField0;     // +00
    BYTE  byField4;     // +04
    // +05..+07 padding
    int   nRemaining;   // +08  remaining seconds
};

// The pooled per-COS record (COS001 pool, 0x163F8 bytes). Field names past the ones the readers touch
// are ours; unresolved runs are named reserved fillers with comments.
struct SCOSInfo
{
    DWORD    dwRefId;        // +0000  ref-object / char-data id (GetCharData key; poisoned on free)
    DWORD    dwCosId;        // +0004  the m_mapCos key
    DWORD    dwField08;      // +0008  packet value; refreshed from CharData (+0x1C8)
    DWORD    dwField0C;      // +000C  packet value; refreshed from CharData (+0x1CC)
    WORD     wHunger;        // +0010  hunger (default 10000; <= 3000 counts as hungry)
    BYTE     byField12;      // +0012  packet byte (type 3 path; COS-type-row key)
    BYTE     byField13;      // +0013  (seeded 0 by the unported SCOSInfo ctor)
    BYTE     byType;         // +0014  0..4 COS type
    BYTE     _pad15[3];      // +0015
    DWORD    dwItemCount;    // +0018  item-slot count byte from the packet (stored as a dword)
    LWString strName;        // +001C  (0x1C) COS display name
    DWORD    dwField38;      // +0038  refreshed stat (item flag 4)
    DWORD    dwField3C;      // +003C  refreshed stat (item flag 4)
    DWORD    dwField40;      // +0040  refreshed stat (item flag 8)
    DWORD    dwField44;      // +0044  refreshed stat (item flag 8)
    WORD     wStat48;        // +0048  CharData +0x1E0 (halved when hungry)
    WORD     wStat4A;        // +004A  CharData +0x1E4
    WORD     wStat4C;        // +004C  CharData +0x1F8
    WORD     wStat4E;        // +004E  CharData +0x1F0
    DWORD    dwField50;      // +0050  packet qword low (type 3)
    DWORD    dwField54;      // +0054  packet qword high (type 3)
    DWORD    dwField58;      // +0058  COS-type-row[2] (type 3)
    DWORD    dwField5C;      // +005C  COS-type-row[3] (type 3)
    DWORD    dwField60;      // +0060  (seeded 7 by the unported SCOSInfo ctor)
    DWORD    dwField64;      // +0064  (not touched by the ctor)
    CSOItem  m_items[196];   // +0068  7 pages x 28 slots (page stride 12992, slot stride 0x1D0)
    DWORD    dwField163A8;   // +163A8 packet value (type 3/4 high flags) else 0
    float    fHungerRate;    // +163AC hunger drain rate (RefreshCosStats)
    float    fHungerAccum;   // +163B0 accumulated hunger (reset to 0 here)
    DWORD    dwField163B4;   // +163B4 (ctor 0)
    // The place the COS was last seen (CICCos::Despawn stores its server position here; the pet
    // pickup search falls back to it while the COS object is gone). Never initialised.
    WORD     wLastRegionId;  // +163B8
    WORD     wPad163BA;      // +163BA
    float    afLastPos[3];   // +163BC region-local x / y / z
    DWORD    dwField163C8;   // +163C8 (ctor 0)
    DWORD    dwField163CC;   // +163CC (ctor 0) a GID; CICCos::Update clears it once that object is gone,
                             //        not a character, or in state 1
    DWORD    dwField163D0;   // +163D0 (ctor -1)
    BYTE     byField163D4;   // +163D4 (ctor 0)
    BYTE     _pad163D5[3];   // +163D5
    LMap<DWORD, int>::Type          m_mapSkillCooldown;  // +163D8 (0x0C) skill id -> remaining seconds
    LMap<BYTE, SCosCooldown*>::Type m_mapCooldown;       // +163E4 (0x0C) slot -> heap cooldown entry
    DWORD    dwField163F0;   // +163F0 (ctor 0) g_dwCurrentTime when the COS despawned with running
                             //        cooldowns (inlined getter 0x99DDF0 / setter 0x99DDE0)
    DWORD    dwField163F4;   // +163F4 tail (untouched)
};

C_ASSERT(FIELD_OFFSET(SCOSInfo, dwCosId) == 0x04);
C_ASSERT(FIELD_OFFSET(SCOSInfo, byType) == 0x14);
C_ASSERT(FIELD_OFFSET(SCOSInfo, dwItemCount) == 0x18);
C_ASSERT(FIELD_OFFSET(SCOSInfo, strName) == 0x1C);
C_ASSERT(FIELD_OFFSET(SCOSInfo, m_items) == 0x68);
C_ASSERT(FIELD_OFFSET(SCOSInfo, dwField163A8) == 0x163A8);
C_ASSERT(FIELD_OFFSET(SCOSInfo, fHungerRate) == 0x163AC);
C_ASSERT(FIELD_OFFSET(SCOSInfo, fHungerAccum) == 0x163B0);
C_ASSERT(FIELD_OFFSET(SCOSInfo, wLastRegionId) == 0x163B8);
C_ASSERT(FIELD_OFFSET(SCOSInfo, afLastPos) == 0x163BC);
C_ASSERT(FIELD_OFFSET(SCOSInfo, dwField163CC) == 0x163CC);
C_ASSERT(FIELD_OFFSET(SCOSInfo, m_mapSkillCooldown) == 0x163D8);
C_ASSERT(FIELD_OFFSET(SCOSInfo, m_mapCooldown) == 0x163E4);
C_ASSERT(FIELD_OFFSET(SCOSInfo, dwField163F0) == 0x163F0);
C_ASSERT(sizeof(SCOSInfo) == 0x163F8);

// CCOSDataMgr (vftable 0xDE1674, 1 vslot = the scalar deleting destructor), extent 0x18. No base.
// A heap object owned by the local CICPlayer (operator new(0x18) in its ctor, held at CICPlayer+0x20D4;
// CICPlayer is not touched here). It owns a map of SCOSInfo* keyed by COS id, each value drawn from the
// global COS001 pool. One class per file.
class CCOSDataMgr
{
public:
    // key = COS id; value = an SCOSInfo* owned by the global pool g_poolCosInfo (0xEEEF18).
    typedef LMap<DWORD, SCOSInfo*>::Type CosMap;

    // 0x9a1610: stores the vptr, default-constructs the map, zeroes m_dwCurrentCosId; m_dwField14 is
    // left uninitialised on purpose (the original never writes it).
    CCOSDataMgr();
    // 0x9a1720 (scalar deleting dtor 0x9a2030, vtable slot 0): pool-deletes every owned SCOSInfo and
    // clears the map.
    virtual ~CCOSDataMgr();                                                     // slot 0

    // 0x9a1900: read one COS entry from the server packet into *pCosIdOut and create or refresh its
    // SCOSInfo. Returns pCosIdOut.
    DWORD* ReadCosInfo(DWORD* pCosIdOut, CMsgStreamBuffer* pMsg);

    // 0x9a1e40: pool-delete the SCOSInfo for dwCosId (if present) and erase its map entry.
    void DeleteCos(DWORD dwCosId);
    // 0x9a1ec0: pool-delete every SCOSInfo, clear the map, and reset the current-COS id.
    void DeleteAllCos();

    // 0x9a1010: set the ref id of dwCosId's SCOSInfo and refresh its derived stats.
    void SetCosRefId(DWORD dwCosId, DWORD dwRefId);

    // 0x99f890: first SCOSInfo whose byType == byType (map key order), else NULL.
    SCOSInfo* FindCosByType(BYTE byType);
    // 0x99f900: count of SCOSInfo with byType == byType (wraps at 256).
    BYTE CountCosByType(BYTE byType);
    // 0x99f970: whether any SCOSInfo has byType == byType.
    bool HasCosOfType(BYTE byType);

    // 0x9a0b80: the SCOSInfo for dwCosId, else NULL.
    SCOSInfo* FindCos(DWORD dwCosId);
    // 0x9a0be0: recompute the type-3 COS's derived stats from its CharData.
    void RefreshCosStats(DWORD dwCosId);
    // 0x9a0e00: re-seed dwField08/dwField0C (and type-3 hunger) of dwCosId's SCOSInfo from CharData.
    void ResetCosFromCharData(DWORD dwCosId);
    // 0x9a0e50: whether the current COS (m_dwCurrentCosId) has byType == byType.
    bool IsCurrentCosType(BYTE byType);

public:
    CosMap m_mapCos;           // +04  (0x0C) COS id -> SCOSInfo*
    DWORD  m_dwCurrentCosId;   // +10  the active COS id (0 when none)
    DWORD  m_dwField14;        // +14  uninitialised by the ctor; read by the CIFMain handler 0x8116F0
};

C_ASSERT(FIELD_OFFSET(CCOSDataMgr, m_mapCos) == 0x04);
C_ASSERT(FIELD_OFFSET(CCOSDataMgr, m_dwCurrentCosId) == 0x10);
C_ASSERT(FIELD_OFFSET(CCOSDataMgr, m_dwField14) == 0x14);
C_ASSERT(sizeof(CCOSDataMgr) == 0x18);
