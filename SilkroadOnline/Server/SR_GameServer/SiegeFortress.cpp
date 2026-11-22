#include "SR_GameServer/SiegeFortressCommon.h"

#include <map>
#include <string>

#include "BSLib/Util/TimeSpan.h"
#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery_Siege.h"             // AQ_Siege
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"          // CGObjPC::GetGuildID
#include "SR_GameServer/Game.h"                // CGame::GetGameServerIDByIndex
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "SR_GameServer/GObjRelationMgr.h"
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GObj.h"                // GObj_Cast
#include "SR_GameServer/GObjPC.h"              // AllocMsgForPeer / SendMsgToPeer
#include "SR_GameServer/GObjSiegeStruct.h"
#include "SR_GameServer/Guild.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/InstanceItem.h"

// sub_62E1B0 (with sub_63C280, the record's Introduction setter: compare, assign, dirty group 7;
// the copy is passed by value and freed there).
void CSiegeFortress::SetIntroduction(const std::string* pText)
{
    if (m_pRecord)
    {
        std::string strText(*pText, 0, std::string::npos);
        m_pRecord->SetColumn(&InstanceSiegeFortressData::Introduction, strText);
    }
}
