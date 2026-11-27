#include "SR_GameServer/Quest/QEV_CH_EVENT_KISAENG_070919.h"
#include "SR_GameServer/Quest/QEV_WINTER_EVENT_2009_Event.h"
#include "SR_GameServer/Quest/QEV_CH_EVENT_KISAENG_081201.h"
#include "SR_GameServer/Quest/BasicQuest.h"

#include <map>
#include "SR_GameServer/Quest/QEV_WINTER_EVENT_2009.h"
#include "SR_GameServer/Quest/QEV_ALL_BASIC_0.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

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

// sub_878050 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_0", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_0, g_QEV_ALL_BASIC_0, "QEV_ALL_BASIC_0")

// CQEV_ALL_BASIC_0::vf23 (0x878600; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_0, "SN_TALK_QEV_ALL_BASIC_0_03")

// sub_8764C0 (the dynamic initializer; template Q010): CNormalEvent::ctor with "QEV_CH_EVENT_KISAENG_081201", then
// the vftable of the class.
QUEST_SCRIPT_OBJECT(CQEV_CH_EVENT_KISAENG_081201, g_QEV_CH_EVENT_KISAENG_081201, "QEV_CH_EVENT_KISAENG_081201")

// sub_876D80 (the dynamic initializer; template Q010): CNormalEvent::ctor with "QEV_WINTER_EVENT_2009", then
// the vftable of the class.
QUEST_SCRIPT_OBJECT(CQEV_WINTER_EVENT_2009, g_QEV_WINTER_EVENT_2009, "QEV_WINTER_EVENT_2009")

// sub_875EC0 (the dynamic initializer; template Q010): CNormalEvent::ctor with "QEV_CH_EVENT_KISAENG_070919", then
// the vftable of the class.
QUEST_SCRIPT_OBJECT(CQEV_CH_EVENT_KISAENG_070919, g_QEV_CH_EVENT_KISAENG_070919, "QEV_CH_EVENT_KISAENG_070919")

// CQEV_ALL_BASIC_0::vf55 (0x8780C0; template Q014): SetupConfig.
QEV_ALL_BASIC_SETUP(CQEV_ALL_BASIC_0, "QEV_ALL_BASIC_0", 1)
