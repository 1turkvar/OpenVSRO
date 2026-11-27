#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/Quest/BasicQuest.h"

class CMissionBase;
class IGObj;
struct sQuestMission6;

// QTUTORIAL2_CH_3.h: the quest QTUTORIAL2_CH_3 (vftable 0xB2C694, 103 slots), a CBasicQuest with
// the overrides 22, 52, 55, 58, 61, 62, 63, 66, 67, 70 and 85 (no members of its own; the
// object is 0xD2A9A8, dynamic initializer sub_87ECC0, chunk 98). The Chinese tutorial step 3:
// the necklace ITEM_CH_NECKLACE_01_A is given with the quest; picking up the necklace near
// NPC_CH_SOLDIER_SO1 (event 12) completes the dialog mission; the reward is the reward block's
// item slots, a helmet by gender and armour type, exp, gold and the inventory expansion. The
// dialog missions lead to QTUTORIAL2_CH_4 (potions, its start).
//
// Slot 55 (vf55 0x87ED30, chunk 120) is declared only; slot 70 is sub_87F5D0 (C125).
class CQTUTORIAL2_CH_3 : public CBasicQuest
{
public:
    explicit CQTUTORIAL2_CH_3(const char* pszCodeName)
        : CBasicQuest(pszCodeName)
    {
    }

    // 22 (vf22 0x87F930): the talk; CBasicQuest::OnEvent01 without the script function, with
    // the necklace given on the accept and the spots refreshed on most paths.
    virtual int OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer);  // 22
    // 52 (vf52 0x87F4F0): event 12, the necklace picked up: the dialog mission of
    // NPC_CH_SOLDIER_SO1 is marked done and the contents updated.
    virtual int OnEvent12(IGObj* pPlayer, int nEvent, int nKind, IGObj* pItem); // 52
    // 55 (vf55 0x87ED30, chunk 120)
    virtual int SetupConfig();                                              // 55
    // 58 (vf58 0x87F430): the event 12 handler, then CBasicQuest::ResumeQuest; with a reward
    // the contents string "SN_CON_QTUTORIAL2_CH_3".
    virtual int ResumeQuest(IGObj* pPlayer);                                // 58
    // 61 (sub_87F4B0): the event 12 handler, then CBasicQuest::StartQuest.
    virtual int StartQuest(IGObj* pPlayer);                                 // 61
    // 62 (sub_87F3F0): the event 12 handler off, then CBasicQuest::CloseQuest.
    virtual int CloseQuest(IGObj* pPlayer);                                 // 62
    // 63 (sub_885A90; the same code as CQTUTORIAL2_EU_3's, defined in QTUTORIAL2_EU_3.cpp by
    // its address): a ready quest unregisters the event 12 handler, then CBasicQuest::DropQuest.
    virtual int DropQuest(IGObj* pPlayer, int nArg);                        // 63
    // 66 (sub_87F2C0): the reward slots can be given (test flag) and the inventory has a free
    // slot per given item plus one (the helmet).
    virtual int CanPayQuest(IGObj* pPlayer);                                // 66
    // 67 (vf67 0x87EFF0): the reward: the item slots, the helmet, exp / SP, gold, the inventory
    // expansion; logged 204.
    virtual int GiveReward(IGObj* pPlayer, IGObj* pNPC);                   // 67
    // 70 (sub_87F5D0, C125): CBasicQuest::UpdateTutorialSpots (QTUTORIAL2_CH_3.cpp).
    virtual int UpdateSpots(IGObj* pPlayer, IGObj* pNPC)                   // 70
    {
        return UpdateTutorialSpots(pPlayer, pNPC);
    }
    // 85 (vf85 0x87FFC0): the dialog missions (6) of the NPC (sub_880500); a refused talk may
    // start QTUTORIAL2_CH_4 with 20 HP / MP potions.
    virtual int OnMissionTalk(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer); // 85

    // sub_87F200 (player in esi, result in edi): the helmet of the player's gender (147) and
    // armour type (146: 1 clothes, 2 light, else heavy) given (ITEM_CH_M_*_01_HA_A /
    // ITEM_CH_W_CLOTHES_02_HA_A, ITEM_CH_W_LIGHT / HEAVY_01_HA_A); a gender other than 0 / 1
    // gives nothing. TRUE when the WORD result is 1.
    static BOOL GiveHelmet(DWORD* pdwResult, IGObj* pPlayer);
    // sub_880500 (player in edi, mission in esi; quest, handler, NPC, kind pushed): the pages
    // of a dialog mission (6) of the NPC: kind 0 opens it (the talk pages of the mission, or
    // the reward page when the mission has none), kind 2 turns the pages (40), and page 10
    // marks the mission done (TRUE). 0 otherwise.
    static int TalkDialogMission(IGObj* pPlayer, sQuestMission6* pMission, CQTUTORIAL2_CH_3* pQuest,
                                 CMissionBase* pHandler, IGObj* pNPC, int nKind);
};

// 0xD2A9A8 (dynamic initializer sub_87ECC0, chunk 98).
extern CQTUTORIAL2_CH_3 g_QTUTORIAL2_CH_3;
