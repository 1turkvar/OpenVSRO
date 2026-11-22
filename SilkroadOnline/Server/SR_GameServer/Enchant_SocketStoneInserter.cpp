#include "SR_GameServer/Enchant_SocketStoneInserter.h"

#include <new>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/Bless_AvatarItemWithNPC.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/Enchant_EnchantAvatarItem.h"
#include "SR_GameServer/Enchant_Reinforce.h"
#include "SR_GameServer/Enchant_SocketMaker.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/MsgStream.h"

namespace
{

// The answers.
const WORD MSG_REINFORCE_ACK        = 0xB150;
const WORD MSG_STONE_ENCHANT_ACK    = 0xB151;
const WORD MSG_SOCKET_ACK           = 0xB16A;
const WORD MSG_AVATAR_ENCHANT       = 0x34A8;
const WORD MSG_BLESS_AVATAR         = 0x34AA;

// The results of the requests.
enum
{
    MAKESTUFF_ERR_NOT_EQUIP         = 0x5408,
    MAKESTUFF_ERR_DEVIL_SPIRIT      = 0x540F,
    MAKESTUFF_ERR_NO_COUNT          = 0x5413,   // a request with no item
    MAKESTUFF_ERR_INVALID_SLOT      = 0x5414,
    MAKESTUFF_ERR_DB_JOB            = 0x5428,   // result flag 0x40
};

// The character state the requests set and clear (slot 171).
const DWORD CHAR_STATE_MAKESTUFF = 15;

inline BOOL IsInventorySlot(BYTE bySlot)
{
    return (BYTE)(bySlot - 13) <= 0x62;
}

inline void SkipMsg(CMsg* pMsg)
{
    pMsg->m_wReadPos = pMsg->m_wWritePos;
}

// The stream 0xCD3A80 (g_PCDataStream) attached to a packet (sub_42C8F0).
inline CMsgStream& PCDataStream_Attach(CMsg* pMsg)
{
    CMsgStream& stream = static_cast<CMsgStream&>(g_PCDataStream);
    new (&stream) CMsgStream(pMsg);
    return stream;
}

// The answer of a failed make-stuff request by its kind (3, 6, 8: 0xB150; 4, 5: 0xB151; 7:
// 0x34A8); nothing for another kind.
void SendMakeStuffError(CGObjPC* pPC, BYTE byKind, WORD wResult)
{
    switch (byKind)
    {
    case 3:
    case 6:
    case 8:
        GObjPC_SendError(pPC, MSG_REINFORCE_ACK, wResult);
        break;
    case 4:
    case 5:
        GObjPC_SendError(pPC, MSG_STONE_ENCHANT_ACK, wResult);
        break;
    case 7:
        GObjPC_SendError(pPC, MSG_AVATAR_ENCHANT, wResult);
        break;
    }
}

// The enchant object of a make-stuff kind (sub_506740 / sub_507CF0); NULL for kind 6 and any
// other.
CEnchant* CreateEnchant(CGObjPC* pPC, BYTE byKind)
{
    switch (byKind)
    {
    case MAKESTUFF_KIND_REINFORCE:
        return new CEnchant_Reinforce(pPC);
    case MAKESTUFF_KIND_MAGIC_STONE:
        return new CEnchant_EnchantMagicStone(pPC);
    case MAKESTUFF_KIND_ATTR_STONE:
        return new CEnchant_EnchantAttrStone(pPC);
    case MAKESTUFF_KIND_AVATAR:
        return new CEnchant_EnchantAvatarItem(pPC);
    case MAKESTUFF_KIND_UPPER_REINFORCE:
        return new CEnchant_UpperReinforce(pPC);
    }
    return NULL;
}

// BUG(GS-790): the enchant objects are freed without a destructor (CEnchant has no virtual
// one); the text of an avatar enchantment leaks.
inline void FreeEnchant(CEnchant* pEnchant)
{
    operator delete(pEnchant);
}

// sub_506E20 / sub_506EE0 / sub_507910: a running request is cancelled (answer 1, 1).
void CancelMakeStuff(CGObjPC* pPC, WORD wOpcode)
{
    PC_MAKESTUFF_STATE& state = pPC->m_MakeStuff;
    if (state.dw02 && state.dw06 != 3)
    {
        state.Reset();
        pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
        CMsg* pMsg = pPC->AllocMsgForPeer(wOpcode);
        BYTE byResult = 1;
        BYTE byOne = 1;
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&byOne, 1);
        pPC->SendMsgToPeer(pMsg);
    }
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The steps of the tick

void GObjPC_ExecuteMakeStuff(CGObjPC* pPC)
{
    PC_MAKESTUFF_STATE& state = pPC->m_MakeStuff;
    WORD wResult;
    CEnchant* pEnchant = NULL;
    switch (state.by01)
    {
    case MAKESTUFF_KIND_REINFORCE:
    case MAKESTUFF_KIND_MAGIC_STONE:
    case MAKESTUFF_KIND_ATTR_STONE:
    case MAKESTUFF_KIND_AVATAR:
    case MAKESTUFF_KIND_UPPER_REINFORCE:
        pEnchant = CreateEnchant(pPC, state.by01);
        break;
    case 6:
        break;
    default:
        BSAssertFail();
        break;
    }
    if (!pEnchant)
    {
        wResult = 2;
    }
    else
    {
        DWORD dwFlags = 0;
        wResult = pEnchant->Execute(&dwFlags);
        if (wResult == 1 && (dwFlags & 0x40))
            wResult = MAKESTUFF_ERR_DB_JOB;
        if (wResult == 1 && !(dwFlags & 0x40))
        {
            BYTE byDestroyed = (dwFlags & 0x10) != 0;
            BYTE bySuccess = (BYTE)(dwFlags & 1);
            CMsg* pMsg = NULL;
            BOOL bKnownKind = TRUE;
            switch (state.by01)
            {
            case MAKESTUFF_KIND_REINFORCE:
            case MAKESTUFF_KIND_UPPER_REINFORCE:
                pMsg = pPC->AllocMsgForPeer(MSG_REINFORCE_ACK);
                break;
            case MAKESTUFF_KIND_MAGIC_STONE:
            case MAKESTUFF_KIND_ATTR_STONE:
                pMsg = pPC->AllocMsgForPeer(MSG_STONE_ENCHANT_ACK);
                break;
            case 6:
                BSAssertFail();
                bKnownKind = FALSE;
                break;
            case MAKESTUFF_KIND_AVATAR:
                pMsg = pPC->AllocMsgForPeer(MSG_AVATAR_ENCHANT);
                break;
            }
            if (bKnownKind)
            {
                BYTE byOne = 1;
                BYTE byTwo = 2;
                pMsg->WriteBytes(&byOne, 1);
                pMsg->WriteBytes(&byTwo, 1);
                pMsg->WriteBytes(&bySuccess, 1);
                CMsgStream& stream = PCDataStream_Attach(pMsg);
                PC_MAKESTUFF_ENTRY* pEntries = pEnchant->GetEntries();
                stream.Write<BYTE>((BYTE)pEntries->dwSlot);
                if (bySuccess == 1)
                {
                    ((CGItem*)pEntries->dw4)->WriteToStream(&stream, 1);
                }
                else
                {
                    stream.Write<BYTE>(byDestroyed);
                    if (!byDestroyed)
                        ((CGItem*)pEntries->dw4)->WriteToStream(&stream, 1);
                }
                stream.Detach(pMsg);
                pEnchant->ConsumeItems(byDestroyed);
                BOOL bLast = ++state.dw0E == state.dw0A;
                state.dw06 = 0;
                if (bLast)
                {
                    state.Reset();
                    pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
                }
                FreeEnchant(pEnchant);
                pPC->SendMsgToPeer(pMsg);
                return;
            }
        }
    }
    pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
    if (pEnchant)
        FreeEnchant(pEnchant);
    SendMakeStuffError(pPC, state.by01, wResult);
    state.Reset();
}

void GObjPC_ExecuteSocketInsert(CGObjPC* pPC)
{
    PC_MAKESTUFF_STATE& state = pPC->m_MakeStuff;
    WORD wResult = 2;
    CEnchant* pEnchant = NULL;
    if (state.by01 != MAKESTUFF_KIND_SOCKET_INSERT)
    {
        BSAssertFail();
    }
    else
    {
        pEnchant = new CEnchant_SocketStoneInserter(pPC, state.by00);
        if (pEnchant)
        {
            DWORD dwFlags = 0;
            wResult = pEnchant->Execute(&dwFlags);
            if (wResult == 1)
            {
                CMsg* pMsg = NULL;
                if (state.by01 == MAKESTUFF_KIND_SOCKET_INSERT)
                {
                    pMsg = pPC->AllocMsgForPeer(MSG_SOCKET_ACK);
                    BYTE byOne = 1;
                    BYTE byTwo = 2;
                    pMsg->WriteBytes(&byOne, 1);
                    pMsg->WriteBytes(&byTwo, 1);
                }
                CMsgStream& stream = PCDataStream_Attach(pMsg);
                PC_MAKESTUFF_ENTRY* pEntries = pEnchant->GetEntries();
                stream.Write<BYTE>((BYTE)pEntries->dwSlot);
                ((CGItem*)pEntries->dw4)->WriteToStream(&stream, 1);
                stream.Detach(pMsg);
                pEnchant->ConsumeItems(FALSE);
                BOOL bLast = ++state.dw0E == state.dw0A;
                state.dw06 = 0;
                if (bLast)
                {
                    state.Reset();
                    pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
                }
                FreeEnchant(pEnchant);
                pPC->SendMsgToPeer(pMsg);
                return;
            }
        }
    }
    pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
    if (pEnchant)
        FreeEnchant(pEnchant);
    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_SOCKET_ACK);
    if (state.by01 == MAKESTUFF_KIND_SOCKET_INSERT)
    {
        BYTE byResult = 2;
        BYTE byOp = 2;
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&byOp, 1);
        pMsg->WriteBytes(&wResult, 2);
    }
    else
    {
        BSAssertFail();
    }
    pPC->SendMsgToPeer(pMsg);
    state.Reset();
}

