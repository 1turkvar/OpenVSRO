#include "SR_GameServer/BoxOffice.h"

#include "BSLib/BSDebug.h"
#include "ServerCommon/PoolObject.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/EventArg.h"             // CGameWorldMgr
#include "SR_GameServer/EventHandlers.h"
#include "SR_GameServer/Game.h"                 // CGame::FindPCByJID / FindObjectByID
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"       // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/TradeMgr.h"             // Trs_PostWaitResponse

// BoxOffice.cpp: CWicket (0x601CF0 .. 0x6043C0 of SR_GameServer).

// sub_601D70
CWicket::CWicket()
{
    m_Key.wWorldID = 1;
    m_Key.wLayerID = 1;
    m_listJID.clear();
    *(DWORD*)&m_Key = 0;
    m_dw0C = 0;
}

// CWicket::vf00
void CWicket::Release()
{
    PoolObject_Release(this, "CWicket");
}

// CWicket::dtor
CWicket::~CWicket()
{
}

// CWicket::vf02
void CWicket::Init(const DWORD* pdwWorldKey, DWORD dwArg, const sGameWorldCreateParam* pParam)
{
    *(DWORD*)&m_Key = *pdwWorldKey;
    m_dw0C = dwArg;
    pParam->CopyTo(m_Param);
    CollectMembers();
    EnterMembers();
}

// CWicket::vf03
void CWicket::Reset()
{
    Clear();
}

// CWicket::vf04: the player is looked up again for the move (CGame's JID map, the game
// asserted).
void CWicket::OnTicketCreated(DWORD dwJID, const WICKET_TICKET* pTicket)
{
    if (m_Param.m_b12 == 4)
    {
        if (!CGame::FindPCByJID(dwJID))
        {
            LogPrintf(0x2000001,
                      "Dump in CWicket::OnTicketCreated WorldID = %d , LayerID = %d, Line %d",
                      pTicket->dwWorldID, pTicket->dwLayerID, 297);
            BSAssertFail();
            return;
        }
    }
    if (pTicket->byMove != 1)
        return;
    CGObjPC* pPC = CGame::FindPCByJID(dwJID);
    if (!pPC)
    {
        LogPrintf(0x2000001,
                  "Dump in CWicket::OnTicketCreated WorldID = %d , LayerID = %d, Line %d",
                  pTicket->dwWorldID, pTicket->dwLayerID, 316);
        BSAssertFail();
        return;
    }
    float fZ = (float)pTicket->nZ;
    float fY = (float)pTicket->nY;
    float fX = (float)pTicket->nX;
    pPC->MoveTo((DWORD*)&m_Key, pTicket->wRegionID, fX, fY, fZ, 2);
}

// CWicket::vf06
void CWicket::OnAnswer(DWORD dwObjID, BYTE byAnswer)
{
    BYTE byState = m_Param.m_b12;
    if (byState != 3 && byState != 2)
        BSAssertFail();
    if (byAnswer != 1)
    {
        if (m_Param.m_b12 != 2)
            return;
        if (byAnswer)
            BSAssertFail();
    }
    CGObjChar* pObj = CGame::FindObjectByID(dwObjID);
    if (!pObj)
    {
        BSAssertFail();
        return;
    }
    if (pObj->GetLifeState() != 1)
        return;
    if (!pObj->GetEventHandlers()->IsEventBlocked(1, 24))
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)pObj);
        arg.WriteDWORD(*(DWORD*)&m_Key);
        if (pObj->GetEventHandlers()->Fire(1, 24, &arg) == 3)
            return;
    }
    EnterInstance(pObj, byAnswer == 1);
}

// CWicket::vf11: the players of the list are looked up in CGame's JID map (the game asserted
// for each); an iterator past the end throws (STL_list_Xran_50).
void CWicket::EnterMembers()
{
    switch (m_Param.m_b12)
    {
    case 1:
    case 4:
    {
        CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(m_Key.wWorldID);
        if (!pWorld)
            BSAssertFail();
        if (!pWorld->GetLayer(m_Key.wLayerID))
            BSAssertFail();
        BYTE bFirstState = m_Param.m_b12 == 1;
        for (std::list<DWORD>::iterator it = m_listJID.begin(); it != m_listJID.end(); ++it)
        {
            CGObjPC* pPC = CGame::FindPCByJID(*it);
            if (pPC)
                EnterInstance(pPC, bFirstState);
        }
        return;
    }
    case 2:
    case 3:
    {
        CGObjPC* pTarget = CGame::FindPCByJID(m_Param.m_dw0);
        if (!pTarget)
            return;
        EnterInstance(pTarget, 1);
        for (std::list<DWORD>::iterator it = m_listJID.begin(); it != m_listJID.end(); ++it)
        {
            CGObjPC* pPC = CGame::FindPCByJID(*it);
            if (pPC && pPC != pTarget)
            {
                Trs_PostWaitResponse(7, (DWORD)&m_Param, pPC, pTarget->m_dwGameID,
                                     *(DWORD*)&m_Key, 0, 0, 0);
            }
        }
        return;
    }
    case 5:
        return;
    default:
        BSAssertFail();
        return;
    }
}

// CWicket::vf12 (the vector's clear is sub_44B4E0)
void CWicket::Clear()
{
    m_listJID.clear();
    *(DWORD*)&m_Key = 0;
    m_dw0C = 0;
    m_Param.m_dw0 = 0;
    m_Param.m_dw8 = 0;
    m_Param.m_b12 = 0;
    m_Param.m_b13 = 0;
    m_Param.m_dwDuration = 0;
    m_Param.m_dwEmptyRemainTime = 0;
    m_Param.m_b24 = 0;
    m_Param.m_b4 = 1;
    m_Param.m_vecParam.clear();
}
