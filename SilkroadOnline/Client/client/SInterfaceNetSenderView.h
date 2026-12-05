#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LWString

// SInterfaceNetSenderView: the object at 0xEECBF4 the interface packets are sent through (index:
// "InterfaceNetSender", members of owner free). Unported; a view with the one method used here.
struct SInterfaceNetSenderView
{
    // 0x81EDA0 (index SendOp70EA): request 0x70EA with the 8-byte mask of the shown event guides.
    void SendGuideShownMask(unsigned __int64 qwMask);
    // 0x822C30 (index SendOp74DF): request 0x74DF with the two words (CIFConfirmReputationGuide: 1, 0).
    void SendOp74DF(int nArg1, int nArg2);
    // 0x820540 (index SendOp7112): request 0x7112, end the guild war dwWarId (CNIFHostileGuild).
    void SendEndGuildWar(DWORD dwWarId);
    // 0x823350 (index SendPacket751A): request 0x751A, summon the party member dwPlayerId.
    void SendPartySummonRequest(DWORD dwPlayerId);
    // 0x823410 (index SendPacket751C): request 0x751C, answer the summon call dwRequestId of the party
    // dwPartyId (bAccept 1 / 0).
    void SendPartySummonReply(DWORD dwRequestId, DWORD dwPartyId, BYTE bAccept);
    // 0x824C30 (index SendOp7302StringAndClose): request 0x7302, ask *pName to be a friend
    // (CNIFFriendWnd).
    void SendFriendRequest(const LWString* pName);
    // 0x820A60 (index SendOp7304): request 0x7304, delete the friend dwFriendId (CNIFFriendWnd).
    void SendDeleteFriend(DWORD dwFriendId);
};

extern SInterfaceNetSenderView g_InterfaceNetSender;   // 0xEECBF4