// ---------------------------------------------------------------------------------------------
// The requests

void GObjPC_OnReinforceReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pMsg->ReadForwardOnly<BYTE>() == 2)
    {
        BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
        GObjPC_PrepareMakeStuff(pPC, byKind, pMsg);
        return;
    }
    CancelMakeStuff(pPC, MSG_REINFORCE_ACK);
}

void GObjPC_OnStoneEnchantReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pMsg->ReadForwardOnly<BYTE>() == 2)
    {
        BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
        GObjPC_PrepareMakeStuff(pPC, byKind, pMsg);
        return;
    }
    CancelMakeStuff(pPC, MSG_STONE_ENCHANT_ACK);
}

void GObjPC_OnAvatarEnchantReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pMsg->ReadForwardOnly<BYTE>() == 2)
    {
        GObjPC_PrepareMakeStuff(pPC, MAKESTUFF_KIND_AVATAR, pMsg);
        return;
    }
    CancelMakeStuff(pPC, MSG_AVATAR_ENCHANT);
}

void GObjPC_OnSocketReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byOp = pMsg->ReadForwardOnly<BYTE>();
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    switch (byOp)
    {
    case 1:
    {
        PC_MAKESTUFF_STATE& state = pPC->m_MakeStuff;
        if (state.dw02 && state.dw06 != 3)
        {
            state.Reset();
            pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
            CMsg* pAns = pPC->AllocMsgForPeer(MSG_SOCKET_ACK);
            BYTE byResult = 1;
            pAns->WriteBytes(&byResult, 1);
            pAns->WriteBytes(&byOp, 1);
            pAns->WriteBytes(&byKind, 1);
            pPC->SendMsgToPeer(pAns);
        }
        break;
    }
    case 2:
        GObjPC_PrepareSocketInsert(pPC, byKind, pMsg);
        break;
    case 3:
    case 4:
        GObjPC_SocketMakeOrErase(pPC, byKind, pMsg);
        break;
    default:
        BSAssertFail();
        break;
    }
}

