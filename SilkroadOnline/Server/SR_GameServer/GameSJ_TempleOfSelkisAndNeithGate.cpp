#include "SR_GameServer/GameSJ_TempleOfSelkisAndNeithGate.h"

#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf

// 0xD161F4 (dynamic initializer sub_674D70, atexit destructor sub_975750).
CGame_ScheduleExecutor g_GameScheduleExecutor;

// ---------------------------------------------------------------------------------------------
// CGameSJ_ChinsTomb (chunk 60)

// CGameSJ_ChinsTomb::vf02
NewSchedule::IScheduleJob* CGameSJ_ChinsTomb::CreateInstance()
{
    CGameSJ_ChinsTomb* pJob = new CGameSJ_ChinsTomb;
    m_pInstance = pJob;
    return pJob;
}

// CGameSJ_ChinsTomb::vf08. CMsg::Read returns the message in the rewrite; the binary's al of
// the second read is not kept (1 here).
BOOL CGameSJ_ChinsTomb::OnBeginMsg(CMsg* pMsg, DWORD /*dwArg2*/)
{
    if (!pMsg)
    {
        return LogPrintf(0x2000001, "ScheduleJob : Msg is NULL - Start(State) %s(Define)",
                         m_Info.strDefine.c_str());
    }
    pMsg->Read(m_w70);
    pMsg->Read(m_w72);
    return TRUE;
}
