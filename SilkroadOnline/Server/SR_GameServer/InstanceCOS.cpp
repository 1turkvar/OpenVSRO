#include "SR_GameServer/AsyncQuery_CharDataLoader.h"

#include "BSLib/Util/DateTimeUtil.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/Lobby.h"
#include "SR_GameServer/WhisperManager.h"

#include <strsafe.h>

#include "SR_GameServer/AsyncQuery.h"
#include "BSLib/Util/TimeSpan.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "SR_GameServer/MainProcess.h"

namespace
{

// ---------------------------------------------------------------------------------------------
// The slot lists


// The body of sub_44A9D0 and sub_44A830.
void CopySlots(CDBRecordList* pSlots, std::vector<DWORD>* pVector)
{
    pVector->resize(pSlots->size(), 0);
    size_t i = 0;
    for (CDBRecordList::iterator it = pSlots->begin(); it != pSlots->end(); ++it, ++i)
        pVector->at(i) = static_cast<CInstanceSlot*>(*it)->GetSlot();
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// AQ_GameWorld

void GS_FormatTimestamp(std::string* pstrOut, const TIMESTAMP_STRUCT* pTime)
{
    char szText[0x100];
    if (StringCchPrintfA(szText, 0x100, "%d-%02d-%02d %02d:%02d:%02d", pTime->year,
                         pTime->month, pTime->day, pTime->hour, pTime->minute, pTime->second))
    {
        BSAssertFail();
        return;
    }
    pstrOut->assign(szText, strlen(szText));
}

void SlotList_ToVector(CDBRecordList* pSlots, CharData::ValueVector* pVector)
{
    CopySlots(pSlots, pVector);
}

void CharData_SetItemSlots(int bAvatar, CharData* pData, CDBRecordList* pSlots)
{
    if (bAvatar == 0)
        SlotList_ToVector(pSlots, &pData->m_vecInventorySlot);
    else if (bAvatar == 1)
        SlotList_ToVector(pSlots, &pData->m_vecAvatarSlot);
    else
        BSAssertFail();
}

void ItemEntry_SetSlots(PCDATA_ITEM_ENTRY* pEntry, CDBRecordList* pSlots)
{
    CopySlots(pSlots, &pEntry->vecValue);
}
