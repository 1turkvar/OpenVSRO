#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other CIGIDObject users)
#include "SInterfaceNetSenderView.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CGame.h"                              // BeginNetRequest / SendNetMessage
#include "CGInterface.h"                        // g_pCGInterface: the selection, the windows, the system messages
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CIGIDObject.h"                        // CIGIDObject::GetGidObject
#include "CICharactor.h"                        // g_CICharactorRuntimeClass, GetRiderObject
#include "CICUser.h"                            // g_CICUserRuntimeClass
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetCharacterData
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "TypeID.h"                             // STypeID
#include "CNIFGuildWnd.h"                       // the community window's hostile-guild tab
#include "CNIFHostileGuild.h"
#include "CNIFFriendWnd.h"                      // the friend request state
#include "CNIFWorldMap.h"                       // the world map destination (reverse return)
#include "CIFStorageRoom.h"                     // the guild storage window
#include "SPartyMatchRegistration.h"
#include "SMentorRegPacket.h"
#include "SAlchemyProcessSlot.h"
#include "StringConvert.h"                      // WideToLString
#include "TextUtil.h"                           // SanitizeQuotesAndSemicolon

// 0x00EECBF4: the sender (no data).
SInterfaceNetSender g_InterfaceNetSender;

namespace
{
    // The requests of this file.
    enum
    {
        OPCODE_ANSWER_3080              = 0x3080,   // the answer of a request box {1, answer}
        OPCODE_FRIEND_REQUEST_REPLY     = 0x3303,
        OPCODE_GRANT_MAGIC_ATTRIBUTE    = 0x34A9,
        OPCODE_PARTY_MATCH_REGISTER     = 0x7069,
        OPCODE_PARTY_MATCH_UPDATE       = 0x706A,
        OPCODE_FORTRESS_RETURN          = 0x705D,
        OPCODE_JOB_ALIAS                = 0x70E3,
        OPCODE_GUILD_NOTICE             = 0x70F9,
        OPCODE_ALLIANCE_INVITE          = 0x70FB,
        OPCODE_ALLIANCE_LEAVE           = 0x70FC,
        OPCODE_ALLIANCE_EXPEL           = 0x70FD,
        OPCODE_GUILD_MASTER_RELEASE_VOTE = 0x7106,
        OPCODE_REQUEST_7107             = 0x7107,
        OPCODE_GUILD_WAR_REQUEST        = 0x7110,
        OPCODE_END_GUILD_WAR            = 0x7112,
        OPCODE_GUILD_WAR_COMP_ACCEPT    = 0x7113,
        OPCODE_GUILD_WAR_COMPENSATION   = 0x7114,
        OPCODE_ITEM_MALL_STOCK          = 0x7121,
        OPCODE_REINFORCE                = 0x7150,   // elixir
        OPCODE_REINFORCE_STONE          = 0x7151,   // attribute / magic stone
        OPCODE_ALCHEMY_PROCESS          = 0x7155,   // decomposition / manufacturing
        OPCODE_DISMANTLE                = 0x7157,
        OPCODE_REVERSE_RETURN           = 0x715F,
        OPCODE_ITEM_STATE               = 0x7160,
        OPCODE_SOCKET                   = 0x716A,
        OPCODE_SKILL_WITHDRAW           = 0x7202,
        OPCODE_MASTERY_WITHDRAW         = 0x7203,
        OPCODE_GUILD_STORAGE_OPEN       = 0x7250,
        OPCODE_GUILD_STORAGE_CLOSE      = 0x7251,
        OPCODE_GUILD_STORAGE_CONTENTS   = 0x7252,
        OPCODE_FRIEND_REQUEST           = 0x7302,
        OPCODE_DELETE_FRIEND            = 0x7304,
        OPCODE_LETTER_READ              = 0x7308,
        OPCODE_LETTER_DELETE            = 0x730A,
        OPCODE_LETTER_LIST              = 0x730B,
        OPCODE_CHAT_BLOCK               = 0x730D,
        OPCODE_STALL_NETWORK_SEARCH     = 0x7461,
        OPCODE_STALL_NETWORK_CANCEL     = 0x7462,
        OPCODE_STALL_NETWORK_BUY        = 0x7463,
        OPCODE_TC_OPEN                  = 0x7470,
        OPCODE_TC_DISSOLVE              = 0x7471,
        OPCODE_TC_PROPOSAL              = 0x7472,
        OPCODE_TC_BAN                   = 0x7473,
        OPCODE_TC_LEAVE                 = 0x7474,
        OPCODE_TC_GRADUATE              = 0x7475,
        OPCODE_TC_FORCE_GRADUATION      = 0x7476,
        OPCODE_TC_NOTICE                = 0x7477,
        OPCODE_TC_RANKING               = 0x7478,
        OPCODE_MENTOR_MATCH_REGISTER    = 0x747A,
        OPCODE_MENTOR_MATCH_UPDATE      = 0x747B,
        OPCODE_REQUEST_74D4             = 0x74D4,
        OPCODE_REPUTATION_74DF          = 0x74DF,
        OPCODE_SHRINE_STATE             = 0x74E0,
        OPCODE_GUILD_GP_HISTORY         = 0x7501,
        OPCODE_OPEN_MARKET_CLOSE        = 0x7507,
        OPCODE_OPEN_MARKET_BUY          = 0x750A,
        OPCODE_OPEN_MARKET_SEARCH       = 0x750C,
        OPCODE_QUEST_REWARD_SELECTION   = 0x7515,
        OPCODE_FREE_PVP_CAPE            = 0x7516,
        OPCODE_PARTY_SUMMON_BY_NPC      = 0x7519,
        OPCODE_PARTY_SUMMON             = 0x751A,
        OPCODE_PARTY_SUMMON_REPLY       = 0x751C,
        OPCODE_DUNGEON_EXIT             = 0x751D,
    };

