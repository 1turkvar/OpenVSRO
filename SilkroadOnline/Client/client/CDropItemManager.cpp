#include "CDropItemManager.h"
#include "CCOSDataMgr.h"        // CCOSDataMgr, SCOSInfo (real COS record and its named fields)
#include "MsgStreamBuffer.h"    // CMsgStreamBuffer (real, ported) for the 0x70C5 pickup packet
#include <string.h>             // memcpy (real CRT)

// ---- globals (addresses in comments; real pooled std::map, real pool) ----------------------------
CMemPool<0x5331303030310000ui64, stDropItemData, 100, 1> g_poolDropItemData;   // 0xEEDCC0
CDropItemManager g_DropItemManager;                                            // 0xEEDD14

// ---- foreign helpers (index names are sub_*; owner free/unported, typed externs for readability) --
// Item-type predicates (free functions). Formulas documented from the analysis.
extern bool ItemType_IsGold(WORD wTypeId);        // 0x871DE0  gold item type
extern bool ItemType_IsTypeID31(WORD wTypeId);    // 0x4E8DD0  typeID(3,1)

// Local player entity (pointer held at 0xEEF5EC) and its accessors.
extern void* g_pLocalPlayer;                                 // 0xEEF5EC
extern DWORD        LocalPlayer_GetUID(void* pPlayer);          // 0x9D4CC0  this[2085] (+0x2094)
extern CCOSDataMgr* LocalPlayer_GetCosDataMgr(void* pPlayer);   // 0x9D4C70  this[2101] (+0x20D4)
extern DWORD        LocalPlayer_GetStateFlags(void* pPlayer);   // +0x65C flag word

// Party manager (0xEEEBD8) membership test. The original inlines a scan of the party member list
// (member id at +0x44) when the party is active and in mode 1; modeled here as one typed membership
// query because the party manager class is not yet ported.
extern bool Party_IsActiveMemberOwner(DWORD dwOwnerId);      // 0x987070 / 0x986F50 + inlined scan

// World object table lookup by GID and the few foreign game-entity fields this manager reads. These
// are offset views into the unported game-entity class (CIObject); they bind to real field reads when
// that class is ported.
extern void*       World_FindObjectById(DWORD dwGID);           // 0x9C3220  map @0xEEF5F8
extern bool        GfxObject_IsClassEF1C28(void* pObj);         // 0xB94B90(&unk_EF1C28) IsSame check
extern int         Entity_GetField28C(void* pObj);             // obj+0x28C
extern DWORD       Entity_GetStateFlags65C(void* pObj);        // obj+0x65C
extern WORD        Entity_GetRegion6BC(void* pObj);            // obj+0x6BC
extern const float* Entity_GetPos6C0(void* pObj);             // obj+0x6C0 (world xyz)

// Region-aware squared distance between two (region, xyz) points. Returns a double. 0x9ED1E0.
extern double Region_SquaredDistance(WORD wRegionA, const float* pPosA, WORD wRegionB, const float* pPosB);

// Network send of a built message, and the opcode-enabled gate. 0x8418D0 / 0x841780.
extern void Net_SendMessage(CMsgStreamBuffer* pMsg);    // 0x8418D0
extern bool Net_IsOpcodeEnabled(int nOpcode, int nSub); // 0x841780

// BSAssert dialog (ported) used where the original asserts dwGIDItem != 0.
extern void BSAssertDialog(const char* pExpr, const char* pFile, int nLine);  // 0x49E490

// ---- ctor / dtor ---------------------------------------------------------------------------------
CDropItemManager::CDropItemManager()
{
    // vftable installed by the compiler; m_mapDropItems default-constructs (empty).
}

CDropItemManager::~CDropItemManager()
{
    ClearAll();   // pool-free every record before the map tears its nodes down
}

// ---- ClearAll (0x8AF2E0) -------------------------------------------------------------------------
void CDropItemManager::ClearAll()
{
    for (DropItemMap::iterator it = m_mapDropItems.begin(); it != m_mapDropItems.end(); ++it)
        g_poolDropItemData.FreeRaw(it->second);   // POD record: raw free (CheckFree + push free list)
    m_mapDropItems.clear();
}

