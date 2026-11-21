// GObjPC_Requests.cpp: NPC and COS requests of a player (part 41) and the COS release.

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GObjCOS_Summoned.h"
#include "GameServer/GObjNPCNPC.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Calls.h"
#include "GameServer/GObjPC_COSManager.h"
#include "GameServer/GObjPC_Requests.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/CmdSource.h"
#include "GameServer/Game.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameMath.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GItemExpendable.h"
#include "GameServer/GObjCOS.h"
#include "GameServer/GObjPC_Jobs.h"
#include "GameServer/ClientConfig.h"
#include "GameServer/AQItemQuotation.h"
#include "GameServer/OpenMarket.h"          // GObjServiceSet_FindByKind
#include "BSNet/IBSNet.h"

// Provided by GS1: sub_404B60 (string in eax, message in ecx): a string of the message (WORD
// length, characters).
void Msg_ReadString(std::string* pstrOut, CMsg* pMsg);
// Provided by GS82: the item mall (CSilkmall): 0x411C60 (mall in ecx, ID in eax; the map lookup
// whose code CGameWorldMgr::FindWorld shares) the shop of the ID, NULL without one; sub_6199A0
// (shop in eax, player pushed) the shop data to the player (0xB121), 0 on failure.
void* Silkmall_FindShop(CSilkmall* pMall, WORD wShopID);
int SilkmallShop_SendTo(void* pShop, CGObjPC* pPC);
// Provided by GS91 / GS92: the service objects of the service set of a player (+0x1DFC):
// sub_653F70 (object in eax) its count byte, sub_653F20 (object in eax) one use, slot 7 (+0x1C)
// the request with the message, sub_654790 (object in eax) the second request; 1 or the error.
BYTE ServiceObj_GetCount(void* pObj);
void ServiceObj_Use(void* pObj);
WORD ServiceObj_OnRequest(void* pObj, CMsg* pMsg);
WORD ServiceObj_OnRequest2(void* pObj);
// Provided by GS95: sub_669350 (manager in ebx, JID in ecx, BYTE in al, request in edi): the
// battle arena request of the player.
void BattleArenaManager_Sub669350(CBattleArenaManager* pMgr, DWORD dwJID, BYTE byValue,
                                  CMsg* pMsg);
// Provided by GS91: sub_653560 (entry in esi, BYTE in al): the request on a service entry of
// the player.
void ServiceEntry_Sub653560(GOBJ_SERVICE_ENTRY* pEntry, BYTE byValue);

namespace
{

const WORD MSG_MOUNT_ACK            = 0xB0CB;
const WORD MSG_GACHA_ACK            = 0xB118;
const WORD MSG_INTERACTION18_ACK    = 0xB119;
const WORD MSG_SERVICE_USE_ACK      = 0xB15F;
const WORD MSG_SERVICE_USE2_ACK     = 0xB160;
const WORD MSG_SILKMALL_SHOP_ACK    = 0xB121;
const WORD MSG_BUY_BACK_ACK         = 0xB168;
const WORD MSG_CHEST_ACK            = 0xB03C;
const WORD MSG_COS_STORE_ACK        = 0xB116;
const WORD MSG_COS_RENAME_ACK       = 0xB117;
const WORD MSG_PET_OPTION_ACK       = 0xB420;
const WORD MSG_COS_RELEASE_ACK      = 0xB0C6;
const WORD MSG_COS_SELL_ACK         = 0xB0C7;

// The slot 29 values of the services of kind 5 the two service requests look up.
const int  SERVICE_KIND_USE         = 0x55494C31;
const int  SERVICE_KIND_USE2        = 0x42464931;

// The longest COS name.
const size_t COS_NAME_MAX           = 12;
// The highest price of a sold cart.
const int  COS_SELL_PRICE_MAX       = 10000000;

// The target filter of the NPC requests (GObjChar_FindTarget; the original pushes a DWORD whose
// low WORD only is set).
const DWORD TARGET_FILTER_NPC       = 326;

} // namespace