void GObjPC_SocketMakeOrErase(CGObjPC* pPC, BYTE byKind, CMsg* pMsg)
{
    WORD wResult = 2;
    CEnchant* pEnchant = NULL;
    BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
    BYTE bySocket = pMsg->ReadForwardOnly<BYTE>();
    if (byKind == MAKESTUFF_KIND_SOCKET_MAKE)
    {
        pEnchant = new CEnchant_SocketMaker(pPC, bySocket);
    }
    else if (byKind == MAKESTUFF_KIND_SOCKET_ERASE)
    {
        pEnchant = new CEnchant_SocketStoneEraser(pPC, bySocket);
    }
    else
    {
        BSAssertFail();
        SkipMsg(pMsg);
    }
    if (pEnchant)
    {
        CGItem* pItem;
        if (!IsInventorySlot(bySlot))
            wResult = SOCKET_ERR_INVALID_SLOT;
        else if ((pItem = pPC->GetInventoryItem(bySlot)) == NULL)
            wResult = 3;
        else if ((wResult = MakeStuff_CheckTarget(pItem)) == 1 &&
                 (wResult = pEnchant->InsertItem(bySlot, pItem)) == 1)
        {
            if (byKind == MAKESTUFF_KIND_SOCKET_MAKE)
            {
                wResult = static_cast<CEnchant_SocketMaker*>(pEnchant)->FindStone();
            }
            else if (byKind == MAKESTUFF_KIND_SOCKET_ERASE)
            {
                wResult = static_cast<CEnchant_SocketStoneEraser*>(pEnchant)->FindStone();
            }
            else
            {
                BSAssertFail();
                wResult = 2;
            }
            if (wResult == 1)
            {
                DWORD dwFlags = 0;
                wResult = pEnchant->Execute(&dwFlags);
                if (wResult == 1)
                {
                    CMsg* pAns = pPC->AllocMsgForPeer(MSG_SOCKET_ACK);
                    BYTE byResult = 1;
                    BYTE byOp;
                    if (byKind == MAKESTUFF_KIND_SOCKET_MAKE)
                    {
                        byOp = 3;
                        pAns->WriteBytes(&byResult, 1);
                        pAns->WriteBytes(&byOp, 1);
                    }
                    else if (byKind == MAKESTUFF_KIND_SOCKET_ERASE)
                    {
                        byOp = 4;
                        pAns->WriteBytes(&byResult, 1);
                        pAns->WriteBytes(&byOp, 1);
                    }
                    CMsgStream& stream = PCDataStream_Attach(pAns);
                    stream.Write<BYTE>((BYTE)pEnchant->m_aEntry[0].dwSlot);
                    ((CGItem*)pEnchant->m_aEntry[0].dw4)->WriteToStream(&stream, 1);
                    stream.Detach(pAns);
                    pEnchant->ConsumeItems(FALSE);
                    FreeEnchant(pEnchant);
                    pPC->SendMsgToPeer(pAns);
                    return;
                }
            }
        }
    }
    else if (byKind == MAKESTUFF_KIND_SOCKET_MAKE || byKind == MAKESTUFF_KIND_SOCKET_ERASE)
    {
        SkipMsg(pMsg);
    }
    SkipMsg(pMsg);
    if (pEnchant)
        FreeEnchant(pEnchant);
    CMsg* pAns = pPC->AllocMsgForPeer(MSG_SOCKET_ACK);
    BYTE byOp;
    if (byKind == MAKESTUFF_KIND_SOCKET_MAKE)
    {
        byOp = 3;
    }
    else if (byKind == MAKESTUFF_KIND_SOCKET_ERASE)
    {
        byOp = 4;
    }
    else
    {
        BSAssertFail();
        pPC->SendMsgToPeer(pAns);
        return;
    }
    BYTE byResult = 2;
    pAns->WriteBytes(&byResult, 1);
    pAns->WriteBytes(&byOp, 1);
    pAns->WriteBytes(&wResult, 2);
    pPC->SendMsgToPeer(pAns);
}

