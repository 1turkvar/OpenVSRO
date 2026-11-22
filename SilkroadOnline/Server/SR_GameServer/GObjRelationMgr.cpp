#include "SR_GameServer/GObjRelationMgr.h"

#include <math.h>

#include "ServerFramework/ServerDataExtern.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GameServerExtern.h"

#include <stdlib.h>
#include <string.h>
#include "BSLib/BSDebug.h"
#include "SR_GameServer/GameAI.h"
#include "SR_GameServer/InstanceCOS.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/BuyBackItem.h"
#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <map>
#include <string>
#include <vector>
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObj.h"              // GameReferenceData_FindFortressID
#include "SR_GameServer/GObjPC.h"
#include "NavMesh_new/RegionID.h"

// The lookups of the game server's reference data (CGameReferenceData, GS121) that the game
// uses: the maps are reached by their offsets until the class is ported.

// The X / Z offset between two characters (sub_430AD0 with the regions of sub_485C10).
static void ObjRelation_GetOffset(Vector3* pOut, CGObjChar* pFrom, CGObjChar* pTo)
{
    Vector3 vTo;
    Vector3 vFrom;
    const Vector3* pToPos = GObjChar_GetPlacePos(pTo);
    const Vector3* pFromPos = GObjChar_GetPlacePos(pFrom);
    vTo.x = pToPos->x;
    vTo.y = pToPos->y;
    vTo.z = pToPos->z;
    vFrom.x = pFromPos->x;
    vFrom.y = pFromPos->y;
    vFrom.z = pFromPos->z;
    WORD awRegion[2];
    const WORD* pToRegion = GObjChar_GetRegionID(pTo, &awRegion[0]);
    const WORD* pFromRegion = GObjChar_GetRegionID(pFrom, &awRegion[1]);
    RegionID::GetOffsetXZ(pOut, &vFrom, &vTo, pFromRegion, pToRegion);
}

namespace
{

// ---------------------------------------------------------------------------------------------
// Region coordinates


inline BOOL Region_IsDungeon(WORD wRegion)
{
    return (wRegion >> 15) != 0;
}

inline int Region_X(WORD wRegion)
{
    return (BYTE)wRegion;
}

inline int Region_Z(WORD wRegion)
{
    return (BYTE)(wRegion >> 8);
}

// The records of a non-empty list go back to the table of the slot (when there is one), the list
// is emptied (the inlined block of every list of CharData / PCData).
void ReleaseRecords(CDBRecordList& list, unsigned int nTable)
{
    if (list.size() == 0)
        return;
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(nTable);
    if (pTable)
        CDBObjectList_DetachAndClear(&list, pTable);
    list.clear();
}

typedef std::map<DWORD, const BYTE*> RefByIDMap;

}  // namespace

// sub_430990 (packet in esi): eax is the result of ReleaseMsg, of the last LogPrintf, or that
// result with the write position in ax when the packet is only marked read.
int CMainProcess::SendToShardManager(CMsg* pMsg)
{
    int nResult;
    if (pMsg)
    {
        if (g_dwShardManagerSession)
        {
            g_pBSNet->SendMsg(g_dwShardManagerSession, pMsg);
            return g_pBSNet->ReleaseMsg(pMsg);
        }
    }
    else
    {
        nResult = LogPrintf(0x2000000, "Trying to send shardmanager NULL message");
        if (g_dwShardManagerSession)
            return nResult;
    }
    nResult = LogPrintf(0x2000000, "Trying to send msg invalid shardmanager session");
    // BUG(GS-120): the packet is marked read but never given back to the pool.
    if (pMsg)
    {
        pMsg->SkipRemaining();
        nResult = (nResult & ~0xFFFF) | pMsg->GetWritePos();
    }
    return nResult;
}

CMsg* GameMsg_Alloc(WORD wOpcode)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(wOpcode);
    return pMsg;
}

void CGObjPC::SendBufferSplit(const GAME_DATA_BUFFER* pBuffer, WORD wOpcode)
{
    int nLeft = pBuffer->nSize;
    int nOffset = 0;
    while (nLeft > 0)
    {
        CMsg* pMsg = GObjPC_AllocClientMsg(this, wOpcode);
        if ((int)pMsg->m_wWritePos > pMsg->m_nCapacity)
            BSAssertFail();
        WORD wChunk = (WORD)nLeft;
        WORD wRoom = (WORD)((WORD)pMsg->m_nCapacity - pMsg->m_wWritePos - 0x20);
        if ((int)wRoom <= nLeft)
            wChunk = wRoom;
        if (nOffset < 0 || nOffset >= pBuffer->nCapacity)
            BSAssertFail();
        pMsg->WriteBytes(pBuffer->pData + nOffset, wChunk);
        GObjPC_SendClientMsg(this, pMsg);
        nLeft -= wChunk;
        nOffset += wChunk;
    }
}