void GObjPC_OnGachaReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_NPC);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_GACHA_ACK, wResult);
        return;
    }
    wResult = static_cast<CGObjNPCNPC*>(pTarget)->OnGachaRequest(pPC, pMsg);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GACHA_ACK, wResult);
}

void GObjPC_OnInteraction18Req(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_NPC);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_INTERACTION18_ACK, wResult);
        return;
    }
    wResult = static_cast<CGObjNPCNPC*>(pTarget)->OnInteraction18Request(pPC);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_INTERACTION18_ACK, wResult);
}

// Byte 1 mounts the COS of the ID (refused with 5 in motion state, 11 in an active state), byte 0
// dismounts (refused with 5 unless the state byte 14 is 1); anything else answers 2.
void GObjPC_OnMountReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byMount = pMsg->ReadForwardOnly<BYTE>();
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    WORD wResult = 2;
    if (byMount == 1)
    {
        if (pPC->GetMotionState())
        {
            GObjPC_SendError(pPC, MSG_MOUNT_ACK, 5);
            return;
        }
        if (pPC->m_pLifeState[13])
        {
            GObjPC_SendError(pPC, MSG_MOUNT_ACK, 11);
            return;
        }
        if (GObjPC_MountCOS(&wResult, dwGameID, pPC))
            return;
    }
    else if (!byMount)
    {
        if (pPC->m_pLifeState[14] != 1)
        {
            GObjPC_SendError(pPC, MSG_MOUNT_ACK, 5);
            return;
        }
        if (GObjPC_DismountCOS(&wResult, pPC))
            return;
    }
    GObjPC_SendError(pPC, MSG_MOUNT_ACK, wResult);
}

WORD GObjPC_OnCOSCommandReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    return pPC->m_COSManager.OnCOSCommand(dwGameID, pMsg);
}

BOOL GObjPC_AddPetData(CGObjPC* pPC, CharData* pData)
{
    return pPC->m_COSManager.AddPetData(pData);
}

// The reason block goes to the unused fourth argument of ReleaseCOSByID; a failure disconnects
// the player (4).
void PC_ReleaseCOS(DWORD* pdwReason, BYTE byFlag, DWORD dwArg, CGObjPC* pPC, DWORD dwCOSGameID)
{
    if (!pPC->m_COSManager.ReleaseCOSByID(dwCOSGameID, dwArg, byFlag, (DWORD)pdwReason))
    {
        LogPrintf(0x1000000, "PC::RelaseCOS() Failed!!!");
        GObjPC_Disconnect(pPC, 4);
    }
}

// The two DWORDs of the request are read; the service of kind 5 with the values
// (SERVICE_KIND_USE, the second DWORD) handles the message when it has a count left (0x18C6
// without one) and is used once; the answer is {1, both DWORDs}, an error 2 without a service.
void GObjPC_OnServiceUseReq(CGObjPC* pPC, CMsg* pMsg)
{
    WORD wResult = 2;
    DWORD dwArg1 = pMsg->ReadForwardOnly<DWORD>();
    DWORD dwArg2 = pMsg->ReadForwardOnly<DWORD>();
    GOBJ_SERVICE_ENTRY* pEntry = GObjServiceSet_FindKind5(
        (GOBJ_SERVICE_SET*)((BYTE*)pPC + 0x1DFC), SERVICE_KIND_USE, dwArg2);
    if (pEntry)
    {
        void* pObj = *(void**)((BYTE*)pEntry + 0x14);
        if (pObj)
        {
            if (ServiceObj_GetCount(pObj))
            {
                wResult = ServiceObj_OnRequest(pObj, pMsg);
                if (wResult == 1)
                {
                    ServiceObj_Use(pObj);
                    CMsg* pAck = pPC->AllocMsgForPeer(MSG_SERVICE_USE_ACK);
                    BYTE byOk = 1;
                    pAck->WriteBytes(&byOk, 1);
                    pAck->WriteBytes(&dwArg1, 4);
                    pAck->WriteBytes(&dwArg2, 4);
                    pPC->SendMsgToPeer(pAck);
                    return;
                }
            }
            else
            {
                wResult = 0x18C6;
            }
        }
    }
    GObjPC_SendError(pPC, MSG_SERVICE_USE_ACK, wResult);
}