void GObjPC_PrepareSocketInsert(CGObjPC* pPC, BYTE byKind, CMsg* pMsg)
{
    PC_MAKESTUFF_STATE& state = pPC->m_MakeStuff;
    WORD wResult = 2;
    CEnchant* pEnchant = NULL;
    BYTE byTarget = pMsg->ReadForwardOnly<BYTE>();
    BYTE byStone = pMsg->ReadForwardOnly<BYTE>();
    BYTE bySocket = pMsg->ReadForwardOnly<BYTE>();
    if (byKind == MAKESTUFF_KIND_SOCKET_INSERT)
    {
        pEnchant = new CEnchant_SocketStoneInserter(pPC, bySocket);
        if (pEnchant)
        {
            pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 2);
            if (!IsInventorySlot(byTarget) || !IsInventorySlot(byStone))
            {
                wResult = SOCKET_ERR_INVALID_SLOT;
            }
            else
            {
                CGItem* pItem = pPC->GetInventoryItem(byTarget);
                if (!pItem)
                {
                    wResult = 3;
                }
                else if ((wResult = pEnchant->InsertItem(byTarget, pItem)) == 1)
                {
                    CGItem* pStone = pPC->GetInventoryItem(byStone);
                    if (!pStone)
                    {
                        wResult = 3;
                    }
                    else if ((wResult = pEnchant->InsertItem(byStone, pStone)) == 1)
                    {
                        state.by00 = bySocket;
                        state.by01 = MAKESTUFF_KIND_SOCKET_INSERT;
                        state.dw02 = 1;
                        state.dw06 = 0;
                        state.dw0E = 0;
                        state.dw0A = 1;
                        FreeEnchant(pEnchant);
                        return;
                    }
                }
            }
        }
        else
        {
            SkipMsg(pMsg);
        }
    }
    else
    {
        BSAssertFail();
        SkipMsg(pMsg);
    }
    SkipMsg(pMsg);
    pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
    if (pEnchant)
        FreeEnchant(pEnchant);
    CMsg* pAns = pPC->AllocMsgForPeer(MSG_SOCKET_ACK);
    if (byKind == MAKESTUFF_KIND_SOCKET_INSERT)
    {
        BYTE byResult = 2;
        BYTE byOp = 2;
        pAns->WriteBytes(&byResult, 1);
        pAns->WriteBytes(&byOp, 1);
        pAns->WriteBytes(&wResult, 2);
    }
    else
    {
        BSAssertFail();
    }
    pPC->SendMsgToPeer(pAns);
    state.Reset();
}