// CharData::vf02 (0x430EB0)
void CharData::Release()
{
    if (!g_pShardDB)
        return;
    if (m_pRecord)
    {
        // The records of the fortress objects are not given back, only let go.
        CDBTable* pTable = NULL;
        BOOL bFree = TRUE;
        if (m_pRecord->IsKindOf(CInstancePC::ThisClass()))
            pTable = GetSingleton_CShardDB()->GetTable(1);
        else if (m_pRecord->IsKindOf(CInstanceSiegeFortressStruct::ThisClass()) ||
                 m_pRecord->IsKindOf(CInstanceSiegeFortressObject::ThisClass()))
            bFree = FALSE;
        else
            pTable = GetSingleton_CShardDB()->GetTable(7);
        if (bFree && pTable)
            pTable->FreeRecord(m_pRecord);
        m_pRecord = NULL;
    }
    if (m_listTimedJob.size())
    {
        CDBTable* pTable = m_listTimedJob.front()->GetOwner();
        if (pTable)
            CDBObjectList_DetachAndClear(&m_listTimedJob, pTable);
        m_listTimedJob.clear();
    }
    m_vecInventorySlot.erase(m_vecInventorySlot.begin(), m_vecInventorySlot.end());
    ReleaseRecords(m_listItem, 4);
    ReleaseRecords(m_listBindingOption, 0x33);
    ReleaseRecords(m_listRentItemInfo, 0x34);
    m_vecAvatarSlot.erase(m_vecAvatarSlot.begin(), m_vecAvatarSlot.end());
    m_listAvatarItem.clear();
    m_dw4C = 0;
    m_dwSummonerGameID = 0;
}

// PCData::vf02 (0x431080)
void PCData::Release()
{
    if (!g_pShardDB)
        return;
    CharData::Release();
    ReleaseRecords(m_listSkill, 5);
    ReleaseRecords(m_listSkillMastery, 6);
    ReleaseRecords(m_listQuest, 0x0A);
    ReleaseRecords(m_listStaticAvatar, 0x13);
    ReleaseRecords(m_listClientConfig, 0x21);
    CharDataVector_Release(&m_vecCharData);
    m_dwGoldLow = 0;
    m_dwGoldHigh = 0;
    if (m_pChestInfo)
    {
        CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0x2F);
        if (pTable)
            pTable->FreeRecord(m_pChestInfo);
        m_pChestInfo = NULL;
    }
    if (m_mapItemEntry.size())
    {
        // The entries stay in the map; only their containers are emptied.
        for (ItemEntryMap::iterator it = m_mapItemEntry.begin(); it != m_mapItemEntry.end();
             ++it)
        {
            PCDATA_ITEM_ENTRY& entry = it->second;
            entry.vecValue.erase(entry.vecValue.begin(), entry.vecValue.end());
            ReleaseRecords(entry.listItem, 4);
        }
    }
}

// sub_431340
void MemoList_Release(CDBRecordList* pList)
{
    ReleaseRecords(*pList, 0x15);
}

// sub_4313B0
void BlockedWhispererList_Release(CDBRecordList* pList)
{
    ReleaseRecords(*pList, 0x24);
}

// sub_431420
void CharDataVector_Release(std::vector<CharData>* pVector)
{
    if (pVector->size() == 0)
        return;
    CDBTable* pCOSTable = GetSingleton_CShardDB()->GetTable(7);
    CDBTable* pItemTable = GetSingleton_CShardDB()->GetTable(4);
    if (!pCOSTable || !pItemTable)
        return;
    for (std::vector<CharData>::iterator it = pVector->begin(); it != pVector->end(); ++it)
        it->Release();
    pVector->erase(pVector->begin(), pVector->end());
}

