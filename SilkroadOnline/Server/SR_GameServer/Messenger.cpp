#include "SR_GameServer/Messenger.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"          // AQ_CharDataLoader
#include "SR_GameServer/GameServerExtern.h"    // CMainProcess::SendToShardManager
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/OverlappedJobMgr.h"
#include "SR_GameServer/Transaction.h"         // Transaction_NewMsg7C00
#include "SR_GameServer/MessengerMgr.h"

// ---------------------------------------------------------------------------------------------
// CMessenger

// 0x5D6230 / 0x5D6300: SR_ShardManager's code (CMessenger::ctor / dtor).
CMessenger::CMessenger()
{
    m_pPC = NULL;
}

CMessenger::~CMessenger()
{
}

// sub_5D61E0
void CMessenger::FreePtr(CMessenger*& pMessenger)
{
    if (pMessenger)
    {
        if (pMessenger->m_bInUse)
        {
            pMessenger->m_bInUse = 0;
            s_Pool.Free(pMessenger);
        }
        pMessenger = NULL;
    }
}
