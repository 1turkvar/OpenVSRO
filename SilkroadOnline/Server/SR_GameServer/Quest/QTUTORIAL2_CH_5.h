#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"

// QTUTORIAL2_CH_5.h: the quest QTUTORIAL2_CH_5, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQTUTORIAL2_CH_5)

class IGObj;

// sub_8821A0 (player in esi; Provided by chunk 130, QTUTORIAL2_CH_5.cpp's range): the weapon of
// the player's equipped weapon type (slot 154: 3 blade, 4 spear, 5 glaive, 6 bow, else sword;
// ITEM_CH_*_01_C) given (declared for CQTUTORIAL2_CH_6::OnEvent01, C125).
int QTutorial2_GiveWeapon(IGObj* pPlayer);

// The global object (0xD2B498; dynamic initializer sub_881620, template Q001).
extern CQTUTORIAL2_CH_5 g_QTUTORIAL2_CH_5;
