// GObjPC_Messenger.cpp: the messenger requests of a player (part 42): checked here and carried
// out by the messenger manager (CManager_D6A998, GetSingleton_CMessengerMgr).

#include "SR_GameServer/Object/GObjPC_Messenger.h"

#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/FleaMarket.h"          // GObjPC_4F0A00
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameWorldExtern.h"     // GObjPC_SendError
#include "SR_GameServer/GItemExpendable.h"     // Guild_GetLevel
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/Messenger.h"            // Messenger_RequestAddFriend
#include "SR_GameServer/Object/GObjPC_MsgHandler.h"        // Guild_FindMemberByName
#include "SR_GameServer/Object/GObjPC_Requests.h"     // GObjPC_OnWhisperBlockReq
#include "SR_GameServer/WhisperManager.h"

namespace
{

const WORD MSG_MESSENGER_B302_ACK   = 0xB302;
const WORD MSG_MESSENGER_B304_ACK   = 0xB304;
const WORD MSG_MESSENGER_B308_ACK   = 0xB308;
const WORD MSG_MESSENGER_B309_ACK   = 0xB309;
const WORD MSG_MESSENGER_B30A_ACK   = 0xB30A;
const WORD MSG_MESSENGER_MAIL_ACK   = 0xB30C;

const WORD MESSENGER_ERROR_NAME     = 0x6410;
const WORD MESSENGER_ERROR_LEVEL    = 0x6415;
const WORD MESSENGER_ERROR_NO_GUILD = 0x6416;

// The kinds of the guild mail: 1 the listed guild members (guild level 3), 2 any names (guild
// level 4).
const BYTE GUILD_MAIL_MEMBERS       = 1;
const BYTE GUILD_MAIL_ANY           = 2;

void SendRefused(CGObjPC* pPC, CMsg* pMsg, WORD wOpcode, WORD wError)
{
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, wOpcode, wError);
}

} // namespace

void GObjPC_OnMessengerReqB302(CGObjPC* pPC, CMsg* pMsg)
{
    std::string strName;
    *pMsg >> strName;
    GetSingleton_CMessengerMgr();
    WORD wResult = Messenger_RequestAddFriend(pPC, strName);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_B302_ACK, wResult);
}

void GObjPC_OnMessengerReqB304(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwValue = pMsg->ReadForwardOnly<DWORD>();
    GetSingleton_CMessengerMgr();
    WORD wResult = MessengerMgr_Sub5D77D0(pPC, dwValue);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_B304_ACK, wResult);
}

void GObjPC_OnMessengerReqB309(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 0) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    std::string strName1;
    std::string strName2;
    *pMsg >> strName1 >> strName2;
    std::string strResult;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName1, strResult) == 1)
    {
        GObjPC_SendError(pPC, MSG_MESSENGER_B309_ACK, 2);
        return;
    }
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName2, strResult) == 1)
    {
        GObjPC_SendError(pPC, MSG_MESSENGER_B309_ACK, MESSENGER_ERROR_NAME);
        return;
    }
    GetSingleton_CMessengerMgr();
    WORD wResult = MessengerMgr_Sub5D7890(pPC, &strName1, &strName2);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_B309_ACK, wResult);
}

void GObjPC_OnGuildMailReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 0) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    CGuildCommon* pGuild = (CGuildCommon*)pPC->m_pGuildMember;
    if (!pGuild)
    {
        SendRefused(pPC, pMsg, MSG_MESSENGER_MAIL_ACK, MESSENGER_ERROR_NO_GUILD);
        return;
    }
    BYTE byKind;
    *pMsg >> byKind;
    if (byKind == GUILD_MAIL_MEMBERS)
    {
        if (Guild_GetLevel(pGuild) < 3)
        {
            SendRefused(pPC, pMsg, MSG_MESSENGER_MAIL_ACK, MESSENGER_ERROR_LEVEL);
            return;
        }
    }
    else if (byKind == GUILD_MAIL_ANY)
    {
        if (Guild_GetLevel(pGuild) < 4)
        {
            SendRefused(pPC, pMsg, MSG_MESSENGER_MAIL_ACK, MESSENGER_ERROR_LEVEL);
            return;
        }
    }
    else
    {
        SendRefused(pPC, pMsg, MSG_MESSENGER_MAIL_ACK, 5);
        return;
    }
    BYTE byCount;
    *pMsg >> byCount;
    std::string strResult;
    std::string strName;
    std::vector<std::string> vecName;
    vecName.reserve(byCount);
    for (int i = 0; i < byCount; ++i)
    {
        *pMsg >> strName;
        if (GetSingleton_CShardDB()->CheckSqlInjection(strName, strResult) == 1)
        {
            pMsg->SkipRemaining();
            return;
        }
        if (byKind != GUILD_MAIL_MEMBERS || Guild_FindMemberByName(strName.c_str(), pGuild))
            vecName.push_back(strName);
    }
    std::string strText;
    *pMsg >> strText;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strText, strResult) == 1)
        return;
    GetSingleton_CMessengerMgr();
    WORD wResult = MessengerMgr_SendGuildMail(&vecName, pPC, &strText);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_MAIL_ACK, wResult);
}

void GObjPC_OnMessengerReqB308(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byValue = pMsg->ReadForwardOnly<BYTE>();
    GetSingleton_CMessengerMgr();
    WORD wResult = MessengerMgr_Sub5D79C0(pPC, byValue);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_B308_ACK, wResult);
}

void GObjPC_OnMessengerReqB30A(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byValue = pMsg->ReadForwardOnly<BYTE>();
    GetSingleton_CMessengerMgr();
    WORD wResult = MessengerMgr_Sub5D7A90(pPC, byValue);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_B30A_ACK, wResult);
}

// ---------------------------------------------------------------------------------------------
// The whisper block list (part 43)

void GObjPC_OnWhisperBlockReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byKind = 0;
    BYTE byResult = 4;
    pPC->GetID64();
    std::string strName;
    WMGR::CWhisperManager* pMgr = &pPC->m_WhisperMgr;
    if (!pMgr)
        BSAssertFail();
    *pMsg >> byKind;
    *pMsg >> strName;
    if (byKind == 1)
    {
        switch (pMgr->AddBlock(strName))
        {
        case 0:
            return;
        case 1:
            byResult = 3;
            break;
        case 2:
            byResult = 1;
            break;
        case 3:
            byResult = 2;
            break;
        default:
            byResult = 4;
            break;
        }
    }
    else if (byKind == 2)
    {
        int nResult = pMgr->DelBlock(strName);
        if (nResult == 0)
            return;
        byResult = (BYTE)(2 * (nResult != 3) + 2);
    }
    else
    {
        BSAssertFail();
    }
    CMsg* pAck = pPC->AllocMsgForPeer(0xB30D);
    pAck->WriteBytes(&byKind, 1);
    pAck->WriteBytes(&byResult, 1);
    pPC->SendMsgToPeer(pAck);
}
