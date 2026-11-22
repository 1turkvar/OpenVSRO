#include "SR_GameServer/PotionRecovery.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjExtern.h"

#include "SR_GameServer/GItemExpendable.h"
#include <math.h>
#include <time.h>
#include <strsafe.h>
#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/IBSNet.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefDataMisc.h"
#include "ServerCommon/GuildCommon.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/Guild.h"
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/OpenMarketAgent.h"
#include "SR_GameServer/AsyncJobMgr.h"
#include "SR_GameServer/AsyncQuery_Siege.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GCharAbnormalStatusMgr.h"
#include "SR_GameServer/EventHandlers.h"
#include "SR_GameServer/AsyncQuery_LogWriter.h"
#include "NavMesh_new/RegionManagerBody.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/AsyncQuery_Storage.h"
#include "SR_GameServer/AsyncQuery_TimedJob.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GItemCOSSummoner.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/GItemMonsterCapsule.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjSiegeObject.h"
#include "SR_GameServer/GObjSiegeStruct.h"
#include "SR_GameServer/GSkillObject.h"
#include "SR_GameServer/GStorageOP.h"

namespace
{

inline CInstanceItem* GItemExpendable_Record(CGItem* pItem)
{
    return static_cast<CInstanceItem*>(pItem->m_pRecord);
}

// The stack count column (Data, +0x38) through the plain record setter.
inline void GItemExpendable_StoreCount(CGItem* pItem, int nCount)
{
    GItemExpendable_Record(pItem)->SetColumn(&InstanceItemData::Data, nCount);
}

}  // namespace

int GItem_SetCount(CGItem* pItem, int nCount)
{
    GItemExpendable_StoreCount(pItem, nCount);
    return nCount;
}

POTION_RECOVERY::POTION_RECOVERY(int nTotal)
{
    nAmount = nTotal / 5;
    nTicks = 4;
    if (nAmount <= 0)
        BSAssertFail();
    if (nAmount < 1)
        nAmount = 1;
    else if (nAmount >= 1000000)
        nAmount = 1000000;
}

int CPotionRecovery::GetQueued(int nIndex)
{
    int nSum = 0;
    RecoveryList& list = m_list[nIndex];
    for (RecoveryList::iterator it = list.begin(); it != list.end(); ++it)
        nSum += it->nTicks * it->nAmount;
    return nSum;
}