// ---- AddItem (0x8AF420) --------------------------------------------------------------------------
void CDropItemManager::AddItem(DWORD dwGID, int nTimerMs, const SDropSpawnPos* pPos,
                               WORD wTypeId, DWORD dwOwnerId)
{
    // quirk: signed test - a non-positive server timer is ignored.
    if (nTimerMs <= 0)
        return;

    // The one skipped item category (equipment avatar sub-type the drop list does not track).
    if (!(wTypeId & 2) && (wTypeId & 0x1C) == 0xC && (wTypeId & 0x60) == 0x60 && (wTypeId & 0x780) == 0x400)
        return;

    // Ownership: id 0 means "nobody owns it"; otherwise an active party checks membership, and a solo
    // player checks against its own UID.
    bool bOwned;
    if (dwOwnerId == 0)
        bOwned = false;
    else if (Party_IsActiveMemberOwner(dwOwnerId))   // active party, mode 1: owner is a party member
        bOwned = true;
    else
        bOwned = (dwOwnerId == LocalPlayer_GetUID(g_pLocalPlayer));

    DropItemMap::iterator it = m_mapDropItems.find(dwGID);
    stDropItemData* pRec;
    if (it == m_mapDropItems.end())
    {
        pRec = g_poolDropItemData.AllocRaw();   // POD, uninitialised
        m_mapDropItems.insert(DropItemMap::value_type(dwGID, pRec));
        pRec->dwFlags = 0;
        if (ItemType_IsGold(wTypeId))
            pRec->dwFlags |= 0x8;
        else if (ItemType_IsTypeID31(wTypeId))
            pRec->dwFlags |= 0x10;
    }
    else
    {
        pRec = it->second;   // existing record: refresh lifetime/position, OR the owned bit below
    }

    pRec->dwLifeTimeMs = (DWORD)nTimerMs + 60000;   // +60 s grace
    pRec->wRegionID = pPos->wRegionID;
    pRec->fPosX = pPos->fPosX;
    pRec->fPosY = pPos->fPosY;
    pRec->fPosZ = pPos->fPosZ;
    if (bOwned)
        pRec->dwFlags |= 0x1;
    // quirk: dwPickupLockMs (+0x18) is left as-is (stale pool bytes) until a lock timer arms it.
}

// ---- ClearItemFlags (0x8AF620) -------------------------------------------------------------------
void CDropItemManager::ClearItemFlags(DWORD dwGID, DWORD dwMask)
{
    DropItemMap::iterator it = m_mapDropItems.find(dwGID);
    if (it != m_mapDropItems.end())
        it->second->dwFlags &= ~dwMask;   // quirk: silently does nothing when the GID is absent
}

// ---- UpdateItemTimers (0x8AF680) -----------------------------------------------------------------
void CDropItemManager::UpdateItemTimers(int nDtMs)
{
    for (DropItemMap::iterator it = m_mapDropItems.begin(); it != m_mapDropItems.end(); )
    {
        stDropItemData* pRec = it->second;

        // Pickup lock: age it down; drop the lock flag when it reaches zero.
        if (pRec->dwFlags & 0x4)
        {
            if ((int)pRec->dwPickupLockMs <= nDtMs)
            {
                pRec->dwPickupLockMs = 0;
                pRec->dwFlags &= ~0x4;
            }
            else
            {
                pRec->dwPickupLockMs -= nDtMs;
            }
        }

        // Lifetime: expire (erase + pool-free) when elapsed, else age it down.
        if ((int)pRec->dwLifeTimeMs <= nDtMs)
        {
            DropItemMap::iterator itErase = it++;
            g_poolDropItemData.FreeRaw(pRec);
            m_mapDropItems.erase(itErase);
        }
        else
        {
            pRec->dwLifeTimeMs -= nDtMs;
            ++it;
        }
    }
}

// ---- FindNearestPickupItem (0x8AF7F0) ------------------------------------------------------------
bool CDropItemManager::FindNearestPickupItem(BYTE byPickupMask, WORD wRegion, const float* pPos,
                                             DWORD* pdwOutGid)
{
    double fBest = -1.0;   // quirk: sentinel; the "closer" test is (fBest > dist) || (fBest < 0.0)
    DWORD  dwBestGid = 0;
    bool   bFound = false;

    for (DropItemMap::iterator it = m_mapDropItems.begin(); it != m_mapDropItems.end(); ++it)
    {
        stDropItemData* pRec = it->second;
        const DWORD dwFlags = pRec->dwFlags;

        if (dwFlags & 0x6)            // pet-requested or locked items are not candidates
            continue;
        if (!((byPickupMask & 0x40) || (dwFlags & 0x1)))   // must be ownable/owned unless forced
            continue;
        // kind filter: gold / typeID(3,1) / "ordinary" per the mask.
        if (!(((byPickupMask & 0x1) && (dwFlags & 0x8)) ||
              ((byPickupMask & 0x2) && (dwFlags & 0x10)) ||
              ((byPickupMask & 0x4) && !(dwFlags & 0x18))))
            continue;

        // Reject an item that is currently a live world object of the excluded class with a set +0x28C.
        void* pObj = World_FindObjectById(it->first);
        if (pObj && GfxObject_IsClassEF1C28(pObj) && Entity_GetField28C(pObj) != 0)
            continue;

        const float itemPos[3] = { pRec->fPosX, pRec->fPosY, pRec->fPosZ };
        double fDist = Region_SquaredDistance(wRegion, pPos, pRec->wRegionID, itemPos);
        if (fDist >= 250000.0)       // 500-unit pickup radius, squared
            continue;

        if (fBest > fDist || fBest < 0.0)
        {
            fBest = fDist;
            dwBestGid = it->first;
            bFound = true;
        }
    }

    *pdwOutGid = dwBestGid;
    return bFound;
}