    const BYTE INVENTORY_SLOT_OFFSET    = 13;       // the inventory slots go out + 13 (after the equipment)
    const BYTE ANSWER_KIND_REQUEST      = 1;        // OPCODE_ANSWER_3080
    const BYTE ALCHEMY_START            = 2;        // the process requests: 2 start, 1 cancel
    const BYTE ALCHEMY_CANCEL           = 1;
    const BYTE PROCESS_DECOMPOSITION    = 1;
    const BYTE PROCESS_MANUFACTURING    = 2;
    const int  DECOMPOSITION_SLOTS      = 9;        // CIFAlchemyProcess's slot entries
    const int  MANUFACTURING_SLOTS      = 5;
    const BYTE STONE_KIND_ATTRIBUTE     = 1;        // sent as 4
    const BYTE STONE_KIND_MAGIC         = 2;        // sent as 5
    const BYTE STONE_REQUEST_ATTRIBUTE  = 4;
    const BYTE STONE_REQUEST_MAGIC      = 5;
    const BYTE REVERSE_RETURN_WORLD_MAP = 7;        // also sends the world map destination
    const BYTE SOCKET_CANCEL            = 1;
    const BYTE SOCKET_INSERT            = 2;
    const BYTE SOCKET_CREATE            = 3;
    const BYTE SOCKET_REMOVE            = 4;
    const BYTE SOCKET_STEP_CREATE       = 8;
    const BYTE SOCKET_STEP_INSERT       = 9;
    const BYTE SOCKET_STEP_REMOVE       = 10;
    const int  WND_GUILD_STORAGE        = 145;      // CGInterface window id (CIFStorageRoom)
    const int  ASSERT_LINE_TC_PROPOSAL  = 2614;
    const char kszSourceFile[]          = "D:\\vss-od\\Silkroad\\Client\\client\\InterfaceNetSender.cpp";

    // The message of a request: built in write mode, switched to read mode for the send (the mode switches
    // are inlined around every sender of the original).
    void Send(CMsgStreamBuffer& msg)
    {
        msg.BeginRead();
        SendNetMessage(&msg);
    }

    // A request with no body.
    void SendEmpty(WORD wOpcode)
    {
        if ( !BeginNetRequest(wOpcode, FALSE) )
            return;
        CMsgStreamBuffer msg(wOpcode);
        msg.BeginWrite();
        Send(msg);
    }

    // A request with one value.
    template <class T>
    void SendValue(WORD wOpcode, const T& value)
    {
        if ( !BeginNetRequest(wOpcode, FALSE) )
            return;
        CMsgStreamBuffer msg(wOpcode);
        msg.BeginWrite();
        msg << value;
        Send(msg);
    }

    // The slots of *pSlots + 13, each one byte (the count is written by the caller).
    void WriteInventorySlots(CMsgStreamBuffer& msg, const LVector<BYTE>::Type& slots)
    {
        for ( LVector<BYTE>::Type::const_iterator it = slots.begin(); it != slots.end(); ++it )
        {
            const BYTE bySlot = (BYTE)(*it + INVENTORY_SLOT_OFFSET);
            msg << bySlot;
        }
    }

    // The hostile-guild tab of the community window (the guild war requests set its +0x78C flag).
    CNIFHostileGuild* HostileGuildTab()
    {
        return static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->GetHostileGuildWnd();
    }

    // A narrow text with a 16-bit length (CMsgStreamBuffer::operator<< of an LString copy; the
    // original copies the converted text into a second LString first).
    void WriteNarrow(CMsgStreamBuffer& msg, const LWString& strText)
    {
        LString strNarrow = WideToLString(strText);
        LString strCopy(strNarrow.c_str());
        msg << strCopy;
    }
}

// 0x820010
void SInterfaceNetSender::SendGuildMasterReleaseVote(DWORD dwVoteId)
{
    SendValue(OPCODE_GUILD_MASTER_RELEASE_VOTE, dwVoteId);
}

