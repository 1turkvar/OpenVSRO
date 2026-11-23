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

// sub_872040
sQuestMission3::sQuestMission3()
{
    m_by19 = 0;
    m_by6A = 0;
    for (int i = 0; i < 10; ++i)
    {
        m_adw1A[i] = 0;
        m_adw6B[i] = 0;
    }
    m_dw10C = 1;
    m_byBF = 0;
    m_by110 = 0;
    m_dw111 = 1;
    m_dw115 = 0;
    m_dw119 = 0;
    m_dw11D = 0;
}

// sub_8720D0
sQuestMission4::sQuestMission4()
{
    for (int i = 0; i < 11; ++i)
        m_adw19[i] = 0;
    m_dw6D = 0;
}

// sub_872110
sQuestMission6::sQuestMission6()
{
    m_by1D = 0;
    m_by6A = 0;
    m_dw6B = 1;
    for (int i = 0; i < 14; ++i)
        m_adw6F[i] = 0;
}

// sub_872170
sQuestMission8::sQuestMission8()
{
    m_dw71 = 1;
    m_dw75 = 1;
    m_by79 = 0;
    m_dw7A = 0;
}
