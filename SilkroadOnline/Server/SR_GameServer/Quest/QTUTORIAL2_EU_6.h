#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/Quest/BasicQuest.h"

class IGObj;

// QTUTORIAL2_EU_6.h: the .obj 0x888E80 .. 0x88AFB0 holds the quests QTUTORIAL2_CH_6 and
// QTUTORIAL2_EU_6.
//
// QTUTORIAL2_CH_6 (vftable 0xB2D6D4, 103 slots): a CBasicQuest with the overrides 22, 51, 55,
// 58, 61, 62, 63, 66 and 67 (no members of its own; the object 0xD2E058). The Chinese tutorial
// step 6 (after QTUTORIAL2_CH_5): NPC_CH_SOLDIER_SO1 gives the quest with a weapon by the
// equipped weapon type (sub_8821A0); wearing armour (event 40) completes the dialog mission;
// the reward (1100 exp, the reward slots) adds a pair of armour items by gender and armour type.
//
// C125: slots 61 / 62 / 63 / 66 are the same code as CQTUTORIAL2_EU_6's (identical code folding;
// shape groups Q032 / Q033 / Q059 / Q063 have no macro); EU_6's class gets them with its chunk.
class CQTUTORIAL2_CH_6 : public CBasicQuest
{
public:
    explicit CQTUTORIAL2_CH_6(const char* pszCodeName)
        : CBasicQuest(pszCodeName)
    {
    }

    // 22 (vf22 0x889730): the talk; CBasicQuest::OnEvent01's pages without the script function
    // (as CQTUTORIAL2_CH_2's); the accept needs a free slot and an equipped weapon and gives the
    // weapon of sub_8821A0; the reward page needs armour worn.
    virtual int OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer);  // 22
    // 51 (vf51 0x889690): event 40, armour worn: the dialog mission is marked done and the
    // contents updated; the spots of the first NPC.
    virtual int OnEvent40(IGObj* pPlayer, int nEvent, int nKind, IGObj* pOther); // 51
    // 55 (vf55 0x888F40): the configuration (after QTUTORIAL2_CH_5; level 1; the NPC
    // NPC_CH_SOLDIER_SO1; one dialog mission; the talk texts), then its own reward (1100 exp).
    virtual int SetupConfig();                                              // 55
    // 58 (vf58 0x8895D0): the event 40 handler, then CBasicQuest::ResumeQuest; with a reward
    // the contents string "SN_CON_QTUTORIAL2_CH_6_1".
    virtual int ResumeQuest(IGObj* pPlayer);                                // 58
    // 61 (sub_889650): the event 40 handler, then CBasicQuest::StartQuest.
    virtual int StartQuest(IGObj* pPlayer);                                 // 61
    // 62 (sub_889590): the event 40 handler off, then CBasicQuest::CloseQuest.
    virtual int CloseQuest(IGObj* pPlayer);                                 // 62
    // 63 (sub_88A5C0): a ready quest unregisters the event 40 handler, then
    // CBasicQuest::DropQuest.
    virtual int DropQuest(IGObj* pPlayer, int nArg);                        // 63
    // 66 (sub_88A490): QuestScript::CanPaySlotReward with the two armour items.
    virtual int CanPayQuest(IGObj* pPlayer);                                // 66
    // 67 (vf67 0x8891D0; group Q016): QuestScript::GiveSlotReward with GiveArmor.
    virtual int GiveReward(IGObj* pPlayer, IGObj* pNPC);                   // 67

    // sub_8893E0 (result in edi, player in esi; group Q058, EU_6's copy sub_88A2E0): the armour
    // pair (_AA_C and _FA_B) of the player's gender (147: 1 man ITEM_CH_M_*, 0 woman ITEM_CH_W_*)
    // and armour type (146: 1 clothes, 2 light, else heavy) given; another gender gives nothing.
    // TRUE when the WORD result is 1.
    static BOOL GiveArmor(DWORD* pdwResult, IGObj* pPlayer);
};

// The global object (0xD2E058; dynamic initializer sub_888ED0, template Q001).
extern CQTUTORIAL2_CH_6 g_QTUTORIAL2_CH_6;

BASIC_QUEST_CLASS(CQTUTORIAL2_EU_6)

// The global object (0xD2E5D0; dynamic initializer sub_889DC0, template Q001).
extern CQTUTORIAL2_EU_6 g_QTUTORIAL2_EU_6;