// The same for the service SERVICE_KIND_USE2 through sub_654790; the answer is {result byte,
// both DWORDs}.
void GObjPC_OnServiceUse2Req(CGObjPC* pPC, CMsg* pMsg)
{
    WORD wResult = 2;
    DWORD dwArg1 = pMsg->ReadForwardOnly<DWORD>();
    DWORD dwArg2 = pMsg->ReadForwardOnly<DWORD>();
    GOBJ_SERVICE_ENTRY* pEntry = GObjServiceSet_FindKind5(
        (GOBJ_SERVICE_SET*)((BYTE*)pPC + 0x1DFC), SERVICE_KIND_USE2, dwArg2);
    if (!pEntry)
    {
        GObjPC_SendError(pPC, MSG_SERVICE_USE2_ACK, wResult);
        return;
    }
    void* pObj = *(void**)((BYTE*)pEntry + 0x14);
    if (!pObj)
    {
        GObjPC_SendError(pPC, MSG_SERVICE_USE2_ACK, wResult);
        return;
    }
    wResult = ServiceObj_OnRequest2(pObj);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_SERVICE_USE2_ACK, wResult);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_SERVICE_USE2_ACK);
    BYTE byResult = (BYTE)wResult;
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&dwArg1, 4);
    pAck->WriteBytes(&dwArg2, 4);
    pPC->SendMsgToPeer(pAck);
}

// The item mall shop of the WORD ID is sent (error 2 without a shop or when sending fails).
void GObjPC_OnSilkmallShopReq(CGObjPC* pPC, CMsg* pMsg)
{
    WORD wShopID = pMsg->ReadForwardOnly<WORD>();
    void* pShop = Silkmall_FindShop(GetSingleton_CSilkmall(), wShopID);
    if (!pShop || !SilkmallShop_SendTo(pShop, pPC))
        GObjPC_SendError(pPC, MSG_SILKMALL_SHOP_ACK, 2);
}

WORD GObjPC_FindTradeNPC(DWORD dwTargetID, CGObjPC* pPC)
{
    CGObjChar* pNPC = NULL;
    WORD wResult = GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID);
    if (wResult != 1)
        return wResult;
    return GObjChar_HasInteraction(pNPC, 1) ? 1 : 3;
}

// The buy back from an NPC: the buy back list of the player handles the rest of the message.
void GObjPC_OnBuyBackReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    WORD wResult = GObjPC_FindTradeNPC(dwTargetID, pPC);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_BUY_BACK_ACK, wResult);
        return;
    }
    wResult = pPC->m_BuyBackList.BuyBack(pPC, pMsg);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_BUY_BACK_ACK, wResult);
}

// The chest of an NPC: a player whose chest is not loaded (+0x1D88 0 or +0x1D8C -1) asks the
// NPC (interaction 3); a loaded chest answers 0x1C0E unless the flag byte is 1.
void GObjPC_OnChestReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pNPC, TARGET_FILTER_NPC);
    if (wResult == 1)
    {
        BYTE byFlag = pMsg->ReadForwardOnly<BYTE>();
        const DWORD* pdwChest = (const DWORD*)((BYTE*)&pPC->m_Chest + 0x14);
        if (pdwChest[0] && pdwChest[1] != 0xFFFFFFFF)
        {
            if (byFlag != 1)
                GObjPC_SendError(pPC, MSG_CHEST_ACK, 0x1C0E);
            return;
        }
        wResult = static_cast<CGObjNPCNPC*>(pNPC)->OnChestRequest(pPC);
        if (wResult == 1)
            return;
    }
    GObjPC_SendError(pPC, MSG_CHEST_ACK, wResult);
}

