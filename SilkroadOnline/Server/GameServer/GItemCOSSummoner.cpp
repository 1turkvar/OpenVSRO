#include "GameServer/GItemCOSSummoner.h"

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameItem.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GStorageOP.h"

// The game server's copy of Util_StrCmpNoCase (SR_ShardManager 0x41c0b0, ShardData.cpp): 0 when
// the strings are equal ignoring case.
int Util_StrCmpNoCase(const char* psz1, const char* psz2);

CChunkAllocatorST<CGItemCOSSummoner> CGItemCOSSummoner::s_Pool(NULL, 0, 500,
                                                               "CGItemCOSSummoner");

namespace
{

// off_AE8110: the "no code name" marker of the reference columns.
const char s_szNoCodeName[] = "xxx";

// The ability pet (silk pet) of the reference TypeID: COS 1-2-3-4 (sub_44B3E0).
inline BOOL TypeID_IsSilkPet(WORD wTypeID)
{
    return RefTypeID_Is(wTypeID, 1, 1, 2, 3, 4);
}

// The time of the rent end of the COS record minus now (the CTimeSpan of the inlined
// CDateTime ctor sub_6C1E30 and sub_975530).
LONG COS_GetRemainingRentSeconds(const CInstanceCOS* pCOS, int nSecond)
{
    CDateTime now = CDateTime::GetCurrent();
    const TIMESTAMP_STRUCT& end = pCOS->RentEndTime;
    CDateTime timeEnd(end.year, end.month, end.day, end.hour, end.minute, nSecond);
    return (timeEnd - now).m_lSpan;
}

} // namespace

// CGItemCOSSummoner::vf294 (0x492D40): CGItem's part, then for modes 1 and 4 the COS: 1 without
// one, otherwise the state byte (slot 328), the reference ID, the name (and for a silk pet the
// remaining rent seconds) and the timed jobs of the COS.
void CGItemCOSSummoner::WriteToStream(CByteStream* pStream, int nMode)
{
    CGItem::WriteToStream(pStream, nMode);
    if (nMode != 1 && nMode != 4)
        return;

    CInstanceCOS* pCOS = (CInstanceCOS*)m_CharData.m_pRecord;
    if (!pCOS)
    {
        pStream->Write<BYTE>(1);
        return;
    }

    BYTE byState = GetSummonState(pCOS->State);
    if (!pCOS->m_pRefObj)
        BSAssertFail();
    int nRefID = pCOS->m_pRefObj->ID;
    pStream->Write<BYTE>(byState).Write<DWORD>(nRefID);

    WORD wTypeID = pCOS->m_pRefObj->TypeID;
    if (InstanceRecord_IsCOSTypeID4_3(wTypeID) == TRUE)
    {
        // The name is written inline (lstrlenA, WORD length, the characters).
        pStream->WriteString(pCOS->CharName.c_str());
    }
    else if (TypeID_IsSilkPet(wTypeID) == TRUE)
    {
        pStream->WriteString(pCOS->CharName.c_str());
        // BUG(GS-430): the rent end is built with 0 seconds (the other COS checks pass them).
        LONG lSeconds = COS_GetRemainingRentSeconds(pCOS, 0);
        if (lSeconds < 0)
            lSeconds = 0;
        else if (lSeconds >= 0x7FFFFFFF)
            lSeconds = 0x7FFFFFFF;
        pStream->Write<DWORD>(lSeconds);
    }

    // The timed jobs of the COS: category, job ID, remaining seconds; category 5 adds Data1 and
    // Data2 (the original calls GetData2 first).
    CDBRecordList& listJob = m_CharData.m_list40;
    pStream->Write<BYTE>((BYTE)listJob.size());
    for (CDBRecordList::iterator it = listJob.begin(); it != listJob.end(); ++it)
    {
        ITimedJobCommonData* pJob = (ITimedJobCommonData*)*it;
        CDateTime now = CDateTime::GetCurrent();
        CDateTime timeEnd;
        timeEnd.m_time = pJob->GetTimeToKeep();
        CTimeSpan span = timeEnd - now;
        pStream->Write<BYTE>(pJob->GetCategory());
        pStream->Write<DWORD>(pJob->GetJobID());
        pStream->Write<DWORD>(span.m_lSpan);
        if (pJob->GetCategory() == 5)
        {
            BYTE byData2 = (BYTE)pJob->GetData2();
            int nData1 = pJob->GetData1();
            pStream->Write<DWORD>(nData1).Write<BYTE>(byData2);
        }
    }
}