void GObjPC_PrepareMakeStuff(CGObjPC* pPC, BYTE byKind, CMsg* pMsg)
{
    BYTE byCount = pMsg->ReadForwardOnly<BYTE>();
    CEnchant* pEnchant = CreateEnchant(pPC, byKind);
    if (!pEnchant)
    {
        SkipMsg(pMsg);
        return;
    }
    pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 2);
    WORD wResult;
    if (!byCount)
    {
        wResult = MAKESTUFF_ERR_NO_COUNT;
    }
    else
    {
        int nDone = 0;
        for (;;)
        {
            BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
            if (bySlot < 13 || bySlot >= 0x70)
            {
                wResult = MAKESTUFF_ERR_INVALID_SLOT;
                break;
            }
            CGItem* pItem = pPC->GetInventoryItem(bySlot);
            if (!pItem)
            {
                wResult = 3;
                break;
            }
            if (!nDone)
            {
                wResult = MakeStuff_CheckTarget(pItem);
                if (wResult != 1)
                    break;
            }
            wResult = pEnchant->InsertItem(bySlot, pItem);
            if (wResult != 1)
                break;
            if (++nDone >= byCount)
            {
                PC_MAKESTUFF_STATE& state = pPC->m_MakeStuff;
                state.dw02 = 1;
                state.dw0A = 1;
                state.by01 = byKind;
                state.dw06 = 0;
                state.dw0E = 0;
                FreeEnchant(pEnchant);
                return;
            }
        }
    }
    SkipMsg(pMsg);
    pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
    FreeEnchant(pEnchant);
    SendMakeStuffError(pPC, byKind, wResult);
    pPC->m_MakeStuff.Reset();
}

WORD MakeStuff_CheckTarget(CGItem* pItem)
{
    if (!pItem->IsEquip() || pItem->IsJobEquip() == 1)
        return MAKESTUFF_ERR_NOT_EQUIP;
    if (pItem->IsDevilSpirit() != 1)
        return 1;
    const RefObjItem* pRef = static_cast<const RefObjItem*>(GItem_GetRecord(pItem)->m_pRefObj);
    if (pRef && pRef->Params[1].Param == 1)
        return 1;
    return MAKESTUFF_ERR_DEVIL_SPIRIT;
}

void GObjPC_OnBlessAvatarItemReq(CGObjPC* pPC, CMsg* pMsg)
{
    std::string strText;
    BYTE bySlot;
    pMsg->Read(bySlot);
    *pMsg >> strText;
    WORD wResult;
    if (!IsInventorySlot(bySlot))
    {
        wResult = 9;
    }
    else
    {
        CGItem* pItem = pPC->GetInventoryItem(bySlot);
        if (!pItem)
        {
            wResult = 3;
        }
        else if (!pItem->IsAvatarItem())
        {
            wResult = 8;
        }
        else
        {
            CBless_AvatarItemWithNPC* pBless = new CBless_AvatarItemWithNPC(pPC);
            if (!pBless)
            {
                SkipMsg(pMsg);
                return;
            }
            wResult = pBless->Init(bySlot, pItem, strText);
            if (wResult == 1)
            {
                DWORD dwFlags = 0;
                wResult = pBless->Execute(&dwFlags);
                if (wResult == 1)
                {
                    BYTE bySuccess = (BYTE)(dwFlags & 1);
                    CMsg* pAns = pPC->AllocMsgForPeer(MSG_BLESS_AVATAR);
                    BYTE byOne = 1;
                    pAns->WriteBytes(&byOne, 1);
                    pAns->WriteBytes(&bySuccess, 1);
                    CMsgStream& stream = PCDataStream_Attach(pAns);
                    stream.Write<BYTE>(bySlot);
                    if (bySuccess == 1)
                        pItem->WriteToStream(&stream, 1);
                    stream.Detach(pAns);
                    delete pBless;
                    pPC->SendMsgToPeer(pAns);
                    return;
                }
            }
            delete pBless;
        }
    }
    GObjPC_SendError(pPC, MSG_BLESS_AVATAR, wResult);
}
