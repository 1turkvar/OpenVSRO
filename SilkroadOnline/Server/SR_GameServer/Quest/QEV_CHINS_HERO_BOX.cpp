#include "SR_GameServer/Quest/QEV_CHINS_HERO_BOX.h"

// QEV_CHINS_HERO_BOX.cpp: the event QEV_CHINS_HERO_BOX (0x914420 .. 0x915420).

// CQEV_CHINS_HERO_BOX::vf21 (0x914E90): the stores in the binary's order.
int CQEV_CHINS_HERO_BOX::SetupConfig()
{
    m_afRatio[0] = 2.2042f;
    m_nPayItemCount = 9;
    m_nRatioCount = 9;
    m_afRatio[1] = 5.0f;
    m_apszPayItem[0] = "ITEM_ETC_HP_SPOTION_01";
    m_afRatio[2] = 42.5f;
    m_apszPayItem[1] = "ITEM_ETC_HP_SPOTION_01";
    m_apszPayItem[2] = "ITEM_ETC_HP_SPOTION_01";
    m_afRatio[3] = 20.0f;
    m_apszPayItem[3] = "ITEM_ETC_HP_SPOTION_01";
    m_apszPayItem[4] = "ITEM_ETC_HP_SPOTION_01";
    m_afRatio[4] = 23.0f;
    m_apszPayItem[5] = "ITEM_ETC_HP_SPOTION_01";
    m_apszPayItem[6] = "ITEM_ETC_HP_SPOTION_01";
    m_afRatio[5] = 5.6666f;
    m_apszPayItem[7] = "ITEM_ETC_HP_SPOTION_01";
    m_apszPayItem[8] = "ITEM_ETC_HP_SPOTION_01";
    m_afRatio[6] = 1.0625f;
    m_dwID = 10144;
    m_dwTalkMenuItem = (DWORD)(DWORD_PTR)"SN_QET_TQ_TREASUREBOX4";
    m_afRatio[7] = 0.5666f;
    m_byGlobalEvent = 1;
    m_pszNPCCodeName = "NPC_TQ_TREASUREBOX4";
    m_afRatio[8] = 0.0001f;
    m_apszDropItem[0] = "ITEM_ETC_TREASUREBOX_KEY_HERO";
    m_adw878[0] = (DWORD)(DWORD_PTR)"SN_TALK_QEV_CH_EVENT_KISAENG_070214_B";
    m_afDropRatio[0] = 0.025f;
    m_adw878[1] = (DWORD)(DWORD_PTR)"SN_TALK_COMMON_EXIT";
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_TQ_TREASUREBOX4_QS";
    m_psz854 = "SN_TALK_QET_TQ_TREASUREBOX_04";
    m_psz858 = "SN_TALK_QET_TQ_TREASUREBOX_05";
    return 1;
}