// sub_493650: an empty item takes the item, timed job, binding option and rent lists and the
// slot vector of pData (list / vector assignment), then pData is cleared (slot 1). The record and
// the avatar parts stay.
void CGItemCOSSummoner::TakeCharData(CharData* pData)
{
    if (m_CharData.m_listItem.size() || m_CharData.m_vec08.size())
        BSAssertFail();
    m_CharData.m_listItem = pData->m_listItem;
    m_CharData.m_vec08 = pData->m_vec08;
    m_CharData.m_list40 = pData->m_list40;
    m_CharData.m_listBindingOption = pData->m_listBindingOption;
    m_CharData.m_listRentItemInfo = pData->m_listRentItemInfo;
    pData->Clear();
}

// CGItemCOSSummoner::vf304 (0x493790): the character data of the item's COS (item Data = COS ID)
// out of the loaded vector (asserted when it is missing); the entry is cleared. A dead COS
// (state bits 1 and 2) of a transport, or a silk pet with rent time left, stays as it is;
// otherwise bit 2 is cleared and the items of the COS go back to their table (slot 4).
void CGItemCOSSummoner::vf304(std::vector<CharData>* pvecData)
{
    if (!m_pRecord || !m_pOwner || !GObj_Cast(m_pOwner)->IsPC())
        return;
    int nCOSID = GetRecord()->Data;
    if (!nCOSID)
        return;

    size_t nCount = pvecData->size();
    size_t i = 0;
    for (; i < nCount; ++i)
    {
        CharData& data = pvecData->at(i);
        if (data.m_pRecord && nCOSID == ((CInstanceCOS*)data.m_pRecord)->ID)
            break;
    }
    if (i >= nCount)
    {
        BSAssertFail();
        return;
    }

    CharData& data = (*pvecData)[i];
    m_CharData = data;
    data.Clear();
    m_CharData.m_dw50 = m_dwGameID;

    CInstanceCOS* pCOS = (CInstanceCOS*)m_CharData.m_pRecord;
    if (!(pCOS->State & 1) || !(pCOS->State & 2))
        return;

    WORD wTypeID = InstanceObj_GetTypeID(pCOS);
    if (InstanceRecord_IsCOSTypeID4_3(wTypeID) == TRUE ||
        (TypeID_IsSilkPet(wTypeID) == TRUE &&
         COS_GetRemainingRentSeconds(pCOS, pCOS->RentEndTime.second) > 0))
    {
        // NoOp_4 (an empty function) is called with the owner and the data.
        return;
    }

    if (pCOS->State & 2)
        pCOS->SetColumn(&InstanceCOSData::State, (BYTE)(pCOS->State ^ 2));
    if (m_CharData.m_listItem.size())
    {
        CDBObjectList_DetachAndClear(&m_CharData.m_listItem, GetSingleton_CShardDB()->GetTable(4));
        m_CharData.m_vec08.clear();
    }
}

// CGItemCOSSummoner::vf305 (0x4939F0): CharData slot 2 (Release).
void CGItemCOSSummoner::vf305()
{
    m_CharData.Release();
}

