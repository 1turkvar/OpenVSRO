#include "SR_GameServer/TJ_CompositeItemKeeperForPet.h"

#include <string.h>

#include <list>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AQBase.h"
#include "SR_GameServer/AsyncQuery_TimedJob.h"
#include "SR_GameServer/InstanceCOS.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GStorageOP.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/InventoryOp.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/StorageUpdate.h"

BS_IMPLEMENT_RUNTIME_CLASS(CGObjCOS_Pet, NULL, NULL, &CGObjCOS::classCGObjCOS)

namespace
{

// The pick-up answer 0xB0C5 (result 2, command 8): the error, the pet and the item.
void SendPickError(CGObjChar* pTo, WORD wError, DWORD dwPetID, DWORD dwItemID)
{
    CMsg* pMsg = pTo->AllocMsgForPeer(0xB0C5);
    BYTE byResult = 2;
    BYTE byCommand = 8;
    *pMsg << byResult;
    *pMsg << byCommand;
    *pMsg << wError;
    *pMsg << dwPetID;
    *pMsg << dwItemID;
    pTo->SendMsgToPeer(pMsg);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// CGObjCOS_Pet

CGObjCOS_Pet::CGObjCOS_Pet()
{
}

CGObjCOS_Pet::~CGObjCOS_Pet()
{
}

void CGObjCOS_Pet::Reset()
{
    CGObjCOS::Reset();
    m_pLevelData = NULL;
}

DWORD CGObjCOS_Pet::GetJID()
{
    if (!m_pOwner)
        BSAssertFail();
    return m_pOwner->GetJID();
}

const char* CGObjCOS_Pet::GetCharName()
{
    return ((CInstanceCOS*)m_pRecord)->CharName.c_str();
}

void CGObjCOS_Pet::Release()
{
    CGObjCOS::Release();
    m_TimedJobMgr.Clear();
}

int CGObjCOS_Pet::OnTownGuardCreated()
{
    return CGObjCOS::OnTownGuardCreated() != 0;
}

void CGObjCOS_Pet::OnTick1s()
{
    m_TimedJobMgr.Update(1.0f);
}

int CGObjCOS_Pet::vf374()
{
    return (int)&m_TimedJobMgr;
}

void CGObjCOS_Pet::BackupDB(int nArg1, int nArg2, DWORD dwGameID)
{
    CGObjCOS::BackupDB(nArg1, nArg2, dwGameID);
    if (nArg2 & 0x100)
        m_TimedJobMgr.CollectUpdateQueries((TimedJobQueryList*)nArg1);
}

// dwArg1: the finished job (AQ_Base*), dwArg2: it succeeded.
void CGObjCOS_Pet::OnAsyncQueryResult(DWORD dwArg1, DWORD dwArg2)
{
    AQ_Base* pJob = (AQ_Base*)dwArg1;
    int nType = pJob->m_nType;
    if (dwArg2)
    {
        if (nType == AQ_TYPE_TIMED_JOB)
        {
            AQ_TimedJob* pTimedJobAQ = (AQ_TimedJob*)pJob;
            m_TimedJobMgr.OnJobInserted((DWORD)pTimedJobAQ->m_nResult,
                                        pTimedJobAQ->m_pTimedJob);
        }
        pJob->OnUnpost();
        return;
    }
    LogPrintf(0x1000000, "AQ Failed! Log out!! [AQType: %d]", nType);
    GObjPC_Disconnect((CGObjPC*)m_pOwner, 4);
}

BOOL CGObjCOS_Pet::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                              DWORD dwArg4, DWORD dwArg5)
{
    if (!CGObjCOS::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5))
        return FALSE;
    CharData* pData = (CharData*)dwArg5;
    if (!pData || !pData->m_dw4C)
    {
        BSAssertFail();
        return FALSE;
    }
    if (!(((CInstanceCOS*)m_pRecord)->State & 1))
        SetLifeState(2, 0xFF, 0.0f);
    return TRUE;
}

