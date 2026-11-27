#pragma once

#include "SR_GameServer/Quest/NormalEvent.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QEV_CHINS_HERO_BOX.h: the event QEV_CHINS_HERO_BOX (vftable 0xB3E864), a CNormalEvent: the
// hero treasure box NPC_TQ_TREASUREBOX4 of the tomb of Qin-Shi, opened with
// ITEM_ETC_TREASUREBOX_KEY_HERO. The global object (0xD66C28, dynamic initializer 0x914E20) comes
// with chunk 91, the other slots with chunk 105.

class CQEV_CHINS_HERO_BOX : public CNormalEvent
{
public:
    explicit CQEV_CHINS_HERO_BOX(const char* pszCodeName)
        : CNormalEvent(pszCodeName)
    {
    }

    // CQEV_CHINS_HERO_BOX::vf21 (0x914E90): event 10144, a global event, the NPC and its talk
    // texts, nine pay items (all ITEM_ETC_HP_SPOTION_01) with their ratios and the key as the
    // drop item (2.5 %). Returns 1.
    virtual int SetupConfig();                                              // 21
};

// The global object (0xD66C28; dynamic initializer sub_914E20, template Q010).
extern CQEV_CHINS_HERO_BOX g_QEV_CHINS_HERO_BOX;

NORMAL_EVENT_CLASS(CQEV_CHINS_CHALLENGE_BOX)

// The global object (0xD66340; dynamic initializer sub_914550, template Q010).
extern CQEV_CHINS_CHALLENGE_BOX g_QEV_CHINS_CHALLENGE_BOX;