// A pet of the player goes back into its item: only a living player (life state 1) without the
// state bytes 13 / 19 (0x440D / 0x4420; else 0x4411), the pet within 100 units and its command
// source not busy (+0xBC; 0x440D); errors 3 (no pet), 4 (too far), 2 (no item object or the
// job failed).
void GObjPC_OnCOSStoreReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pPC->m_pLifeState[13])
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 0x440D);
        return;
    }
    if (pPC->GetLifeState() != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 0x4411);
        return;
    }
    if (pPC->m_pLifeState[19] == 2)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 0x4420);
        return;
    }
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    COSData* pData = pPC->m_COSManager.FindData(dwGameID);
    if (!pData)
    {
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 3);
        return;
    }
    // BUG(GS-814): the COS of the entry is used without a NULL test.
    CGObjCOS* pCOS = pData->m_pCOS;
    GOBJ_PLACE& cosPlace = GObj_Place(pCOS);
    GOBJ_PLACE& pcPlace = GObj_Place(pPC);
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &cosPlace.x, &pcPlace.x, &cosPlace.wRegionID,
                       &pcPlace.wRegionID);
    if (Vec3_Length(afOffset) >= 100.0)
    {
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 4);
        return;
    }
    if (*(DWORD*)((BYTE*)pCOS->m_pCmdSource + 0xBC))
    {
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 0x440D);
        return;
    }
    if (!Game_FindObjectByID(pData->m_dwItemID) || !pPC->m_COSManager.StoreCOS(pData))
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 2);
}

// The name of a COS without one: 1 .. 12 characters (else 5), a valid character name (else
// 0x440E), then the naming job (its error otherwise).
void GObjPC_OnCOSRenameReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    std::string strName;
    Msg_ReadString(&strName, pMsg);
    if (strName.size() == 0 || strName.size() > COS_NAME_MAX)
    {
        GObjPC_SendError(pPC, MSG_COS_RENAME_ACK, 5);
        return;
    }
    if (!GetSingleton_CGame()->IsValidCharName(strName))
    {
        GObjPC_SendError(pPC, MSG_COS_RENAME_ACK, 0x440E);
        return;
    }
    WORD wError = 1;
    if (!pPC->m_COSManager.RequestRename(dwGameID, &strName, &wError))
        GObjPC_SendError(pPC, MSG_COS_RENAME_ACK, wError);
}

// The option of a gold / silk pet: {1, ID, kind, option} or the error of SetPetOption.
void GObjPC_OnPetOptionReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    DWORD dwOption = pMsg->ReadForwardOnly<DWORD>();
    WORD wResult = CGObjPC_COSManager::SetPetOption(dwOption, &pPC->m_COSManager, dwGameID,
                                                    byKind);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_PET_OPTION_ACK, wResult);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_PET_OPTION_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&dwGameID, 4);
    pAck->WriteBytes(&byKind, 1);
    pAck->WriteBytes(&dwOption, 4);
    pPC->SendMsgToPeer(pAck);
}

// The release of a COS that is not a pet (error 5): a cart drops its items first (slot 398);
// the entry is released (error 2 when that fails), answer {1}.
void GObjPC_OnCOSReleaseReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    COSData* pData = pPC->m_COSManager.FindData(dwGameID);
    if (!pData || !pData->m_pCOS || pData->m_pCOS->IsPet() == 1)
    {
        GObjPC_SendError(pPC, MSG_COS_RELEASE_ACK, 5);
        return;
    }
    if (pData->m_pCOS->IsCart() == 1)
        pData->m_pCOS->DropItems(NULL);
    // The error DWORD goes to the unused fourth argument; it stays 2.
    DWORD dwError = 2;
    if (!pPC->m_COSManager.ReleaseCOSByID(dwGameID, FALSE, 1, (DWORD)&dwError))
    {
        GObjPC_SendError(pPC, MSG_COS_RELEASE_ACK, (WORD)dwError);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_COS_RELEASE_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

// The cart is sold to an NPC in a menu (state 6) that offers interaction 11 (else 3): kind 3
// only (else 5), a sellable cart (0x440A) without items (0x440B), the state byte 14 not 1
// (0x4409). The player gets the price of the reference (1 .. 10,000,000; reason 8) and the
// cart is released; answer {1, kind}. Other states are ignored.
void GObjPC_OnCOSSellReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pPC->m_pLifeState[6] != 6)
        return;
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1
        || pNPC->m_setInteractionPerGObj.find(11) == pNPC->m_setInteractionPerGObj.end())
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 3);
        return;
    }
    CGObjCOS* pCart = pPC->m_COSManager.GetCart();
    if (!pCart)
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 5);
        return;
    }
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    if (byKind != 3)
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 5);
        return;
    }
    if (!pCart->CanSell())
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 0x440A);
        return;
    }
    if (pCart->InventoryHasItem() == 1)
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 0x440B);
        return;
    }
    if (pPC->m_pLifeState[14] == 1)
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 0x4409);
        return;
    }
    const BYTE* pRef = *(const BYTE**)((BYTE*)pCart->m_pRecord + 0x18);
    int nPrice = *(const int*)(pRef + 0xB0);
    if (nPrice < 1)
        nPrice = 1;
    else if (nPrice >= COS_SELL_PRICE_MAX)
        nPrice = COS_SELL_PRICE_MAX;
    pPC->OffsetGold(nPrice, 8, 1, 0);
    DWORD dwReason = 1;
    PC_ReleaseCOS(&dwReason, 0, 1, pPC, pCart->m_dwGameID);
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_COS_SELL_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&byKind, 1);
    pPC->SendMsgToPeer(pAck);
}