void CGObjCOS_Pet::WriteToStream(CByteStream* pStream, int nMode)
{
    CInstanceCOS* pRecord = (CInstanceCOS*)m_pRecord;
    if (nMode == 1)
    {
        pStream->Write<DWORD>(m_dwGameID);
        m_pRecord->Write(pStream, 1);
        pStream->WriteString(pRecord->CharName.c_str());
        GStorage_WriteToStream(&m_Inventory, pStream, 1);
    }
    else
    {
        CGObjNPC::WriteToStream(pStream, nMode);
        // The name of the pet is only shown while the owner is a thief.
        std::string strName("");
        if (m_pOwner && m_pOwner->GetJobState() == 4)
            strName.assign(pRecord->CharName, 0, std::string::npos);
        pStream->WriteString(strName.c_str());

        std::string strOwner("Unknown");
        if (IsGoldPet() == 1)
        {
            BYTE byJobState = 4;
            BYTE byMurderState = 0;
            if (m_pOwner)
            {
                const char* pszOwner = GetOwnerName();
                strOwner.assign(pszOwner, strlen(pszOwner));
                byJobState = m_pOwner->GetJobState();
                byMurderState = m_pOwner->m_pLifeState[0x0C];
            }
            pStream->WriteString(strOwner.c_str());
            pStream->Write<BYTE>(byJobState).Write<BYTE>(byMurderState);
        }
        else if (IsSilkPet() == 1)
        {
            BYTE byJobState = 4;
            if (m_pOwner)
            {
                strOwner = GetOwnerName();
                byJobState = m_pOwner->GetJobState();
            }
            pStream->WriteString(strOwner.c_str()).Write<BYTE>(byJobState);
        }
    }
    pStream->Write<DWORD>(m_pOwner ? m_pOwner->m_dwGameID : 0);
}

WORD CGObjCOS_Pet::CheckPickItem(DWORD dwArg1)
{
    if (!m_pOwner)
        return 2;
    CGObj* pItem = NULL;
    WORD wResult = 3;
    GObjChar_CanPickItem(dwArg1, this, &wResult, 2000.0f, &pItem);
    if (wResult == 1 || wResult == 4)
        return pItem->IsSpecialty() != 1 ? 1 : 0x18B1;
    return wResult;
}

