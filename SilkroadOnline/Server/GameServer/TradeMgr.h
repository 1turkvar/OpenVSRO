#pragma once

#include <winsock2.h>
#include <windows.h>

#include <hash_map>

#include "BSLib/BSDebug.h"
#include "GameServer/AQItemXChanger.h"
#include "GameServer/GameSingleton.h"

class CGObjChar;
class CGObjPC;
class CMsg;

// The trade between two players (TradeMgr.cpp): the manager (CTradeMgr, 0xCCEE3C) keeps one
// TRADE_INFO (the trade_p2p of the log strings) per trade ID. The steps of a trade
// (TRADE_INFO::dw04): 1 requested (the target is asked by a trs_wait_response of query type 1),
// 2 established, 3 confirmed by both sides, 5 being exchanged by an AQ_ItemXChanger. The step
// of a side (TRADE_SIDE::dw24): 1 the requester / 0 the target after the request, 2
// established, 3 confirmed, 4 exchange accepted. TRADE_SIDE::dw20 is the CharID of the side.
// A player in a trade has the trade ID at +0x1CC0 and its state block (+0x30) +6 at 1
// (requested) or 2 (established).

// ---------------------------------------------------------------------------------------------
// CTradeMgr

class CTradeMgr;
extern CTradeMgr* g_pTradeMgr;      // 0xD6A95C

// The trade manager (0xCCEE3C, a static object of TradeMgr.cpp; vftable 0xAE75A0, 0x30 bytes).
class CTradeMgr : public CGameSingletonT<CTradeMgr, &g_pTradeMgr>
{
public:
    typedef stdext::hash_map<DWORD, TRADE_INFO*> TradeMap;

    // sub_47F2A0 (the static initializer of 0xCCEE3C): the map, the last trade ID 0.
    CTradeMgr();
    // sub_47F3A0 (deleting vf00 0x47F330): DeleteAll, then the map (sub_47F350).
    virtual ~CTradeMgr();                                                   // 0

    // sub_47F410 (__stdcall): every trade deleted, the map emptied.
    void DeleteAll();

    // sub_47F520 (player in ebx, manager in edi, out pushed): *ppTrade is the trade of the
    // player's trade ID (+0x1CC0). 0x181B without a trade ID or trade, 0x1825 when the player
    // is no side of it (*ppTrade is set anyway), 1 otherwise.
    WORD FindTrade(CGObjPC* pPC, TRADE_INFO** ppTrade);
    // sub_47F5B0 (object ID in ebx, manager in edi, trade ID pushed): the object is a side of
    // the trade (FALSE without the trade).
    BOOL IsParticipant(DWORD dwTradeID, DWORD dwObjectID);

    // CTradeMgr::OpenTradeSession (sub_47F620; manager in ecx, requester in edx, target ID and
    // out pushed): a new trade ID (*pdwTradeID, 0 skipped), the question to the target (a
    // trs_wait_response of query type 1), the trade with both sides at step 1 and the item
    // logs 50 / 51. 0x1811 (logged) when the requester cannot trade or the ID is in use, 3
    // without a target player, 0x181E when the target cannot trade, 2 when the question
    // fails, 1 otherwise.
    WORD OpenTradeSession(CGObjPC* pRequester, DWORD dwTargetID, DWORD* pdwTradeID);
    // CTradeMgr::EstablishTradeSession (sub_47F970, __stdcall; trs_wait_response::OnSuccess):
    // the target accepted. Both players closer than 320 go to step 2 (0xB081 to the requester,
    // 0x3085 to the target, item log 52); otherwise the trade is closed with the error.
    void EstablishTradeSession(DWORD dwTargetID, DWORD dwTradeID);

