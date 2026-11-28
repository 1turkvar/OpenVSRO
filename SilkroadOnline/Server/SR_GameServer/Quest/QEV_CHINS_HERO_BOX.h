#pragma once

#include "SR_GameServer/Quest/QEVChinsBox.h"

// QEV_CHINS_HERO_BOX.h: the event QEV_CHINS_HERO_BOX (vftable 0xB3E864), a CNormalEvent: the
// hero treasure box NPC_TQ_TREASUREBOX4 of the tomb of Qin-Shi, opened with
// ITEM_ETC_TREASUREBOX_KEY_HERO. The global object (0xD66C28, dynamic initializer 0x914E20) comes
// with chunk 91, the other slots with chunk 105.
//
// C134: the base is CQEVChinsBox (QEVChinsBox.h: the folded slots 30 / 36 / 38, whose bodies are
// in QEV_CHINS_HERO_BOX.cpp by address). Slot 25 (vf25 0x9151C0, chunk 140) looks like the
// CQEVChinsBoxT one (its equipment copy sub_914FC0); SetupConfig has the template's shape too.

class CQEV_CHINS_HERO_BOX : public CQEVChinsBox
{
public:
    explicit CQEV_CHINS_HERO_BOX(const char* pszCodeName)
        : CQEVChinsBox(pszCodeName)
    {
    }

    // CQEV_CHINS_HERO_BOX::vf21 (0x914E90): event 10144, a global event, the NPC and its talk
    // texts, nine pay items (all ITEM_ETC_HP_SPOTION_01) with their ratios and the key as the
    // drop item (2.5 %). Returns 1.
    virtual int SetupConfig();                                              // 21
};

// The global object (0xD66C28; dynamic initializer sub_914E20, template Q010).
extern CQEV_CHINS_HERO_BOX g_QEV_CHINS_HERO_BOX;

// QEV_CHINS_CHALLENGE_BOX (vftable 0xB3E7A4): C134 derives it from CQEVChinsBox (the folded
// slots 30 / 36 / 38). Its slots 21 (vf21 0x9145C0) / 25 (vf25 0x914B70) and the helper copies
// sub_9146E0 (spawn) / sub_9147F0 (equipment) come with chunk 136: likely CQEVChinsBoxT<> (check
// the asm).
class CQEV_CHINS_CHALLENGE_BOX : public CQEVChinsBox
{
public:
    explicit CQEV_CHINS_CHALLENGE_BOX(const char* pszCodeName)
        : CQEVChinsBox(pszCodeName)
    {
    }
};

// The global object (0xD66340; dynamic initializer sub_914550, template Q010).
extern CQEV_CHINS_CHALLENGE_BOX g_QEV_CHINS_CHALLENGE_BOX;
