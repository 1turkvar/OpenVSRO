// GObjPC_OpenMarket.cpp: the open market search of a player (part 43). The search contexts
// belong to COpenMarketMgr (g_pOpenMarketMgr 0xD6A958, OpenMarket.h).

#include "SR_GameServer/Object/GObjPC_OpenMarket.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/FleaMarket.h"          // GObjPC_4F0A00
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCProvidedA.h"     // GObjPC_EndOpenMarketSearch
#include "SR_GameServer/OpenMarketAgent.h"

namespace
{

const WORD MSG_OPEN_MARKET_SEARCH_END_ACK   = 0xB507;
const WORD OPEN_MARKET_ERROR_STATE          = 0x7016;

// State byte 6 of the state block: 9 while the player searches the open market.
const BYTE PC_STATE_OPEN_MARKET_SEARCH      = 9;
const BYTE PC_STATE_NONE                    = 0;

} // namespace

WORD GObjPC_StartOpenMarketSearch(CGObjPC* pPC)
{
    if (GObjPC_4F0A00(pPC, 1) == 1)
        return OPEN_MARKET_ERROR_STATE;
    if (pPC->GetMotionState() == 4)
        pPC->ChangeMotion(4);
    pPC->vf426();
    pPC->m_pLifeState[6] = PC_STATE_OPEN_MARKET_SEARCH;
    return 1;
}

// sub_51B5D0 (player in esi; sub_4DEF00, sub_4DF050, sub_51B610)
void GObjPC_EndOpenMarketSearch(CGObjPC* pPC)
{
    pPC->m_pLifeState[6] = PC_STATE_NONE;
    if (!g_pOpenMarketMgr)
        BSAssertFail();
    COpenMarketMgr* pMgr = g_pOpenMarketMgr;
    pMgr->RemoveContext((DWORD)pPC->GetID64());
}

void GObjPC_OnOpenMarketSearchEndReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    GObjPC_EndOpenMarketSearch(pPC);
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_OPEN_MARKET_SEARCH_END_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}
