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
    // 0x81E170 (index SendPacket70B3, stdcall on this object): request 0x70B3 for the object dwTargetId
    // (0: the interface's selected object).
    void SendOp70B3(DWORD dwTargetId);
    // 0x81D790 (index SendExchangeRequest): ask the selected player for an exchange (CGInterface hotkey
    // 1006 passes 0).
    void SendExchangeRequest(DWORD dwArg);
    // 0x822970 (index SendOp705D): request 0x705D for the fortress dwFortressId (the guild's fortress
    // return, CGInterface hotkey 1015).
    void SendOp705D(DWORD dwFortressId);
    // 0x8201B0 (index SendOp70FBTargetId): request 0x70FB, invite the selected target's guild into the
    // alliance (CNIFAllianceGuild button 51).
    void SendAllianceInvite();
    // 0x8202F0 (index SendOp70FC): request 0x70FC, leave the alliance (CNIFAllianceGuild).
    void SendAllianceLeave();
    // 0x820390 (index SendOp70FD): request 0x70FD, expel the guild dwGuildId from the alliance.
    void SendAllianceExpel(DWORD dwGuildId);
    // 0x820540 (index SendOp7112): request 0x7112, end the guild war dwWarId (CNIFHostileGuild).
    void SendEndGuildWar(DWORD dwWarId);
    // 0x823900 (index SendOpenMarketClose): tell the server the open market window closed.
    void SendOpenMarketClose();
    // 0x821BD0 (index SendOp7462): cancel the pending stall network request (CGInterface::ToggleStallNetworkWnd).
    void SendOp7462();
    // 0x820840 (index SendOp7250Or7251): the guild storage request; CGInterface::ToggleGuildStorageRoomWnd
    // sends the storage window's +0x7C8 value with 0 on close.
    void SendOp7250Or7251(DWORD dwValue, int nOpen);
    // 0x823350 (index SendPacket751A): request 0x751A, summon the party member dwPlayerId.
    void SendPartySummonRequest(DWORD dwPlayerId);
    // 0x823410 (index SendPacket751C): request 0x751C, answer the summon call dwRequestId of the party
    // dwPartyId (bAccept 1 / 0).
    void SendPartySummonReply(DWORD dwRequestId, DWORD dwPartyId, BYTE bAccept);
    // 0x824C30 (index SendOp7302StringAndClose): request 0x7302, ask *pName to be a friend
    // (CNIFFriendWnd).
    void SendFriendRequest(const LWString* pName);
    // 0x824DD0 (index SendOp730DByteAndString): request 0x730D, byOp 1 blocks / 2 unblocks the chat of
    // strName on the server (CNIFBlockWnd).
    void SendChatBlockRequest(BYTE byOp, LWString strName);
    // 0x820A60 (index SendOp7304): request 0x7304, delete the friend dwFriendId (CNIFFriendWnd).
    void SendDeleteFriend(DWORD dwFriendId);
    // 0x81BA10 (index RequestActionOnTarget): use the skill dwSkillId on the current target
    // (CIFSlotWithHelp::OnRightClick: 0 from the skill window, 1 from a quick-bar skill slot).
    void RequestActionOnTarget(DWORD dwSkillId, int bFromQuickBar);
};

extern SInterfaceNetSenderView g_InterfaceNetSender;   // 0xEECBF4