    // sub_47FC30 (player in eax, manager in ecx; five values pushed): the trade of the player
    // must be at dwStep (0x181F otherwise); the side of the player goes to dwSideStep and
    // *pbBoth tells whether both sides are at it. *ppOther is the other player (0x1820
    // without one). The error of FindTrade, 2 when the player is no side, 1 otherwise.
    WORD SetSideStep(CGObjPC* pPC, DWORD dwStep, DWORD dwSideStep, TRADE_INFO** ppTrade,
                     CGObjPC** ppOther, BOOL* pbBoth);
    // sub_47FD20 (player in eax, manager pushed; sub_515820): the side of the player
    // confirms (step 2 -> side step 3, the trade at 3 when both did); its items
    // and gold go to the other player (0x308C by SendSideItems, 0x3089 2 + gold, 0x3086).
    WORD ConfirmTrade(CGObjPC* pPC);
    // CTradeMgr::Exchange (0x47FE40, __stdcall; sub_5158F0): the side of the player accepts
    // (step 3 -> side step 4). When both did the items and the gold are checked and the trade
    // is posted to overlap task 1 as an AQ_ItemXChanger (step 5); the gold of each side
    // becomes what the player gains.
    WORD Exchange(CGObjPC* pPC);

    // Provided by GS19.
    // sub_480530 (__stdcall; AQ_ItemXChanger::OnComplete): the trade ID ended with the
    // exchange done.
    WORD OnExchanged(DWORD dwTradeID);
    // CloseTradeSession (0x4806D0, manager in eax; object ID (0 or a side), trade ID, error
    // pushed): closes the trade with the error.
    WORD CloseTradeSession(DWORD dwObjectID, DWORD dwTradeID, WORD wError);
    // sub_480E50 (trade in edx; ID, mode pushed): the items of the side of the ID (0x308C,
    // TRADE_SIDE::WriteItems) to the players of the trade.
    static WORD SendSideItems(TRADE_INFO* pTrade, DWORD dwID, int nMode);

public:
    DWORD       m_dwLastTradeID;    // +04
    TradeMap    m_mapTrade;         // +08
};

C_ASSERT(FIELD_OFFSET(CTradeMgr, m_dwLastTradeID) == 0x04);
C_ASSERT(FIELD_OFFSET(CTradeMgr, m_mapTrade) == 0x08);
C_ASSERT(sizeof(CTradeMgr) == 0x30);

// sub_442370 and the inlined copies: the trade manager, asserted.
inline CTradeMgr* GetSingleton_CTradeMgr()
{
    if (!g_pTradeMgr)
        BSAssertFail();
    return g_pTradeMgr;
}

// The trade ID of a player (+0x1CC0, 0 without a trade).
inline DWORD GObjPC_GetTradeID(CGObjPC* pPC)
{
    return *(DWORD*)((BYTE*)pPC + 0x1CC0);
}

// ---------------------------------------------------------------------------------------------
// Provided by GS35 (CGObjPC)

// sub_4EA050 (player in esi): the player can start a trade (not in state 0x100 of slot 145,
// alive, state block +6 0 and +7 not 1); a trade ID (+0x1CC0) is asserted to be 0.
BOOL GObjPC_CanStartTrade(CGObjPC* pPC);
// sub_4EA0A0 (trade ID in eax, player in ecx): +0x1CC0 and the trade flag of the inventory
// (sub_4B8F50, 1 for a trade ID, 0 for none).
void GObjPC_SetTradeID(CGObjPC* pPC, DWORD dwTradeID);
// sub_4EA0D0 (query type in bl, value in edi; target, requester ID, request value, three
// DWORDs pushed): posts a trs_wait_response (opcode 0x3080) owned by the target; FALSE when
// it fails.
BOOL Trs_PostWaitResponse(BYTE byQueryType, DWORD dwValue, CGObjChar* pTarget,
                          DWORD dwRequesterID, DWORD dwRequestValue, DWORD dw38, DWORD dw3C,
                          DWORD dw40);

// ---------------------------------------------------------------------------------------------
// Provided by GS28 (CGStorage)

// CGStorage::FindItemSlot (sub_4B8570, storage in esi, item pushed): the slot of the item.
BYTE Storage_FindItemSlot(CPCInventory* pStorage, CGItem* pItem);