// ---------------------------------------------------------------------------------------------
// Part 43: the client configuration and the 0x711B relay

void GObjPC_OnClientConfigRequest(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    switch (byKind)
    {
    case 0:
        pPC->m_ClientConfig.Reset(pMsg);
        return;
    case 1:
        pPC->m_ClientConfig.OnSetQuickSlot(pMsg);
        return;
    case 2:
        pPC->m_ClientConfig.OnSetOptions(pMsg);
        return;
    }
    LogPrintf(0x2000001, "Unhandled Client Config Data Msg Type was Detected!!! (%d)", byKind);
    BSAssertFail();
}

void GObjPC_RelayRequest711B(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE abyValue[2] = { 0, 0 };
    *pMsg >> abyValue[0];
    *pMsg >> abyValue[1];
    CMsg* pRelay = g_pBSNet->AllocMsg(FALSE);
    pRelay->SetOpcode(0x711B);
    DWORD dwJID = pPC->GetJID();
    DWORD dwGameID = pPC->m_dwGameID;
    pRelay->WriteBytes(&dwJID, 4);
    pRelay->WriteBytes(&dwGameID, 4);
    pRelay->WriteBytes(&abyValue[0], 1);
    pRelay->WriteBytes(&abyValue[1], 1);
    MainProcess_SendToShardManager(pRelay);
}

// ---------------------------------------------------------------------------------------------
// Part 43: the battle arena, service entry and item quotation requests

void GObjPC_OnBattleArenaReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byValue;
    *pMsg >> byValue;
    if (!g_pBattleArenaManager)
        BSAssertFail();
    CBattleArenaManager* pMgr = g_pBattleArenaManager;
    BattleArenaManager_Sub669350(pMgr, pPC->GetJID(), byValue, pMsg);
}

void GObjPC_OnServiceEntryReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byKind;
    BYTE byValue;
    *pMsg >> byKind;
    *pMsg >> byValue;
    GOBJ_SERVICE_ENTRY* pEntry =
        GObjServiceSet_FindByKind((GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr, byKind);
    if (pEntry)
        ServiceEntry_Sub653560(pEntry, byValue);
}

void GObjPC_OnItemQuotationReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwNpcID = 0;
    *pMsg >> dwNpcID;
    AQ_ItemQuotation* pJob = AQ_ItemQuotation::Alloc();
    if (!pJob->Init(dwNpcID, pPC->GetJID()))
    {
        // Init always succeeds; the job would still be posted after its return to the pool.
        LogPrintf(0x1000000, "Failed to initialize ItemQuotation Data");
        pJob->ReturnToPool();
    }
    if (!GameDBJob_Post(pJob, 0))
        LogPrintf(0x1000000, "Failed to initialize ItemQuotation Data");
}