// sub_431590
const BYTE* GameReferenceData_FindNearestStruct(const WORD* pRegion)
{
    CGameReferenceData* pRef = GetSingleton_CGameReferenceData();
    RefByIDMap& map = *(RefByIDMap*)((BYTE*)pRef + 0xB8);
    float fBest = REGION_FAR_DISTANCE;
    const BYTE* pBest = NULL;
    unsigned int nCount = map.size();
    RefByIDMap::iterator it = map.begin();
    for (unsigned int i = 0; i < nCount; ++i, ++it)
    {
        const BYTE* pEntry = it->second;
        const WORD* pEntryRegion = *(const WORD* const*)(pEntry + 0x20);
        if (!pEntryRegion || !*pEntryRegion)
            continue;
        const BYTE* pRefObj = *(const BYTE* const*)(pEntry + 0x30);
        if (!pRefObj)
            continue;
        WORD wTypeID = *(const WORD*)(pRefObj + 0x80);
        if ((wTypeID & 2) != 0 || (wTypeID & 0x1C) != 0x10)
            continue;
        WORD wEntryRegion = *pEntryRegion;
        float afOffset[2];
        RegionID::GetIndexOffset(pRegion, &wEntryRegion, afOffset);
        float fSquare = (float)((double)afOffset[0] * afOffset[0] +
                                (double)afOffset[1] * afOffset[1]);
        float fDistance = (float)sqrt(fSquare);
        if (!pBest || fBest > fDistance)
        {
            fBest = fDistance;
            pBest = pEntry;
        }
    }
    return pBest;
}

// sub_4316F0
BOOL PCData::ApplyItemEntry(CGItem* pItem)
{
    __int64 nKey = GObj_Cast(pItem)->GetID64();
    PCData::ItemEntryMap::iterator it = m_mapItemEntry.find(nKey);
    if (it == m_mapItemEntry.end())
        return TRUE;
    if (!PCDataItemEntry_Apply(pItem, &it->second))
        return FALSE;
    m_mapItemEntry.erase(it);
    return TRUE;
}

// sub_4328C0: a zero (or negative) length gives the scale 0, so the vector becomes 0 / 0 / 0.
void Vector3::Normalize()
{
    float fSquare = this->y * this->y + this->x * this->x + this->z * this->z;
    float fLength = (float)sqrt(fSquare);
    float fScale = 0.0f;
    if (fLength > 0.0f)
        fScale = 1.0f / fLength;
    this->x = this->x * fScale;
    this->y = fScale * this->y;
    this->z = fScale * this->z;
}

int RegionID::GetNeighborIndex(int nDX, int nDZ)
{
    if (abs(nDX) > 1 || abs(nDZ) > 1)
        BSAssertFail();
    if (nDX < 0 && nDZ < 0)
        return 0;
    if (nDX == 0 && nDZ < 0)
        return 1;
    if (nDX > 0 && nDZ < 0)
        return 2;
    if (nDX < 0 && nDZ == 0)
        return 3;
    if (nDX > 0 && nDZ == 0)
        return 4;
    if (nDX < 0 && nDZ > 0)
        return 5;
    if (nDX == 0 && nDZ > 0)
        return 6;
    if (nDX > 0 && nDZ > 0)
        return 7;
    return 8;
}

void RegionID::GetOffsetXZ(Vector3* pOut, const Vector3* pFrom, const Vector3* pTo,
                          const WORD* pFromRegion, const WORD* pToRegion)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) != (wTo >> 15))
    {
        pOut->x = REGION_FAR_DISTANCE;
        pOut->y = REGION_FAR_DISTANCE;
        pOut->z = REGION_FAR_DISTANCE;
        return;
    }
    if (Region_IsDungeon(wFrom))
    {
        pOut->x = pTo->x - pFrom->x;
        pOut->y = 0.0f;
        pOut->z = pTo->z - pFrom->z;
        return;
    }
    int nDZ = Region_Z(wTo) - Region_Z(wFrom);
    int nDX = Region_X(wTo) - Region_X(wFrom);
    pOut->x = (float)((double)nDX * REGION_SIZE + pTo->x - pFrom->x);
    pOut->y = 0.0f;
    pOut->z = (float)(REGION_SIZE * nDZ + pTo->z - pFrom->z);
}

void RegionID::GetOffset(Vector3* pOut, const Vector3* pTo, const Vector3* pFrom,
                        const WORD* pFromRegion, const WORD* pToRegion)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) != (wTo >> 15))
    {
        pOut->x = REGION_FAR_DISTANCE;
        pOut->y = REGION_FAR_DISTANCE;
        pOut->z = REGION_FAR_DISTANCE;
        return;
    }
    if (Region_IsDungeon(wFrom))
    {
        pOut->x = pTo->x - pFrom->x;
        pOut->y = pTo->y - pFrom->y;
        pOut->z = pTo->z - pFrom->z;
        return;
    }
    int nDZ = Region_Z(wTo) - Region_Z(wFrom);
    int nDX = Region_X(wTo) - Region_X(wFrom);
    pOut->x = (float)((double)nDX * REGION_SIZE + pTo->x - pFrom->x);
    pOut->y = pTo->y - pFrom->y;
    pOut->z = (float)(REGION_SIZE * nDZ + pTo->z - pFrom->z);
}