// 0x8200D0
void SInterfaceNetSender::SendRequest7107(DWORD dwArg1, DWORD dwArg2, BYTE byArg3)
{
    if ( !BeginNetRequest(OPCODE_REQUEST_7107, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REQUEST_7107);
    msg.BeginWrite();
    msg << dwArg1 << dwArg2 << byArg3;
    Send(msg);
}

// 0x8201B0
void SInterfaceNetSender::SendAllianceInvite()
{
    DWORD dwTargetId = g_pCGInterface->GetSelectedObjectId();
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pTarget || pTarget == g_pLocalPlayer )
        return;
    if ( !pTarget->IsKindOf(&g_CICUserRuntimeClass) )
    {
        // A pet: its owner (a COS record with a rider).
        SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pTarget->m_dwRefObjId);
        if ( !STypeID(pRecord->wTypeBits).IsTypeId_1_2_3() )
            return;
        CICharactor* pCharactor = static_cast<CICharactor*>(pTarget);
        if ( !pCharactor->GetRiderObject() )
            return;
        dwTargetId = pCharactor->GetRiderObject()->m_dwGID;
    }
    SendValue(OPCODE_ALLIANCE_INVITE, dwTargetId);
}

// 0x8202F0
void SInterfaceNetSender::SendAllianceLeave()
{
    SendEmpty(OPCODE_ALLIANCE_LEAVE);
}

// 0x820390
void SInterfaceNetSender::SendAllianceExpel(DWORD dwGuildId)
{
    SendValue(OPCODE_ALLIANCE_EXPEL, dwGuildId);
}

// 0x820450
void SInterfaceNetSender::SendGuildWarResponse(DWORD /*dwOverlappedJobId*/, DWORD /*dwSenderJid*/, BYTE bAccept)
{
    if ( BeginNetRequest(OPCODE_ANSWER_3080, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_ANSWER_3080);
        msg.BeginWrite();
        msg << ANSWER_KIND_REQUEST << bAccept;
        Send(msg);
    }
    HostileGuildTab()->m_by78C = 1;   // setter 0x5BBF60
}

// 0x820540
void SInterfaceNetSender::SendEndGuildWar(DWORD dwWarId)
{
    SendValue(OPCODE_END_GUILD_WAR, dwWarId);
}

// 0x820600
void SInterfaceNetSender::SendGuildWarCompensation(DWORD dwNpcId)
{
    SendValue(OPCODE_GUILD_WAR_COMPENSATION, dwNpcId);
}

// 0x8206C0
void SInterfaceNetSender::SendGuildGPHistoryRequest(DWORD dwNpcId)
{
    SendValue(OPCODE_GUILD_GP_HISTORY, dwNpcId);
}

// 0x820780
void SInterfaceNetSender::SendGuildWarCompensationAccept(DWORD dwNpcId)
{
    SendValue(OPCODE_GUILD_WAR_COMP_ACCEPT, dwNpcId);
}

// 0x820840
void SInterfaceNetSender::SendOp7250Or7251(DWORD dwValue, int nOpen)
{
    SendValue((WORD)((BYTE)nOpen ? OPCODE_GUILD_STORAGE_OPEN : OPCODE_GUILD_STORAGE_CLOSE), dwValue);
}