WORD CGObjCOS_Pet::SelectPickReceiver(CGItem* pItem, STORAGE_UPDATE* pUpdate)
{
    if (!pItem)
    {
        BSAssertFail();
        return 3;
    }
    if (pItem->IsSpecialty() == 1)
    {
        if (pItem->IsSpecialty())
            BSAssertFail();
        return 3;
    }

    BOOL bToOwner = FALSE;
    if (pItem->IsGold() == 1)
    {
        bToOwner = TRUE;
    }
    else
    {
        WORD wTypeID;
        if (InstanceItem_IsTypeID(*pItem->GetTID(&wTypeID), 3, 9) == 1
            && CompareStringA(0x400, 0, pItem->GetCodeName(), 0x13, "ITEM_QNO_RM_ARCHEMY",
                              0x13) != CSTR_EQUAL)
        {
            bToOwner = TRUE;
        }
        else if (!pItem->CanTrade() || !pItem->CanDrop())
        {
            bToOwner = TRUE;
        }
    }
    if (bToOwner)
    {
        pUpdate->m_byOperation = 0x1C;
        pUpdate->m_pPC2 = (CGObjPC*)m_pOwner;
        pUpdate->m_dw30 = m_pOwner->m_dwGameID;
        pUpdate->m_dwOwnerID = m_dwGameID;
        return 1;
    }

    // A party that shares the items: the members in turn, the first one alive in the world of
    // the owner and in range gets the item.
    BYTE* pParty = GObjPC_GetParty(m_pOwner);
    if (!pParty || !(pParty[0x10] & 2))
        return 1;
    CGObjChar* pReceiver = NULL;
    if (*(int*)(pParty + 0x1C) <= 0)
        return 1;
    for (int nIndex = 0; nIndex < *(int*)(pParty + 0x1C); ++nIndex)
    {
        DWORD dwJID = Party_RotateMembers(pParty);
        if (!dwJID)
            break;
        pReceiver = (CGObjChar*)Game_FindPCByJID(dwJID);
        if (!pReceiver)
            continue;
        // BUG(GS-631): a member that is not alive or in another world stays the candidate.
        if (pReceiver->GetLifeState() != 1)
            continue;
        GOBJ_POSITION ownerWorld;
        GOBJ_POSITION receiverWorld;
        const GOBJ_POSITION* pOwnerWorld = m_pOwner->GetWorldID(&ownerWorld);
        if (*(const DWORD*)pReceiver->GetWorldID(&receiverWorld) != *(const DWORD*)pOwnerWorld)
            continue;

        const GOBJ_PLACE& receiverPlace = GObj_Place(pReceiver);
        const GOBJ_PLACE& petPlace = GObj_Place(this);
        float afTo[3];
        float afFrom[3];
        afTo[0] = receiverPlace.x;
        afTo[1] = receiverPlace.y;
        afTo[2] = receiverPlace.z;
        afFrom[0] = petPlace.x;
        afFrom[1] = petPlace.y;
        afFrom[2] = petPlace.z;
        WORD wReceiverRegion;
        WORD wPetRegion;
        const WORD* pReceiverRegion = pReceiver->GetRegionID(&wReceiverRegion);
        const WORD* pPetRegion = GetRegionID(&wPetRegion);
        float afOffset[3];
        Region_GetOffset(afOffset, afTo, afFrom, pPetRegion, pReceiverRegion);
        if (Vec3_Length(afOffset) <= 1000.0)
            break;
        pReceiver = NULL;
    }

    if (pReceiver && pReceiver != m_pOwner)
    {
        if (pReceiver->IsPC() != 1)
            BSAssertFail();
        pUpdate->m_dwOwnerID = m_dwGameID;
        pUpdate->m_pPC = (CGObjPC*)pReceiver;
        pUpdate->m_byOperation = 0x1C;
        pUpdate->m_pPC2 = (CGObjPC*)pReceiver;
        pUpdate->m_dw30 = pReceiver->m_dwGameID;
        if (GStorage_FindFirstEmptySlot(&pReceiver->m_Inventory, 13) == 0xFF)
        {
            CGObjCOS* pPet = GObjPC_FindPickupPet((BYTE*)pReceiver + 0x1CE8);
            if (!pPet)
                return 0x1807;
            pUpdate->m_pPC = (CGObjPC*)pPet->m_pOwner;
            pUpdate->m_byOperation = 0x11;
            pUpdate->m_pPC2 = (CGObjPC*)pPet;
            pUpdate->m_dw30 = pPet->m_dwGameID;
        }
    }
    return 1;
}