void RegionID::GetOffsetChecked(Vector3* pOut, const Vector3* pTo, const Vector3* pFrom,
                               const WORD* pFromRegion, const WORD* pToRegion)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) != (wTo >> 15))
    {
        BSAssertFail();
        return;
    }
    if (Region_IsDungeon(wFrom))
    {
        pOut->x = pTo->x - pFrom->x;
        pOut->y = pTo->y - pFrom->y;
        pOut->z = pTo->z - pFrom->z;
        return;
    }
    int nDZ = Region_Z(wTo) - Region_Z(wFrom);
    int nDX = Region_X(wTo) - Region_X(wFrom);
    pOut->x = (float)((double)nDX * REGION_SIZE + pTo->x - pFrom->x);
    pOut->y = pTo->y - pFrom->y;
    pOut->z = (float)(REGION_SIZE * nDZ + pTo->z - pFrom->z);
}

void RegionID::GetIndexOffset(const WORD* pFromRegion, const WORD* pToRegion, float* pOut)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) == (wTo >> 15) && !Region_IsDungeon(wFrom))
    {
        pOut[0] = (float)(Region_X(wTo) - Region_X(wFrom));
        pOut[1] = (float)(Region_Z(wTo) - Region_Z(wFrom));
        return;
    }
    pOut[1] = REGION_FAR_DISTANCE;
    pOut[0] = REGION_FAR_DISTANCE;
}

BOOL RegionID::IsNear(const WORD* pRegion1, const WORD* pRegion2)
{
    WORD w1 = *pRegion1;
    WORD w2 = *pRegion2;
    if ((w1 >> 15) != (w2 >> 15))
        return FALSE;
    if (Region_IsDungeon(w1))
        return TRUE;
    if (abs(Region_X(w2) - Region_X(w1)) > 1)
        return FALSE;
    if (abs(Region_Z(w2) - Region_Z(w1)) > 1)
        return FALSE;
    return TRUE;
}

void RegionID::Normalize(Vector3* pPos, WORD* pRegion)
{
    if (*pRegion & 0x8000)
        return;
    BYTE* pIndex = (BYTE*)pRegion;
    while (pPos->x < 0.0f)
    {
        --pIndex[0];
        pPos->x = (float)(pPos->x + REGION_SIZE);
    }
    while (pPos->z < 0.0f)
    {
        --pIndex[1];
        pPos->z = (float)(pPos->z + REGION_SIZE);
    }
    while (pPos->x >= REGION_SIZE)
    {
        ++pIndex[0];
        pPos->x = (float)(pPos->x - REGION_SIZE);
    }
    while (pPos->z >= REGION_SIZE)
    {
        ++pIndex[1];
        pPos->z = (float)(pPos->z - REGION_SIZE);
    }
}

// sub_432A10: the first observer is taken again after every call, so the loop ends only when
// the observers remove themselves.
void CPublisher::DetachAll(DWORD dwArg)
{
    for (;;)
    {
        ObserverSet::iterator it = m_setObservers.begin();
        if (it == m_setObservers.end())
            break;
        (*it)->Detach(dwArg);
    }
    m_setObservers.clear();
}

CChunkAllocatorST<CGObjRelation> CGObjRelation::s_Pool(NULL, 0, 500, "CGObjRelation");

// CGObjRelation::vf01 (0x432d50)
void CGObjRelation::Detach(DWORD dwArg)
{
    if (m_pPublisher && m_pPublisher->m_pOwner)
        GObjChar_OnObserverLeft(m_pPublisher->m_pOwner, m_pOwner, dwArg);
    CObserver::Detach(dwArg);
}

// CGObjRelation::vf02 (0x432d20)
void CGObjRelation::OnNotify(CGObjChar* pSource, DWORD dwFlags)
{
    DWORD dwBits = dwFlags & m_dwMask;
    if (dwBits && m_pOwner)
        GObjChar_OnRelationNotify(m_pOwner, pSource, dwBits);
}

// CGObjRelation::vf03 (0x432c70)
void CGObjRelation::Release()
{
    if (m_bInUse)
    {
        m_bInUse = false;
        s_Pool.Free(this);
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "CGObjRelation");
        BSAssertFail();
    }
}

// sub_432C40
CGObjRelation* CGObjRelation::Create()
{
    CGObjRelation* pRelation = s_Pool.Alloc();
    pRelation->m_bInUse = true;
    return pRelation;
}

