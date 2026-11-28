#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"

class IGObj;

// QNO_CH_HWAN_2_3.h: the quest QNO_CH_HWAN_2_3, a CBasicQuest with a vftable of its own (C135):
// after QNO_CH_HWAN_2_2, level 100, at NPC_CH_SHAMAN. 100 ITEM_QNO_CH_WHAN_2_3_01 from the
// goats; the item used on a selected MOB_CH_YEOHA(_CLON) in range gives
// ITEM_QNO_CH_WHAN_2_3_02 (the change mission _01 -> _02).
class CQNO_CH_HWAN_2_3 : public CBasicQuest
{
public:
    explicit CQNO_CH_HWAN_2_3(const char* pszCodeName)
        : CBasicQuest(pszCodeName)
    {
    }

    // 1 (vf01 0x902F80; player, item): the item _01 used at the target.
    virtual int CheckRaise(DWORD dwPlayer, DWORD dwItem);                   // 1
    // 27 (vf27 0x9032A0; event 9, player, item): the deleted _01 sends _07, then the base.
    virtual int OnEvent09(IGObj* pPlayer, int nEvent, int nKind, IGObj* pItem); // 27
    // 55 (vf55 0x902C60): the configuration.
    virtual int SetupConfig();                                              // 55
};

// The global object (0xD5CE30; dynamic initializer sub_902BF0, template Q001).
extern CQNO_CH_HWAN_2_3 g_QNO_CH_HWAN_2_3;