// dwArg1: the storage request (CMsg*).
void CGObjCOS_Pet::StorageOperation(DWORD dwArg1)
{
    CMsg* pMsg = (CMsg*)dwArg1;
    STORAGE_UPDATE update;
    Msg_ReadStorageUpdate(pMsg, &update);
    CGObjChar* pOwner = m_pOwner;
    update.m_pPC = (CGObjPC*)pOwner;
    update.m_pPC2 = (CGObjPC*)this;
    update.m_dw30 = m_dwGameID;
    update.m_dwOwnerID = m_dwGameID;
    if (update.m_byOperation != 0x11)
        return;

    CGItem* pItem = (CGItem*)Game_FindObjectByID(update.m_dw0C);
    WORD wResult;
    if (!pOwner || !pItem)
    {
        wResult = 2;
    }
    else if (pItem->m_pOwner)
    {
        wResult = 3;
    }
    else if (!pOwner->IsPC())
    {
        wResult = 2;
    }
    else
    {
        GOBJ_PLACE itemPlace = GObj_Place(pItem);
        update.m_adwParam[1] = pItem->GetRefObjID();
        WORD wTypeID;
        update.m_adwParam[2] = *pItem->GetTID(&wTypeID);
        update.m_adwParam[3] = *(DWORD*)((BYTE*)pItem->m_pRecord + 0x38);
        BOOL bGold = pItem->IsGold();
        if (pItem->GetID64())
        {
            BSAssertFail();
            const char* pszCreater = GItem_GetCreaterName(pItem);
            int nStock = pItem->GetStockCount();
            LogPrintf(0x2000000, "ItemName: %s, stock_count: %d, CreaterName: %s",
                      pItem->GetCodeName(), nStock, pszCreater);
            pItem->SetID64(0);
        }

        wResult = SelectPickReceiver(pItem, &update);
        if (wResult == 1)
        {
            CGObjChar* pPC = (CGObjChar*)update.m_pPC;
            if (pPC->IsChar() != 1 || pPC->IsPC() != 1)
                BSAssertFail();
            if (((CGObjChar*)update.m_pPC)->m_pLifeState[4] == 1)
            {
                wResult = 0x189C;
            }
            else
            {
                wResult = InventoryOp_PickItem(pItem, update.m_pPC2, &update);
                if (wResult == 1)
                {
                    if (!bGold && GObjPC_GetParty(m_pOwner))
                        Party_NotifyPickedItem(&update, GObjPC_GetParty(m_pOwner));

                    // The pet turns to the item: the angle from the picker to the item.
                    CGObjChar* pPicker = (CGObjChar*)update.m_pPC2;
                    const GOBJ_PLACE& pickerPlace = GObj_Place(pPicker);
                    float afFrom[3];
                    afFrom[0] = pickerPlace.x;
                    afFrom[1] = pickerPlace.y;
                    afFrom[2] = pickerPlace.z;
                    WORD wPickerRegion;
                    const WORD* pPickerRegion = pPicker->GetRegionID(&wPickerRegion);
                    float afOffset[3];
                    Region_GetOffset(afOffset, &itemPlace.x, afFrom, pPickerRegion,
                                     &itemPlace.wRegionID);
                    float fAngle = (float)(GameMath_Atan2(afOffset[2], afOffset[0])
                                           * 57.29578018188477);
                    BYTE byAngle = (BYTE)(int)(fAngle / 360.0 * 255.0);
                    CMsg* pTurn = GameMsg_Alloc(0x3036);
                    *pTurn << m_dwGameID;
                    *pTurn << byAngle;
                    GObj_SendToRegion(this, pTurn);

                    wResult = StorageUpdate_Post(&update);
                    if (wResult == 1)
                        return;
                }
            }
        }
    }

    CGObjChar* pTarget = (CGObjChar*)update.m_pPC2;
    if (!pTarget)
    {
        BSAssertFail();
        return;
    }
    if (pTarget->IsCOS() == 1)
    {
        if (update.m_byOperation != 0x1C && wResult == 0x1807)
            wResult = 0x18B4;
        if (pTarget != this)
        {
            CGObjChar* pTargetOwner = ((CGObjCOS*)pTarget)->m_pOwner;
            if (pTargetOwner)
                SendPickError(pTargetOwner, wResult, pTarget->m_dwGameID, update.m_dw0C);
            SendPickError(m_pOwner, 0x189C, m_dwGameID, update.m_dw0C);
        }
        else
        {
            CMsg* pAnswer = m_pOwner->AllocMsgForPeer(0xB0C5);
            BYTE byResult = 2;
            BYTE byCommand = 8;
            *pAnswer << byResult;
            *pAnswer << byCommand;
            *pAnswer << wResult;
            *pAnswer << pTarget->m_dwGameID;
            *pAnswer << update.m_dw0C;
            ((CGObjCOS*)pTarget)->m_pOwner->SendMsgToPeer(pAnswer);
        }
    }
    else if (pTarget->IsPC() == 1)
    {
        // The error of the pick is not passed on to a player.
        WORD wError = 0x189C;
        if (pTarget == m_pOwner && wResult == 0x1807)
        {
            BYTE* pParty = GObjPC_GetParty(pTarget);
            if (!pParty || !(pParty[0x10] & 2))
                wError = 0x18B5;
        }
        SendPickError(m_pOwner, wError, m_dwGameID, update.m_dw0C);
    }
}