// ---- HandlePickupResult (0x8AF960) ---------------------------------------------------------------
void CDropItemManager::HandlePickupResult(DWORD dwCosId, BYTE byResult, DWORD dwGID)
{
    CCOSDataMgr* pCosMgr = LocalPlayer_GetCosDataMgr(g_pLocalPlayer);
    SCOSInfo* pCos = pCosMgr ? pCosMgr->FindCos(dwCosId) : 0;
    if (pCos)
        pCos->dwField163B4 &= ~1;   // clear the "pickup in flight" bit

    if (byResult == 1 && dwGID == 0)
        return;
    if (dwGID == 0)
    {
        // assert dwGIDItem (DropItemManager.cpp:357) then __debugbreak in the original.
        BSAssertDialog("dwGIDItem", "DropItemManager.cpp", 357);
        return;
    }

    DropItemMap::iterator it = m_mapDropItems.find(dwGID);
    if (it == m_mapDropItems.end())
        return;

    // quirk(CL #1): byResult is a BYTE (movzx) but the original also compares it to 16-bit opcode
    // values (0x1899/0x1812/0x1813/0x1839/0x189C/0x18B4/0x18B5/0x4414). Those branches are
    // unreachable in the shipped binary, so only results 1..3 - "item taken/gone" - execute here.
    if (byResult == 1 || byResult == 2 || byResult == 3)
    {
        g_poolDropItemData.FreeRaw(it->second);
        m_mapDropItems.erase(it);
    }
}

// ---- UpdatePetPickup (0x8AFB50) ------------------------------------------------------------------
bool CDropItemManager::UpdatePetPickup(int nDtMs)
{
    CCOSDataMgr* pCosMgr = LocalPlayer_GetCosDataMgr(g_pLocalPlayer);
    if (!pCosMgr)
        return false;

    bool bLast = false;
    for (CCOSDataMgr::CosMap::iterator it = pCosMgr->m_mapCos.begin(); it != pCosMgr->m_mapCos.end(); ++it)
    {
        SCOSInfo* pCos = it->second;

        // Generic retry timer: count down while armed, disarm at zero.
        if (pCos->dwField163CC)
        {
            if ((int)pCos->dwField163D0 <= 0)
                pCos->dwField163CC = 0;
            else
                pCos->dwField163D0 -= 1;
        }

        // Pets with the auto-pickup bit set drive the pickup request below.
        if (pCos->byType != 2)
            continue;
        if ((char)pCos->dwField163A8 >= 0)   // auto-pickup = high bit of the +0x163A8 byte
            continue;

        // Pickup lock countdown while a request is in flight (flag 0x2).
        if (pCos->dwField163B4 & 0x2)
        {
            if ((int)pCos->dwField163C8 > 0)
                pCos->dwField163C8 -= 1;
        }

        bLast = ((LocalPlayer_GetStateFlags(g_pLocalPlayer) & 0x2) == 0) && ((pCos->dwField163B4 & 0x3) == 0);
        if (!bLast)
            continue;

        // Resolve the position to search around: the COS's world object if present, else the COS's
        // own cached region/pos (reserved163B8[0] = region, reserved163B8[1..3] = xyz).
        WORD  wRegion;
        const float* pSearchPos;
        float cosPos[3];
        void* pObj = World_FindObjectById(pCos->dwRefId);   // COS game-object id
        if (pObj && !(Entity_GetStateFlags65C(pObj) & 0x400))
        {
            wRegion = Entity_GetRegion6BC(pObj);
            pSearchPos = Entity_GetPos6C0(pObj);
        }
        else
        {
            wRegion = (WORD)pCos->reserved163B8[0];
            memcpy(cosPos, &pCos->reserved163B8[1], sizeof(cosPos));   // 3 float xyz stored as dwords
            pSearchPos = cosPos;
        }

        DWORD dwGid = 0;
        BYTE byMode = (BYTE)(pCos->dwField163A8 & 0xFF);   // pickup mode bits
        if (!FindNearestPickupItem(byMode, wRegion, pSearchPos, &dwGid))
            continue;

        if (Net_IsOpcodeEnabled(0x70C5, 0))
        {
            CMsgStreamBuffer msg((WORD)0x70C5);
            DWORD dwCos = pCos->dwCosId;
            BYTE  by = 8;
            msg.WriteBytes(&dwCos, 4);
            msg.WriteBytes(&by, 1);
            msg.WriteBytes(&dwGid, 4);
            Net_SendMessage(&msg);

            // BUG(CL-0992): the original re-looks-up the GID here and ORs flag 0x2 without checking for
            // end(); the item was just confirmed present, so it is safe in practice, but there is no
            // guard. Reproduced faithfully.
            DropItemMap::iterator itItem = m_mapDropItems.find(dwGid);
            itItem->second->dwFlags |= 0x2;
            pCos->dwField163B4 |= 0x1;
        }
    }

    return bLast;
}

// ---- Update (0x8AFEC0) ---------------------------------------------------------------------------
bool CDropItemManager::Update(int nDtMs)
{
    UpdateItemTimers(nDtMs);
    return UpdatePetPickup(nDtMs);
}