// sub_432C50
void CGObjRelation::Destroy(CGObjRelation** ppRelation)
{
    CGObjRelation* pRelation = *ppRelation;
    if (!pRelation)
        return;
    if (pRelation->m_bInUse)
    {
        pRelation->m_bInUse = false;
        s_Pool.Free(pRelation);
    }
    *ppRelation = NULL;
}

// ---------------------------------------------------------------------------------------------

// sub_432D90
CGObjRelationMgr::CGObjRelationMgr()
{
    m_pOwner = NULL;
}

// sub_432E80
CGObjRelationMgr::~CGObjRelationMgr()
{
    Release();
}

// sub_432F00
BOOL CGObjRelationMgr::Init(CGObjChar* pOwner)
{
    if (!pOwner)
        BSAssertFail();
    m_pOwner = pOwner;
    if (GObjChar_IsPC(pOwner) == 1)
    {
        m_vecRelation.resize(7);                // sub_4335B0
        for (int i = 0; i < 7; ++i)
            m_vecRelation[i].SetOwner(pOwner);
    }
    m_Publisher.m_pOwner = pOwner;
    return TRUE;
}

// sub_432F90
void CGObjRelationMgr::Release()
{
    for (size_t i = 0; i < m_vecRelation.size(); ++i)
        m_vecRelation[i].Detach(0);
    m_Publisher.DetachAll(0);
    m_pOwner = NULL;
    m_vecRelation.clear();
    for (ObjObserverSet::iterator it = m_set2C.begin(); it != m_set2C.end(); ++it)
        (*it)->Detach(0);
    m_set2C.clear();
}

// sub_433100
void CGObjRelationMgr::Reset()
{
    for (size_t i = 0; i < m_vecRelation.size(); ++i)
        m_vecRelation[i].Detach(0);
    m_Publisher.DetachAll(0);
    m_vecRelation.clear();
    for (ObjObserverSet::iterator it = m_set2C.begin(); it != m_set2C.end(); ++it)
        (*it)->Detach(0);
    m_set2C.clear();
}

// sub_433270
void CGObjRelationMgr::Notify(DWORD dwFlags)
{
    CPublisher::ObserverSet& observers = m_Publisher.m_setObservers;
    CPublisher::ObserverSet::iterator it = observers.begin();
    while (it != observers.end())
    {
        CGObjRelation* pRelation = static_cast<CGObjRelation*>(*it);
        ++it;
        if ((dwFlags & 1) && pRelation->m_nRange != -1)
        {
            BOOL bLeave = TRUE;
            CGObjChar* pObserver = pRelation->m_pOwner;
            if (pObserver)
            {
                Vector3 vOffset;
                ObjRelation_GetOffset(&vOffset, m_pOwner, pObserver);
                float fSquare = vOffset.y * vOffset.y + vOffset.x * vOffset.x
                              + vOffset.z * vOffset.z;
                double dDistance = sqrt(fSquare);
                if (!((double)(DWORD)pRelation->m_nRange < dDistance))
                    bLeave = FALSE;
            }
            if (bLeave)
            {
                pRelation->Detach(1);
                // BUG(GS-140): lower_bound instead of find: asserts while any observer with a
                // higher address is still registered.
                if (observers.lower_bound(pRelation) != observers.end())
                    BSAssertFail();
                continue;
            }
        }
        pRelation->OnNotify(m_pOwner, dwFlags);
    }

    if (!(dwFlags & 1) || m_vecRelation.empty())
        return;
    CGObjRelation* pRelation = GetRelation(0);
    if (!pRelation)
        return;
    int nRange = pRelation->m_nRange;
    if (nRange == -1 || !pRelation->m_pPublisher)
        return;
    CGObjChar* pTarget = pRelation->m_pPublisher->m_pOwner;
    if (pTarget)
    {
        Vector3 vOffset;
        ObjRelation_GetOffset(&vOffset, m_pOwner, pTarget);
        float fLength = vOffset.Length();
        if (!((double)(DWORD)nRange < fLength))
            return;
    }
    DetachFirst(1);
}

// sub_432B50
void CGObjRelationMgr::DetachFirst(DWORD dwArg)
{
    if (m_vecRelation.empty())
        BSAssertFail();
    if (m_vecRelation.empty())
    {
        BSAssertFail();
        return;
    }
    m_vecRelation[0].Detach(dwArg);
}

// sub_432BD0
CGObjRelation* CGObjRelationMgr::GetRelation(int nIndex)
{
    if (m_vecRelation.empty())
        BSAssertFail();
    if (nIndex >= 0 && (size_t)nIndex < m_vecRelation.size())
        return &m_vecRelation[nIndex];
    BSAssertFail();
    return NULL;
}