// CGItemCOSSummoner::vf306 (0x493070): the use of the item by its owner (a player): *pdwResult
// becomes 1; 2 without a player owner, otherwise the result of slot 307 (0x183E when TypeID3 is
// not 1, asserted).
WORD CGItemCOSSummoner::vf306(DWORD* pdwResult, DWORD nArg2, DWORD nArg3)
{
    if (*pdwResult != 1)
        *pdwResult = 1;
    if (!m_pOwner || !GObj_Cast(m_pOwner)->IsPC())
        return 2;
    WORD wResult = 0x183E;
    WORD wTypeID;
    if (((*GetTID(&wTypeID) >> 7) & 0xF) == 1)
        vf307(nArg2, &wResult, nArg3);
    else
        BSAssertFail();
    return wResult;
}

// CGItemCOSSummoner::vf307 (0x493100): the checks of the summon and the summon by the owner.
// Without an engaged COS (item Data 0) a new COS of the code name in the first parameter of the
// reference item is summoned (slot 329), otherwise the COS of the character data (slot 330).
void CGItemCOSSummoner::vf307(DWORD nArg1, WORD* pwResult, DWORD nArg3)
{
    CGObjPC* pPC = (CGObjPC*)m_pOwner;
    CGObj* pOwner = GObj_Cast(pPC);
    if (pOwner->QB_IsBlocked(0x10000))
    {
        *pwResult = 0x185F;
        return;
    }
    if (pOwner->GetTeleportState() == 1)
    {
        *pwResult = 0x1869;
        return;
    }
    if (pOwner->GetMotionState() == 4)
    {
        *pwResult = 5;
        return;
    }
    if (pOwner->m_pLifeState[0x0D])
    {
        *pwResult = 0x1878;
        return;
    }
    if (pOwner->GetMotionState() == 0x11 || pOwner->GetMotionState() == 0x0F)
    {
        *pwResult = 5;
        return;
    }
    if (GObjPC_Slot360(pPC) || GObjPC_GetC0C(pPC))
    {
        *pwResult = 5;
        return;
    }
    WORD wTypeID;
    if ((unsigned int)((*GetTID(&wTypeID) >> 11) - 1) > 1)
    {
        BSAssertFail();
        *pwResult = 2;
        return;
    }
    if (pOwner->m_pLifeState[0x13])
    {
        if (((*GetTID(&wTypeID) >> 11) & 0x1F) == 1)
            *pwResult = 0x18AD;
        return;
    }

    BYTE byLevel = GObj_Cast(m_pOwner)->GetLevel();
    if (byLevel < 5)
    {
        *pwResult = 0x186C;
        return;
    }

    CInstanceItem* pRecord = GetRecord();
    if (pRecord->Data == 0)
    {
        const std::string& strCode = ((const RefObjItem*)pRecord->m_pRefObj)->Params[0].Desc;
        if (strCode.size() == 0)
        {
            BSAssertFail();
            *pwResult = 5;
            return;
        }
        if (Util_StrCmpNoCase(strCode.c_str(), s_szNoCodeName) == 0)
        {
            *pwResult = 5;
            return;
        }
        const RefObjChar* pRefCOS = (const RefObjChar*)GameReferenceData_FindObjByCodeName(
            GetSingleton_CGameReferenceData(), strCode);
        if (!pRefCOS)
        {
            BSAssertFail();
            *pwResult = 5;
            return;
        }
        if (byLevel < pRefCOS->Lvl)
        {
            *pwResult = 0x18A5;
            return;
        }
        *pwResult = GObjPC_CanSummonCOS(pPC, pRefCOS);
        if (*pwResult != 1)
            return;
        if (GObjPC_SummonNewCOS((CGObjPC*)m_pOwner, pRefCOS, this, pwResult))
            *pwResult = 1;
        return;
    }

    CInstanceCOS* pCOS = (CInstanceCOS*)m_CharData.m_pRecord;
    if (!pCOS)
    {
        *pwResult = 5;
        return;
    }
    const RefObjCommon* pRefCOS = pCOS->m_pRefObj;
    if (!(pCOS->State & 1))
    {
        *pwResult = 0x18A4;
        return;
    }
    if (byLevel < pCOS->Lvl)
    {
        *pwResult = 0x18A5;
        return;
    }
    // A rented COS (TypeID4 2) needs rent time left.
    if ((*GetTID(&wTypeID) & 0xF800) == 0x1000 && m_CharData.m_pRecord)
    {
        if (COS_GetRemainingRentSeconds(pCOS, pCOS->RentEndTime.second) <= 0)
        {
            *pwResult = 0x18A4;
            return;
        }
    }
    *pwResult = GObjPC_CanSummonCOS(pPC, pRefCOS);
    if (*pwResult != 1)
        return;
    GObjPC_SummonCOS((CGObjPC*)m_pOwner, &m_CharData, this, pwResult);
    *pwResult = 1;
}