void CGObjCOS_Pet::UseItem(CMsg* pMsg)
{
    int nCount = 0;
    WORD wTypeID = 0;
    DWORD dwJobArg = 0;
    BYTE bySlot;
    *pMsg >> bySlot;
    *pMsg >> wTypeID;

    WORD wResult = 1;
    BOOL bUsed = FALSE;
    WORD wItemTID;
    DWORD dwRefObjID = 0;
    DWORD dwItemTypeID = 0;
    if ((BYTE)(bySlot - 13) > 0x62)
    {
        wResult = 0x1806;
    }
    else
    {
        CGItem* pItem = m_pOwner->GetInventoryItem(bySlot);
        if (!pItem)
        {
            wResult = 0x1809;
        }
        else if (!pItem->IsPotion())
        {
            pMsg->SkipRemaining();
            wResult = 2;
        }
        else if (GetLifeState() != 1)
        {
            pMsg->SkipRemaining();
            wResult = 0x1889;
        }
        else if (!pItem->CanUse())
        {
            wResult = 0x183E;
        }
        else if (*pItem->GetTID(&wItemTID) != wTypeID)
        {
            wResult = 3;
        }
        else if (!GItem_HasID64(pItem))
        {
            wResult = 3;
        }
        else if (pItem->IsExpendables() == 1 && pItem->GetStockCount() <= 0)
        {
            BSAssertFail();
            pItem->SetStockCount(1);
            wResult = 0x1814;
        }
        else if (GItem_CheckReqLevel(pItem, this, &wResult))
        {
            dwRefObjID = pItem->GetRefObjID();
            WORD wTID;
            dwItemTypeID = *pItem->GetTID(&wTID);
            pItem->SetItemLock(1);
            wResult = pItem->DoJob(&nCount, pMsg, (DWORD)&dwJobArg);
            pItem->SetItemLock(0);
            if (nCount)
            {
                if (wResult == 1)
                    pItem->SetStockCount(nCount);
            }
            else if (!m_pOwner->DelItem_EXT(0, bySlot, (DWORD)-1, (DWORD)&wResult, 2, 0))
            {
                wResult = 0x1811;
            }
            bUsed = (wResult == 1);
        }
        // A failed requirement check answers with the error it set (1 when it set none).
    }

    if (bUsed)
    {
        CMsg* pAnswer = m_pOwner->AllocMsgForPeer(0xB0C5);
        BYTE byResult = 1;
        BYTE byCommand = 0x0A;
        WORD wSentTypeID = (WORD)dwItemTypeID;
        *pAnswer << byResult;
        *pAnswer << byCommand;
        *pAnswer << bySlot;
        *pAnswer << wSentTypeID;
        m_pOwner->SendMsgToPeer(pAnswer);
        CMsg* pUse = GameMsg_Alloc(0x305C);
        *pUse << m_dwGameID;
        *pUse << dwRefObjID;
        GObj_SendToRegion(this, pUse);
        return;
    }

    pMsg->SkipRemaining();
    CMsg* pAnswer = m_pOwner->AllocMsgForPeer(0xB04C);
    BYTE byCommand = 0x0A;
    BYTE byResult = 2;
    *pAnswer << byCommand;
    *pAnswer << byResult;
    *pAnswer << wResult;
    m_pOwner->SendMsgToPeer(pAnswer);
    if (wResult == 0x1814 || wResult == 0x1811)
    {
        LogPrintf(0x1000000, "COS::UseItem error occurred!! [error_code: %d]", wResult);
        GObjPC_Disconnect((CGObjPC*)m_pOwner, 4);
    }
}

// ---------------------------------------------------------------------------------------------

WORD GObjCOS_GetHGP(CGObj* pObj)
{
    return (WORD)((CInstanceCOS*)pObj->m_pRecord)->HGP;
}

DWORD Party_RotateMembers(BYTE* pParty)
{
    std::list<DWORD*>& listMember = *(std::list<DWORD*>*)(pParty + 0x20);
    if (listMember.empty())
        return 0;
    DWORD* pMember = listMember.front();
    listMember.erase(listMember.begin());
    listMember.push_back(pMember);
    return pMember[1];
}
