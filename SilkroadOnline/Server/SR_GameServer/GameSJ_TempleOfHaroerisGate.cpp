#include "SR_GameServer/GameSJ_TempleOfSelkisAndNeithGate.h"

#include <string>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/EventArg.h"            // CGameWorldMgr::FindByCodeName
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GameWorld.h"           // CGameWorld::SendToInstance
#include "SR_GameServer/GameWorldExtern.h"     // GetSingleton_CPublicInstanceWorldMgr
#include "SR_GameServer/GObj.h"                // GameReferenceData_FindWorldRef
#include "SR_GameServer/PublicInstance.h"      // CPublicInstanceWorldMgr::UnbindWorldLayer

// GameSJ_TempleOfHaroerisGate.cpp: CGameSJ_TempleOfHaroerisGate (0x67C1E0 .. 0x67D0C0; the
// class is declared in GameSJ_TempleOfSelkisAndNeithGate.h, its slot 2 and the gate bytes live
// in GameSJ_TempleOfSelkisAndNeithGate.cpp by their addresses). Chunk 81; slots 7 / 9 and
// sub_67C800 come with chunks 95 / 111.

namespace
{

const WORD MSG_TEMPLE_WORLD_NOTIFY  = 0x300C;

const WORD TEMPLE_WORLD_NOTIFY_KIND = 0x0C17;

}  // namespace

// CGameSJ_TempleOfHaroerisGate::vf05
BOOL CGameSJ_TempleOfHaroerisGate::OnBegin()
{
    LogPrintf(GameSJ_ScheduleLogLevel(), "Scheduleing : CGameSJ_TempleOfHaroerisGate is Start !");
    GameSJ_LogSchedule(this);
    return TRUE;
}

// CGameSJ_TempleOfHaroerisGate::vf10. CMsg::Read returns the message in the rewrite; the binary
// returns the last read's al (1 here).
BOOL CGameSJ_TempleOfHaroerisGate::OnEndMsg(CMsg* pMsg, DWORD /*dwArg2*/)
{
    if (!pMsg)
    {
        return LogPrintf(0x2000001, "ScheduleJob : Msg is NULL - End(State) %s(Define)",
                         m_Info.strDefine.c_str());
    }
    BYTE byUnused;
    pMsg->Read(byUnused);
    pMsg->Read(m_wWorld);
    pMsg->Read(m_wLayer);
    pMsg->Read(m_by71);
    pMsg->Read(m_by73);
    return TRUE;
}

// sub_67C6E0 (the twin of CGameSJ_TempleOfSelkisAndNeithGate::NotifyTempleWorld). The message
// from the pool (slot 18) is not checked for NULL.
void CGameSJ_TempleOfHaroerisGate::NotifyTempleWorld()
{
    CGameWorld* pWorld =
        GetSingleton_CGameWorldMgr()->FindByCodeName(std::string("INS_TEMPLE_DEFAULT", 18));
    if (!pWorld || !pWorld->GetRefRow())
        return;
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_TEMPLE_WORLD_NOTIFY);
    WORD wKind = TEMPLE_WORLD_NOTIFY_KIND;
    pMsg->WriteBytes(&wKind, 2);
    pMsg->WriteBytes(&m_by71, 1);
    pMsg->WriteBytes(&m_by72, 1);
    pWorld->SendToInstance(1, pMsg);
}

// ---------------------------------------------------------------------------------------------
// Chunk 95: the end of the job

// CGameSJ_TempleOfHaroerisGate::vf07. The binary returns 1.
void CGameSJ_TempleOfHaroerisGate::OnEnd(CDateTime& /*now*/)
{
    CloseGates();
    LogPrintf(GameSJ_ScheduleLogLevel(), "Scheduleing : CGameSJ_TempleOfHaroerisGate is End !");
    GameSJ_LogSchedule(this);
}

// sub_67CF10. The notice is allocated first.
int CGameSJ_TempleOfHaroerisGate::CloseGates()
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_TEMPLE_WORLD_NOTIFY);
    WORD wWorld = m_wWorld;
    WORD wLayer = m_wLayer;
    GameReferenceData_FindWorldRef(GetSingleton_CGameReferenceData(), wWorld);
    GetSingleton_CPublicInstanceWorldMgr()->UnbindWorldLayer(wWorld, wLayer);
    std::string strName("Haroeris", 8);
    BYTE by71 = m_by71;
    BYTE by73 = m_by73;
    LogPrintf(GameSJ_ScheduleLogLevel(), "[%s] Temple gate is now closed!!", strName.c_str());
    WORD wKind = 0x0C19;
    pMsg->WriteBytes(&wKind, 2);
    pMsg->WriteBytes(&by71, 1);
    pMsg->WriteBytes(&by73, 1);
    GetSingleton_CGameWorldMgr()->Broadcast(pMsg);
    return 0;
}