// CGItemCOSSummoner::vf325 (0x493960): the state byte of the COS (slot 328) as the item update
// 0x40 of the item's inventory slot to the owner.
int CGItemCOSSummoner::SendStateToOwner()
{
    if (!m_pOwner)
        BSAssertFail();
    if (GObj_Cast(m_pOwner)->IsPC() != TRUE)
        BSAssertFail();
    CInstanceCOS* pCOS = (CInstanceCOS*)m_CharData.m_pRecord;
    CGObjPC* pPC = (CGObjPC*)m_pOwner;
    if (!pCOS)
        BSAssertFail();
    CPCInventory* pInventory = (CPCInventory*)((BYTE*)pPC + 0x1C10);
    BYTE bySlot = GStorage_FindItemSlotFrom((CGStorage*)pInventory, this, 13);
    if (bySlot == 0xFF)
        BSAssertFail();
    BYTE byState = GetSummonState(pCOS->State);
    return GObjPC_SendItemChange(pInventory, m_pOwner, bySlot, 0x40, byState, 0);
}

// CGItemCOSSummoner::vf326 (0x493440): the item record keeps the ID of the COS (Data); for a silk
// pet the remaining rent seconds go to the owner (item update 0x80).
void CGItemCOSSummoner::SetEngagedCOS(CInstanceCOS* pCOS)
{
    if (GObj_Cast(m_pOwner)->IsPC() != TRUE)
        BSAssertFail();
    GetRecord()->SetColumn(&InstanceItemData::Data, pCOS->ID);
    if (!pCOS->m_pRefObj)
        BSAssertFail();
    if (TypeID_IsSilkPet(pCOS->m_pRefObj->TypeID))
    {
        CDateTime now = CDateTime::GetCurrent();
        const TIMESTAMP_STRUCT& end = pCOS->RentEndTime;
        CDateTime timeEnd(end.year, end.month, end.day, end.hour, end.minute, end.second);
        CTimeSpan span = timeEnd - now;
        CGObjPC* pPC = (CGObjPC*)m_pOwner;
        CPCInventory* pInventory = (CPCInventory*)((BYTE*)pPC + 0x1C10);
        BYTE bySlot = GStorage_FindItemSlotFrom((CGStorage*)pInventory, this, 13);
        if (bySlot == 0xFF)
            BSAssertFail();
        GObjPC_SendItemChange(pInventory, m_pOwner, bySlot, 0x80, 0, span.m_lSpan);
    }
    m_CharData.m_pRecord = pCOS;
}

// CGItemCOSSummoner::vf327 (0x493590): as slot 326 without the owner update; a silk pet is
// refused (logged, the item keeps its COS).
void CGItemCOSSummoner::SetEngagedCOSforOpenMarket(CInstanceCOS* pCOS)
{
    if (!pCOS->m_pRefObj)
        BSAssertFail();
    if (TypeID_IsSilkPet(pCOS->m_pRefObj->TypeID))
    {
        LogPrintf(0x2000001, "##%s %d## Can not handle silk pet in OpenMarket",
                  "CGItemCOSSummoner::SetEngagedCOSforOpenMarket", 433);
        return;
    }
    GetRecord()->SetColumn(&InstanceItemData::Data, pCOS->ID);
    m_CharData.m_pRecord = pCOS;
}