// 0x820980
void SInterfaceNetSender::SendOp7252()
{
    CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(
        g_pCGInterface->m_windows.FindValueByKey(WND_GUILD_STORAGE, true));   // inlined 0x799640
    if ( !BeginNetRequest(OPCODE_GUILD_STORAGE_CONTENTS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_GUILD_STORAGE_CONTENTS);
    msg.BeginWrite();
    msg << pStorage->m_dw7C8;
    Send(msg);
}

// 0x820A60
void SInterfaceNetSender::SendDeleteFriend(DWORD dwFriendId)
{
    SendValue(OPCODE_DELETE_FRIEND, dwFriendId);
}

// 0x820B20
void SInterfaceNetSender::SendFriendRequestReply(DWORD dwRequestA, DWORD dwRequestB, BYTE bAccept)
{
    if ( BeginNetRequest(OPCODE_FRIEND_REQUEST_REPLY, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_FRIEND_REQUEST_REPLY);
        msg.BeginWrite();
        msg << dwRequestA << dwRequestB << bAccept;
        Send(msg);
    }
    static_cast<CNIFFriendWnd*>(g_pCGInterface->FindWnd177Child646())->m_byRequestState = 0;   // 0x5A6300
}

// 0x820C10
void SInterfaceNetSender::SendLetterListRequest()
{
    SendEmpty(OPCODE_LETTER_LIST);
}

// 0x820CB0
void SInterfaceNetSender::SendLetterRead(BYTE byIndex)
{
    SendValue(OPCODE_LETTER_READ, byIndex);
}

// 0x820D70
void SInterfaceNetSender::SendLetterDelete(BYTE byIndex)
{
    SendValue(OPCODE_LETTER_DELETE, byIndex);
}

// 0x820E30
void SInterfaceNetSender::SendSkillWithdraw(DWORD dwScrollItemId, DWORD dwSkillId, BYTE byNewLevel)
{
    if ( !BeginNetRequest(OPCODE_SKILL_WITHDRAW, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_SKILL_WITHDRAW);
    msg.BeginWrite();
    msg << dwScrollItemId << dwSkillId << byNewLevel;
    Send(msg);
}

// 0x820F10
void SInterfaceNetSender::SendMasteryWithdraw(DWORD dwScrollItemId, DWORD dwMasteryId, BYTE byNewLevel)
{
    if ( !BeginNetRequest(OPCODE_MASTERY_WITHDRAW, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_MASTERY_WITHDRAW);
    msg.BeginWrite();
    msg << dwScrollItemId << dwMasteryId << byNewLevel;
    Send(msg);
}

// 0x820FF0
void SInterfaceNetSender::SendAlchemySlotPair(BYTE byCount, BYTE bySlotA, BYTE bySlotB)
{
    if ( !BeginNetRequest(OPCODE_DISMANTLE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_DISMANTLE);
    msg.BeginWrite();
    msg << byCount << (BYTE)(bySlotA + INVENTORY_SLOT_OFFSET) << (BYTE)(bySlotB + INVENTORY_SLOT_OFFSET);
    Send(msg);
}

// 0x8210F0
void SInterfaceNetSender::SendAlchemyCancel(BYTE byKind)
{
    const BYTE byCancel = 1;
    if ( byKind == 0 )
        SendValue(OPCODE_REINFORCE, byCancel);
    else if ( byKind == STONE_KIND_MAGIC || byKind == STONE_KIND_ATTRIBUTE )
        SendValue(OPCODE_REINFORCE_STONE, byCancel);
}

// 0x821250
void SInterfaceNetSender::SendAccessoryDecomposition(BYTE byMode, DWORD dwCount, BYTE byItemCount,
                                                     const SAlchemyProcessSlot* pSlots)
{
    if ( !BeginNetRequest(OPCODE_ALCHEMY_PROCESS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ALCHEMY_PROCESS);
    msg.BeginWrite();
    msg << byMode;
    if ( byMode == ALCHEMY_START )
    {
        msg << PROCESS_DECOMPOSITION << dwCount << byItemCount;
        for ( int i = 0; i < DECOMPOSITION_SLOTS; ++i )
        {
            if ( pSlots[i].dwSlot != SAlchemyProcessSlot::NO_SLOT )
                msg << (BYTE)(pSlots[i].dwSlot + INVENTORY_SLOT_OFFSET);
        }
    }
    // (A debug print of the mode follows in the original; it prints nothing.)
    Send(msg);
}

// 0x8213B0
void SInterfaceNetSender::SendAlchemyManufacture(BYTE byMode, DWORD dwCount, BYTE byItemCount,
                                                 const SAlchemyProcessSlot* pSlots)
{
    if ( !BeginNetRequest(OPCODE_ALCHEMY_PROCESS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ALCHEMY_PROCESS);
    msg.BeginWrite();
    msg << byMode;
    if ( byMode == ALCHEMY_START )
    {
        msg << PROCESS_MANUFACTURING << dwCount << byItemCount;
        for ( int i = 0; i < MANUFACTURING_SLOTS; ++i )
            msg << (BYTE)(pSlots[i].dwSlot + INVENTORY_SLOT_OFFSET);
    }
    Send(msg);
}

// 0x8214F0
void SInterfaceNetSender::SendReinforcementSlots(BYTE byCount, const BYTE* pbySlots)
{
    if ( !BeginNetRequest(OPCODE_REINFORCE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REINFORCE);
    msg.BeginWrite();
    msg << byCount;
    for ( int i = 0; i < byCount; ++i )
        msg << (BYTE)(pbySlots[i] + INVENTORY_SLOT_OFFSET);
    Send(msg);
}

// 0x8215F0
void SInterfaceNetSender::SendStoneReinforcementSlots(BYTE byCount, const BYTE* pbySlots, BYTE byKind)
{
    if ( !BeginNetRequest(OPCODE_REINFORCE_STONE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REINFORCE_STONE);
    msg.BeginWrite();
    if ( byKind == STONE_KIND_MAGIC )
        msg << STONE_REQUEST_MAGIC;
    else if ( byKind == STONE_KIND_ATTRIBUTE )
        msg << STONE_REQUEST_ATTRIBUTE;
    msg << byCount;
    for ( int i = 0; i < byCount; ++i )
        msg << (BYTE)(pbySlots[i] + INVENTORY_SLOT_OFFSET);
    Send(msg);
}

// 0x821720
void SInterfaceNetSender::SendReverseReturn(DWORD dwSlot, DWORD dwArg, BYTE byMode)
{
    if ( !BeginNetRequest(OPCODE_REVERSE_RETURN, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REVERSE_RETURN);
    msg.BeginWrite();
    msg << dwSlot << dwArg;
    if ( byMode )
    {
        msg << byMode;
        if ( byMode == REVERSE_RETURN_WORLD_MAP )
        {
            CNIFWorldMap* pWorldMap = static_cast<CNIFWorldMap*>(g_pCGInterface->GetWorldMapWnd());
            if ( pWorldMap->GetDestinationSelection() )
                msg << pWorldMap->GetDestinationSelection();
        }
    }
    Send(msg);
}

// 0x821850
void SInterfaceNetSender::SendItemStateRequest(DWORD dwKind, DWORD dwRefItemId)
{
    if ( !BeginNetRequest(OPCODE_ITEM_STATE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ITEM_STATE);
    msg.BeginWrite();
    msg << dwKind << dwRefItemId;
    Send(msg);
}

// 0x821AE0
void SInterfaceNetSender::SendStallNetworkSearch(BYTE byMode, BYTE byPage, DWORD dwGroupId, BYTE byClass)
{
    if ( !BeginNetRequest(OPCODE_STALL_NETWORK_SEARCH, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_STALL_NETWORK_SEARCH);
    msg.BeginWrite();
    msg << byMode << byPage << dwGroupId << byClass;
    Send(msg);
}

// 0x821BD0
void SInterfaceNetSender::SendOp7462()
{
    SendEmpty(OPCODE_STALL_NETWORK_CANCEL);
}

// 0x821C70
void SInterfaceNetSender::SendStallNetworkBuy(DWORD dwStallId, BYTE byStallSlot, __int64 n64Price, WORD wQuantity,
                                              BYTE byExtraValue, __int64 n64ItemSerial)
{
    if ( !BeginNetRequest(OPCODE_STALL_NETWORK_BUY, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_STALL_NETWORK_BUY);
    msg.BeginWrite();
    msg << dwStallId << byStallSlot << n64Price << wQuantity << byExtraValue << n64ItemSerial;
    Send(msg);
}

// 0x821D80
void SInterfaceNetSender::SendItemMallStockRequest(WORD wShopGroupId)
{
    SendValue(OPCODE_ITEM_MALL_STOCK, wShopGroupId);
}

// 0x821E40
void SInterfaceNetSender::SendTrainingCampOpen(DWORD dwNpcId)
{
    SendValue(OPCODE_TC_OPEN, dwNpcId);
}

// 0x821F00
void SInterfaceNetSender::SendTrainingCampProposal(DWORD dwArg)
{
    DWORD dwTargetId = dwArg ? dwArg : g_pCGInterface->GetSelectedObjectId();
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pTarget || pTarget == g_pLocalPlayer || !pTarget->IsKindOf(&g_CICharactorRuntimeClass) )
        return;
    if ( !pTarget->IsKindOf(&g_CICUserRuntimeClass) )
    {
        // A pet: its owner (a COS record with a rider).
        const DWORD dwRefObjId = pTarget->m_dwRefObjId;
        SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(dwRefObjId);
        if ( !pRecord && !BSAssertDialog(ASSERT_LINE_TC_PROPOSAL, kszSourceFile, "Char Ref:%d", dwRefObjId) )
            __debugbreak();
        if ( !STypeID(pRecord->wTypeBits).IsTypeId_1_2_3() )
            return;
        CICharactor* pCharactor = static_cast<CICharactor*>(pTarget);
        if ( !pCharactor->GetRiderObject() )
            return;
        dwTargetId = pCharactor->GetRiderObject()->m_dwGID;
    }

    CIGIDObject* pInvited = CIGIDObject::GetGidObject(dwTargetId);
    g_pCGInterface->m_by509 = 1;   // inline setter 0x777BD0
    g_pCGInterface->ShowSystemMessageFormat(0, g_TextStringManager.GetText(L"UIIT_STT_TC_PROPOSAL_PENDING")->c_str(),
                                            pInvited->m_strName.c_str());
    SendValue(OPCODE_TC_PROPOSAL, dwTargetId);
}

// 0x8220E0
void SInterfaceNetSender::SendTrainingCampDissolve()
{
    SendEmpty(OPCODE_TC_DISSOLVE);
}

// 0x822180
void SInterfaceNetSender::SendTrainingCampGraduate(BYTE byArg)
{
    SendValue(OPCODE_TC_GRADUATE, byArg);
}

// 0x822240
void SInterfaceNetSender::SendTrainingCampLeave()
{
    SendEmpty(OPCODE_TC_LEAVE);
}

// 0x8222E0
void SInterfaceNetSender::SendTrainingCampRanking(DWORD dwNpcId)
{
    SendValue(OPCODE_TC_RANKING, dwNpcId);
}

// 0x822970
void SInterfaceNetSender::SendOp705D(DWORD dwFortressId)
{
    SendValue(OPCODE_FORTRESS_RETURN, dwFortressId);
}

// 0x822A30
void SInterfaceNetSender::SendGrantMagicAttribute(BYTE bySlot, const LWString* pText)
{
    if ( !BeginNetRequest(OPCODE_GRANT_MAGIC_ATTRIBUTE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_GRANT_MAGIC_ATTRIBUTE);
    msg.BeginWrite();
    msg << (BYTE)(bySlot + INVENTORY_SLOT_OFFSET);
    msg << WideToLString(*pText);
    Send(msg);
}

// 0x822B70
void SInterfaceNetSender::SendRequest74D4(DWORD dwArg)
{
    SendValue(OPCODE_REQUEST_74D4, dwArg);
}

// 0x822C30
void SInterfaceNetSender::SendOp74DF(BYTE byMode, DWORD dwNpcId)
{
    if ( !BeginNetRequest(OPCODE_REPUTATION_74DF, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REPUTATION_74DF);
    msg.BeginWrite();
    msg << byMode;
    if ( !byMode )
        msg << dwNpcId;
    Send(msg);
}

// 0x822D10
void SInterfaceNetSender::SendShrineStateRequest()
{
    SendEmpty(OPCODE_SHRINE_STATE);
}

// 0x822DB0
void SInterfaceNetSender::SendSocketCreate(BYTE bySocket, BYTE byItemSlot, int /*nUnused*/)
{
    if ( !BeginNetRequest(OPCODE_SOCKET, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_SOCKET);
    msg.BeginWrite();
    msg << SOCKET_CREATE << SOCKET_STEP_CREATE << (BYTE)(byItemSlot + INVENTORY_SLOT_OFFSET) << bySocket;
    Send(msg);
}

// 0x822EC0
void SInterfaceNetSender::SendSocketRemove(BYTE bySocket, BYTE byItemSlot, int /*nUnused*/)
{
    if ( !BeginNetRequest(OPCODE_SOCKET, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_SOCKET);
    msg.BeginWrite();
    msg << SOCKET_REMOVE << SOCKET_STEP_REMOVE << (BYTE)(byItemSlot + INVENTORY_SLOT_OFFSET) << bySocket;
    Send(msg);
}

// 0x822FD0
void SInterfaceNetSender::SendSocketInsert(BYTE bySocket, BYTE byItemSlot, BYTE byStoneSlot, int /*nUnused*/)
{
    if ( !BeginNetRequest(OPCODE_SOCKET, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_SOCKET);
    msg.BeginWrite();
    msg << SOCKET_INSERT << SOCKET_STEP_INSERT << (BYTE)(byItemSlot + INVENTORY_SLOT_OFFSET)
        << (BYTE)(byStoneSlot + INVENTORY_SLOT_OFFSET) << bySocket;
    Send(msg);
}

// 0x8230F0
void SInterfaceNetSender::SendSocketCancel()
{
    if ( !BeginNetRequest(OPCODE_SOCKET, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_SOCKET);
    msg.BeginWrite();
    msg << SOCKET_CANCEL << SOCKET_STEP_INSERT;
    Send(msg);
}

// 0x8231D0
void SInterfaceNetSender::SendFreePvpCape(BYTE byCape)
{
    SendValue(OPCODE_FREE_PVP_CAPE, byCape);
}

// 0x823290
void SInterfaceNetSender::SendPartySummonByNpc(DWORD dwNpcId)
{
    SendValue(OPCODE_PARTY_SUMMON_BY_NPC, dwNpcId);
}

// 0x823350
void SInterfaceNetSender::SendPartySummonRequest(DWORD dwPlayerId)
{
    SendValue(OPCODE_PARTY_SUMMON, dwPlayerId);
}

// 0x823410
void SInterfaceNetSender::SendPartySummonReply(DWORD dwRequestId, DWORD dwPartyId, BYTE bAccept)
{
    if ( !BeginNetRequest(OPCODE_PARTY_SUMMON_REPLY, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_PARTY_SUMMON_REPLY);
    msg.BeginWrite();
    msg << dwRequestId << dwPartyId << bAccept;
    Send(msg);
}

// 0x8234F0
void SInterfaceNetSender::SendDungeonExit(DWORD dwNpcId)
{
    SendValue(OPCODE_DUNGEON_EXIT, dwNpcId);
}

// 0x8235B0
void SInterfaceNetSender::SendOpenMarketBuy(LString strSeller, DWORD dwId, DWORD dwRefItemId)
{
    if ( !BeginNetRequest(OPCODE_OPEN_MARKET_BUY, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_OPEN_MARKET_BUY);
    msg.BeginWrite();
    msg.WriteString(strSeller.c_str());
    msg << dwId << dwRefItemId;
    Send(msg);
}

// 0x8237A0
void SInterfaceNetSender::SendOpenMarketSearch(BYTE byMode, BYTE byPage, DWORD dwGroupId, BYTE byClass, LString strName)
{
    if ( !BeginNetRequest(OPCODE_OPEN_MARKET_SEARCH, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_OPEN_MARKET_SEARCH);
    msg.BeginWrite();
    msg << byMode << byPage << dwGroupId << byClass;
    msg.WriteString(strName.c_str());
    Send(msg);
}

// 0x823900
void SInterfaceNetSender::SendOpenMarketClose()
{
    SendEmpty(OPCODE_OPEN_MARKET_CLOSE);
}

// 0x823C20
void SPartyMatchRegistration::Write(CMsgStreamBuffer& msg) const
{
    msg << dwRegId << dwReserved04 << byPartyMode << byPurpose << byMinLevel << byMaxLevel;
    msg.WriteString(strTitle.c_str());
}

// 0x823CC0
void SMentorRegPacket::Write(CMsgStreamBuffer& msg) const
{
    msg << dwRegId << dwCampId << byRecruitKind;
    msg.WriteString(strMessage.c_str());
}

// 0x823D30
void SInterfaceNetSender::SendPartyMatchRegister(const SPartyMatchRegistration* pReg)
{
    if ( !BeginNetRequest(OPCODE_PARTY_MATCH_REGISTER, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_PARTY_MATCH_REGISTER);
    msg.BeginWrite();
    pReg->Write(msg);
    Send(msg);
}

// 0x823DF0
void SInterfaceNetSender::SendPartyMatchUpdate(const SPartyMatchRegistration* pReg)
{
    if ( !BeginNetRequest(OPCODE_PARTY_MATCH_UPDATE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_PARTY_MATCH_UPDATE);
    msg.BeginWrite();
    pReg->Write(msg);
    Send(msg);
}

// 0x823EB0
void SInterfaceNetSender::SendMentorMatchRegister(const SMentorRegPacket* pReg)
{
    if ( !BeginNetRequest(OPCODE_MENTOR_MATCH_REGISTER, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_MENTOR_MATCH_REGISTER);
    msg.BeginWrite();
    pReg->Write(msg);
    Send(msg);
}

// 0x823F70
void SInterfaceNetSender::SendMentorMatchUpdate(const SMentorRegPacket* pReg)
{
    if ( !BeginNetRequest(OPCODE_MENTOR_MATCH_UPDATE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_MENTOR_MATCH_UPDATE);
    msg.BeginWrite();
    pReg->Write(msg);
    Send(msg);
}

// 0x824030
void SInterfaceNetSender::SendJobAlias(DWORD dwNpcId, BYTE byArg, LWString strAlias)
{
    if ( !BeginNetRequest(OPCODE_JOB_ALIAS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_JOB_ALIAS);
    msg.BeginWrite();
    LString strNarrow = WideToLString(strAlias);
    msg << dwNpcId << byArg << strNarrow;
    Send(msg);
}

// 0x824360
void SInterfaceNetSender::SendGuildNotice(const LWString* pTitle, const LWString* pText)
{
    const LString strTitle = WideToLString(SanitizeQuotesAndSemicolon(*pTitle));
    const LString strText = WideToLString(SanitizeQuotesAndSemicolon(*pText));
    if ( !BeginNetRequest(OPCODE_GUILD_NOTICE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_GUILD_NOTICE);
    msg.BeginWrite();
    msg << strTitle << strText;
    Send(msg);
}

// 0x824560
void SInterfaceNetSender::SendTrainingCampNotice(const LWString* pTitle, const LWString* pText)
{
    const LString strTitle = WideToLString(SanitizeQuotesAndSemicolon(*pTitle));
    const LString strText = WideToLString(SanitizeQuotesAndSemicolon(*pText));
    if ( !BeginNetRequest(OPCODE_TC_NOTICE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_TC_NOTICE);
    msg.BeginWrite();
    msg << strTitle << strText;
    Send(msg);
}

// 0x824A30
void SInterfaceNetSender::SendGuildWarRequest(const LWString* pGuildName, BYTE byVictoryPointId, DWORD dwWarPeriod,
                                              __int64 n64Gold)
{
    const BYTE  byReserved = 0;
    const DWORD dwGold = (DWORD)n64Gold;   // only the low DWORD goes out
    if ( BeginNetRequest(OPCODE_GUILD_WAR_REQUEST, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GUILD_WAR_REQUEST);
        msg.BeginWrite();
        WriteNarrow(msg, *pGuildName);
        msg << byReserved << dwWarPeriod << byVictoryPointId << dwGold;
        Send(msg);
    }
    HostileGuildTab()->m_by78C = 1;   // setter 0x5BBF60
}

// 0x824C30
void SInterfaceNetSender::SendFriendRequest(const LWString* pName)
{
    if ( BeginNetRequest(OPCODE_FRIEND_REQUEST, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_FRIEND_REQUEST);
        msg.BeginWrite();
        WriteNarrow(msg, *pName);
        Send(msg);
    }
    static_cast<CNIFFriendWnd*>(g_pCGInterface->FindWnd177Child646())->m_byRequestState = 1;   // 0x5A6300
}

// 0x824DD0
void SInterfaceNetSender::SendChatBlockRequest(BYTE byOp, LWString strName)
{
    if ( !BeginNetRequest(OPCODE_CHAT_BLOCK, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_CHAT_BLOCK);
    msg.BeginWrite();
    LString strNarrow = WideToLString(strName);
    LString strCopy(strNarrow.c_str());
    msg << byOp << strCopy;
    Send(msg);
}

// 0x824F80
void SInterfaceNetSender::SendTrainingCampBan(const LWString* pName)
{
    if ( !BeginNetRequest(OPCODE_TC_BAN, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_TC_BAN);
    msg.BeginWrite();
    WriteNarrow(msg, *pName);
    Send(msg);
}

// 0x825100
void SInterfaceNetSender::SendTrainingCampForceGraduation(const LWString* pName)
{
    if ( !BeginNetRequest(OPCODE_TC_FORCE_GRADUATION, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_TC_FORCE_GRADUATION);
    msg.BeginWrite();
    WriteNarrow(msg, *pName);
    Send(msg);
}

// 0x8252D0
void SInterfaceNetSender::SendQuestRewardSelection(LVector<DWORD>::Type* pItemIds, DWORD dwRewardId)
{
    if ( !BeginNetRequest(OPCODE_QUEST_REWARD_SELECTION, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_QUEST_REWARD_SELECTION);
    msg.BeginWrite();
    const BYTE byCount = pItemIds ? (BYTE)pItemIds->size() : 0;
    msg << dwRewardId << byCount;
    if ( pItemIds )
    {
        for ( size_t i = 0; i < pItemIds->size(); ++i )
            msg << (*pItemIds)[i];
    }
    Send(msg);
}

// 0x825830
void SInterfaceNetSender::SendAccessoryDecomposition(BYTE byMode, LVector<BYTE>::Type* pSlots)
{
    if ( !BeginNetRequest(OPCODE_ALCHEMY_PROCESS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ALCHEMY_PROCESS);
    msg.BeginWrite();
    msg << byMode;
    if ( pSlots && byMode == ALCHEMY_START )
    {
        msg << PROCESS_DECOMPOSITION << (BYTE)pSlots->size();
        WriteInventorySlots(msg, *pSlots);
    }
    Send(msg);
}

// 0x8259A0
void SInterfaceNetSender::SendEquipmentDecomposition(LVector<BYTE>::Type* pSlots)
{
    if ( !BeginNetRequest(OPCODE_DISMANTLE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_DISMANTLE);
    msg.BeginWrite();
    msg << (BYTE)pSlots->size();
    WriteInventorySlots(msg, *pSlots);
    Send(msg);
}

// 0x825AE0
void SInterfaceNetSender::SendManufacturing(BYTE byMode, LVector<BYTE>::Type* pSlots)
{
    if ( !pSlots || !BeginNetRequest(OPCODE_ALCHEMY_PROCESS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ALCHEMY_PROCESS);
    msg.BeginWrite();
    msg << byMode;
    if ( byMode == ALCHEMY_START )
    {
        msg << PROCESS_MANUFACTURING << (BYTE)pSlots->size();
        WriteInventorySlots(msg, *pSlots);
    }
    Send(msg);
}

// 0x825C50
void SInterfaceNetSender::SendReinforcement(LVector<BYTE>::Type* pSlots, BYTE byKind)
{
    if ( !pSlots || !BeginNetRequest(OPCODE_REINFORCE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REINFORCE);
    msg.BeginWrite();
    msg << ALCHEMY_START << byKind << (BYTE)pSlots->size();
    WriteInventorySlots(msg, *pSlots);
    Send(msg);
}

// 0x825DC0
void SInterfaceNetSender::SendStoneReinforcement(LVector<BYTE>::Type* pSlots, BYTE byKind)
{
    if ( !pSlots || !BeginNetRequest(OPCODE_REINFORCE_STONE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REINFORCE_STONE);
    msg.BeginWrite();
    msg << ALCHEMY_START;
    if ( byKind == STONE_KIND_MAGIC )
        msg << STONE_REQUEST_MAGIC;
    else if ( byKind == STONE_KIND_ATTRIBUTE )
        msg << STONE_REQUEST_ATTRIBUTE;
    msg << (BYTE)pSlots->size();
    WriteInventorySlots(msg, *pSlots);
    Send(msg);
}
