#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/Quest/BasicQuest.h"

class IGObj;

// QHwan16.h (C135): the quests QNO_CH_HWAN_1_6 and QNO_EU_HWAN_1_6. The binary has the same code
// twice (one copy per .obj) with the texts and NPCs of the quest: after QNO_<CH|EU>_HWAN_1_5
// (level and party level 95) the first NPC gives the quest and the second NPC takes
// ITEM_QNO_CH_HWAN_1_5_02 (both quests use the CH item; a deliver mission with two talk pages
// and the pay of the quest). Two differences: the setup puts the second NPC into
// m_vecMissionNPC (CH) or m_vecNPC2 (EU), and the inventory-full page of slot 103 uses the
// second NPC's handler m_adwNPCHandler01[1] (CH) or the mission's m_adw93[10] (EU; from the
// asm). The rewrite keeps the code once as the template CQHwan16<TQuest> (QHwan16.inl),
// instantiated by each quest's .cpp; TQuest supplies s_Text (below).

// The texts of a HWAN_1_6 quest (the CH values in the comments).
struct sQHwan16Text
{
    const char* pszPreQuest;        // "QNO_CH_HWAN_1_5"
    const char* pszFirstNPC;        // "NPC_CH_SHAMAN" (EU: "NPC_EU_WITCH")
    const char* pszSecondNPC;       // "NPC_CH_GENARAL" (EU: "NPC_EU_GENERAL")
    const char* pszFirstTitle;      // "SN_NPC_CH_SHAMAN_QS"
    const char* pszSecondTitle;     // "SN_NPC_CH_GENARAL_QS"
    const char* pszContents;        // "SN_CON_QNO_CH_HWAN_1_6"
    BOOL        bEU;                // EU: m_vecNPC2 and the mission's handler (see above)
    const char* apszTalk[11];       // [n]: "SN_TALK_QNO_CH_HWAN_1_6_<nn>" (1 .. 10)
};

// The s_Text of a HWAN_1_6 quest.
#define QHWAN16_TEXT(Class, Quest, PreQuest, FirstNPC, SecondNPC, EU)                       \
    const sQHwan16Text Class::s_Text =                                                      \
    {                                                                                       \
        PreQuest, FirstNPC, SecondNPC, "SN_" FirstNPC "_QS", "SN_" SecondNPC "_QS",         \
        "SN_CON_" Quest, EU,                                                                \
        {                                                                                   \
            NULL,                                                                           \
            "SN_TALK_" Quest "_01", "SN_TALK_" Quest "_02", "SN_TALK_" Quest "_03",         \
            "SN_TALK_" Quest "_04", "SN_TALK_" Quest "_05", "SN_TALK_" Quest "_06",         \
            "SN_TALK_" Quest "_07", "SN_TALK_" Quest "_08", "SN_TALK_" Quest "_09",         \
            "SN_TALK_" Quest "_10"                                                          \
        }                                                                                   \
    };

template <class TQuest>
class CQHwan16 : public CBasicQuest
{
public:
    explicit CQHwan16(const char* pszCodeName)
        : CBasicQuest(pszCodeName)
    {
    }

    // 22 (CH sub_8F8610, folded with CQNO_CH_HWAN_2_6; EU sub_90B7C0, folded with
    // CQNO_EU_HWAN_2_6): QuestScript::DeliverTalkAt with the second NPC.
    virtual int OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer);  // 22
    // 55 (CH 0x8F8380 / EU 0x8FFA60): the configuration.
    virtual int SetupConfig();                                              // 55
    // 103 (CH 0x8F8700 / EU 0x8FFCF0): the deliver mission's talk (a copy of
    // CMissionDeliverItem::OnEvent01 with the pay of the quest).
    virtual int DeliverTalk(sQuestMission3* pMission, IGObj* pNPC, int nEvent, int nKind,
                            IGObj* pPlayer);                                // 103

protected:
    static const sQHwan16Text& Text()
    {
        return TQuest::s_Text;
    }
};
