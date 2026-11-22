#include "SR_GameServer/Quest/BasicQuest.h"

#include <map>
#include "SR_GameServer/Quest/QEV_WINTER_EVENT_2009.h"

// sub_871BF0
sQuestRewardItem::sQuestRewardItem()
{
    m_dwItemObjID = 0;
    m_dw04 = 0;
    m_dw08 = 0;
    m_strRentCodeName.clear();
}

// sub_871C60
sQuestRewardGroupItem::sQuestRewardGroupItem()
{
    m_str00.clear();
    m_strRentCodeName.clear();
    m_dw1C = 0;
    m_dw20 = 0;
    m_dwItemObjID = 0;
}
