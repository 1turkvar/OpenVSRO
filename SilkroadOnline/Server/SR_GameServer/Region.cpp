#include "SR_GameServer/Region.h"

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"         // g_pBSNet
#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "SR_GameServer/Game.h"                    // CGame::RemoveObject
#include "SR_GameServer/GameExtern.h"              // DBTable_CreateBoundHelper, GObjFactory_CreateNPC
#include "SR_GameServer/GameNet.h"                 // GameMsg_Alloc
#include "SR_GameServer/GameServerExtern.h"        // g_pGame
#include "SR_GameServer/GObjChar.h"                // DBTable_ReleaseRecord
#include "SR_GameServer/Map.h"                     // Region_WriteTime, Region_CollectCells

BS_IMPLEMENT_RUNTIME_CLASS(CRegion, NULL, NULL, NULL)

// ---------------------------------------------------------------------------------------------
// CRegion

CRegion::CRegion(WORD wRegionID)
    : m_wTime(0)
{
    m_nType = -1;
    m_wRegionID = wRegionID;
    m_pRef = NULL;
    m_dw0C = 0;
    m_dw14 = 0;
}

BOOL CRegion::Initialize(const void* pRef, DWORD /*dwLayerCount*/)
{
    m_pRef = pRef;
    return TRUE;
}

BOOL CRegion::CanEnter(CGObj* /*pObj*/, CRegion* /*pOldRegion*/)
{
    return m_dw0C != 0;
}

int CRegion::Activate(const WORD* pwWorldLayer)
{
    if (!m_pRef)
        BSAssertFail();
    LinkNeighbours(pwWorldLayer);
    BuildBlocks();
    // The original returns what slot 16 leaves in eax (no defined value; 0 here).
    return 0;
}

DWORD CRegion::CollectBlocks(const DWORD* /*pdwWorldLayer*/, const GOBJ_PLACE* /*pPlace*/,
                             float /*fRadius*/, MsgBlockVector* /*pOut*/)
{
    // An empty function: eax stays what the caller loaded (0 here).
    return 0;
}

LONG CRegion::SetTime(const WORD* pwTime)
{
    m_wTime = *pwTime;
    CMsg* pMsg = GameMsg_Alloc(0x3809);
    pMsg->WriteBytes(&m_wTime, 2);
    SendToLayer(0xFFFF, pMsg);
    pMsg->SkipRemaining();
    return g_pBSNet->ReleaseMsg(pMsg);
}

BOOL CRegion::CreateNPCs(WORD /*wWorldLayer*/)
{
    return FALSE;
}

CMsgBlock* CRegion::GetBlock(UINT /*nIndex*/)
{
    return NULL;
}

void* CRegion::GetCellData(UINT /*nRow*/, UINT /*nColumn*/)
{
    return NULL;
}

int CRegion::GetLayerPCCountAt(DWORD dwWorldLayer, GOBJ_PLACE place)
{
    CMsgBlock* pBlock = FindBlock(place);
    if (!pBlock)
        return 0;
    return pBlock->GetLayerPCCount((const WORD*)&dwWorldLayer);
}

int CRegion::GetObjLayerPCCountAt(CGObj* pObj, GOBJ_PLACE place)
{
    CMsgBlock* pBlock = FindBlock(place);
    if (!pBlock)
        return 0;
    return pBlock->GetObjLayerPCCount(pObj);
}

BOOL CRegion::CreateRefNPCs(WORD wWorldLayer)
{
    CShardDB* pDB = g_pShardDB;
    if (!pDB)
    {
        BSAssertFail();
        pDB = g_pShardDB;
    }
    CDBTable* pTable = pDB->GetTable(27);
    if (!pTable)
        return FALSE;

    // The spawn entries of the reference region (+0x90; each entry +8 the ID of the record).
    const std::vector<const BYTE*>& vecSpawn =
        *(const std::vector<const BYTE*>*)((const BYTE*)m_pRef + 0x90);
    for (UINT i = 0; i < vecSpawn.size(); ++i)
    {
        const BYTE* pSpawn = vecSpawn[i];
        if (!pSpawn)
            BSAssertFail();
        CDBRecord* pRecord = DBTable_CreateBoundHelper(pTable);
        DWORD dwID = *(const DWORD*)(pSpawn + 8);
        *(DWORD*)((BYTE*)pRecord + 0x20) = dwID;
        if (!dwID)
            BSAssertFail();
        if (wWorldLayer == 0xFFFF)
            BSAssertFail();
        CGObjChar* pNPC = GObjFactory_CreateNPC(wWorldLayer, pRecord, NULL, NULL, 1);
        if (!pNPC)
        {
            DBTable_ReleaseRecord(pTable, pRecord);
            return FALSE;
        }

        // The position block +0xD8 of the NPC's reference object: +0 the region (through a
        // pointer), +4 the angle in degrees, +6 / +8 / +A x, y, z.
        const BYTE* pRefObj = *(const BYTE* const*)((const BYTE*)pNPC->m_pRecord + 0x18);
        const BYTE* pPos = pRefObj + 0xD8;
        if (pPos == NULL)
            BSAssertFail();
        GOBJ_PLACE place;
        place.dw00 = 0;
        place.dw04 = 0;
        place.wRegionID = **(const WORD* const*)pPos;
        place.w0A = 0;          // the original leaves the stack's high WORD here

        place.x = (float)*(const short*)(pPos + 6);
        place.y = (float)*(const short*)(pPos + 8);
        place.z = (float)*(const short*)(pPos + 10);
        float fAngle = (float)((double)*(const WORD*)(pPos + 4) * 0.01745329238474369);
        if (!pNPC->EnterWorld(wWorldLayer, place, place, fAngle, 1))
        {
            if (!g_pGame)
                BSAssertFail();
            g_pGame->RemoveObject(pNPC);
            return FALSE;
        }
    }
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// The region slots of the earlier parts (the regions of Map_FindRegion are void*)

int GameRegion_Enter(void* pRegion, CGObj* pObj, void* pOldRegion)
{
    return ((CRegion*)pRegion)->CanEnter(pObj, (CRegion*)pOldRegion);
}

void* GameRegion_GetLink(void* pRegion, GOBJ_PLACE place)
{
    return ((CRegion*)pRegion)->FindBlock(place);
}

int GameRegion_Slot11(void* pRegion)
{
    return ((CRegion*)pRegion)->IsActive();
}

int Region_IsActive(CRegion* pRegion)
{
    return pRegion->IsActive();
}

void Region_WriteTime(CRegion* pRegion, int nOne, CMsg* pMsg)
{
    pRegion->SendToLayer((WORD)nOne, pMsg);
}

// The blocks go into a vector of void* (the same layout as MsgBlockVector).
void* Region_CollectCells(void* pRegion, DWORD* pdwWorldLayer, const GOBJ_PLACE* pPlace,
                          float fRadius, std::vector<void*>* pVec)
{
    return (void*)(DWORD_PTR)((CRegion*)pRegion)->CollectBlocks(
        pdwWorldLayer, pPlace, fRadius, reinterpret_cast<MsgBlockVector*>(pVec));
}
