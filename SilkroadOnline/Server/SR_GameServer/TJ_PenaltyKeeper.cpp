#include "SR_GameServer/TJ_PenaltyKeeper.h"

#include <string>

#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery.h"              // AQ_BrutalQuery
#include "SR_GameServer/GObjPC.h"

namespace
{

// The fields of the skill reference row the cool times read.
inline DWORD CoolSkill_GetID(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x04);
}
inline BYTE CoolSkill_GetActivity(const CSkillData* pSkill)
{
    return *((const BYTE*)pSkill + 0x65);
}
inline DWORD CoolSkill_GetChainCode(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x68);
}
inline DWORD CoolSkill_GetActionDuration(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x78);
}
inline DWORD CoolSkill_GetReuseDelay(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x7C);
}
inline BYTE CoolSkill_GetCoolTimeGroup(const CSkillData* pSkill)
{
    return *((const BYTE*)pSkill + 0x8F);
}

// The record after its slot was cleared: written back while slots are left, else out of the set.
void CommitRecord(CInstanceTimedJob* pRecord, PC_BLOCK_1F40* pBlock, CInstanceTimedJob** ppRecord)
{
    if (pRecord->GetTimeToKeep())
    {
        std::string strQuery;
        pRecord->BuildUpdate(strQuery, -1);
        AQ_BrutalQuery::Post(strQuery.c_str());
    }
    else
    {
        pBlock->m_setRecord.erase(*ppRecord);
    }
}

} // namespace

// sub_64B7C0
void sCoolTimeInfo::ReleaseItemRecord(PC_BLOCK_1F40* pBlock)
{
    CInstanceTimedJob* pRec = pRecord;
    int nMask = pRec->GetTimeToKeep();
    switch (dwKind)
    {
    case 1:
        nMask ^= 1;
        pRecord->SetData1(0);
        pRecord->SetData2(0);
        pRecord->SetData3(0);
        pRecord->SetData4(0);
        pRecord->SetData5(0);
        break;
    case 2:
        nMask ^= 2;
        pRecord->SetData6(0);
        pRecord->SetData7(0);
        pRecord->SetData8(0);
        pRecord->SetSerial64(0);
        break;
    }
    pRecord->SetTimeToKeep(nMask);
    CommitRecord(pRecord, pBlock, &pRecord);
}

// sub_64B930
void sCoolTimeInfo::ReleaseSkillRecord(PC_BLOCK_1F40* pBlock)
{
    int nMask = pRecord->GetTimeToKeep();
    switch (dwKind)
    {
    case 1:
        nMask ^= 1;
        pRecord->SetData1(0);
        pRecord->SetData2(0);
        break;
    case 2:
        nMask ^= 2;
        pRecord->SetData3(0);
        pRecord->SetData4(0);
        break;
    case 4:
        nMask ^= 4;
        pRecord->SetData5(0);
        pRecord->SetData6(0);
        break;
    case 8:
        nMask ^= 8;
        pRecord->SetData7(0);
        pRecord->SetData8(0);
        break;
    case 0x10:
        nMask ^= 0x10;
        pRecord->SetSerial64(0);
        break;
    }
    pRecord->SetTimeToKeep(nMask);
    CommitRecord(pRecord, pBlock, &pRecord);
    pRecord = NULL;
}

// sub_64C040: the group's slot is set to NULL through operator[] (only the byte that was found).
BOOL PC_BLOCK_1F40::IsCoolTimeOver(int nCoolTimeID, DWORD dwRefObjID)
{
    if (nCoolTimeID)
    {
        sCoolTimeInfo* pInfo = NULL;
        BYTE byGroup;
        int nShift = 0;
        for (;;)
        {
            byGroup = (BYTE)((DWORD)nCoolTimeID >> nShift);
            if (byGroup)
            {
                GroupMap::iterator it = m_mapGroup.find(byGroup);
                if (it != m_mapGroup.end())
                {
                    pInfo = it->second;
                    if (pInfo && pInfo->dwDuration)
                        break;
                }
            }
            nShift += 8;
            if (nShift >= 32)
                return TRUE;
        }
        if (pInfo->dwDuration <= GetTickCount() - pInfo->dwStartTick)
        {
            pInfo->dwDuration = 0;
            if (pInfo->pRecord)
                pInfo->ReleaseItemRecord(this);
            m_mapGroup[byGroup] = NULL;
            return TRUE;
        }
        return FALSE;
    }
    CoolTimeMap::iterator it = m_mapItem.find(dwRefObjID);
    if (it == m_mapItem.end())
        return TRUE;
    sCoolTimeInfo* pInfo = it->second;
    if (!pInfo->dwDuration)
        return TRUE;
    if (pInfo->dwDuration > GetTickCount() - pInfo->dwStartTick)
        return FALSE;
    if (pInfo->pRecord)
        pInfo->ReleaseItemRecord(this);
    pInfo->dwDuration = 0;
    return TRUE;
}

// sub_64C1A0
BOOL PC_BLOCK_1F40::IsSkillReady(const CSkillData* pSkill, int nFlag, BYTE bAnySkill)
{
    if ((!bAnySkill && !m_pOwner->m_SkillBlock.FindUsableSkill(CoolSkill_GetID(pSkill)))
        || !CoolSkill_GetReuseDelay(pSkill))
    {
        return TRUE;
    }
    if (GetTickCount() - m_dwCommonTick < m_dwCommonDelay
        || (nFlag && CoolSkill_GetActivity(pSkill) == 2 && CoolSkill_GetActionDuration(pSkill)
            && !CoolSkill_GetChainCode(pSkill) && GetTickCount() - m_dwChainTick < m_dwChainDelay))
    {
        return FALSE;
    }
    BYTE byGroup = CoolSkill_GetCoolTimeGroup(pSkill);
    if (byGroup)
    {
        GroupMap::iterator it = m_mapGroup.find(byGroup);
        if (it == m_mapGroup.end())
            return TRUE;
        sCoolTimeInfo* pInfo = it->second;
        if (!pInfo || !pInfo->dwDuration)
            return TRUE;
        if (pInfo->dwDuration <= GetTickCount() - pInfo->dwStartTick)
        {
            pInfo->dwDuration = 0;
            if (pInfo->pRecord)
                pInfo->ReleaseSkillRecord(this);
            m_mapGroup[byGroup] = NULL;
            return TRUE;
        }
        return FALSE;
    }
    CoolTimeMap::iterator it = m_mapSkill.find(CoolSkill_GetID(pSkill));
    if (it == m_mapSkill.end())
        return TRUE;
    sCoolTimeInfo* pInfo = it->second;
    if (!pInfo->dwDuration)
        return TRUE;
    if (pInfo->dwDuration > GetTickCount() - pInfo->dwStartTick)
        return FALSE;
    if (pInfo->pRecord)
        pInfo->ReleaseSkillRecord(this);
    pInfo->dwDuration = 0;
    return TRUE;
}

// sub_64B140
PC_BLOCK_1F40::PC_BLOCK_1F40()
    : m_pOwner(NULL)
{
    m_dwCommonTick = 0;
    m_dwCommonDelay = 0;
    m_dwChainTick = 0;
    m_dwChainDelay = 0;
}

// sub_64B2C0: the members in reverse order (nothing in the body).
PC_BLOCK_1F40::~PC_BLOCK_1F40()
{
}

// sub_64B340
void PC_BLOCK_1F40::Clear()
{
    m_pOwner = NULL;
    m_dwCommonTick = 0;
    m_dwCommonDelay = 0;
    m_dwChainTick = 0;
    m_dwChainDelay = 0;
    for (CoolTimeMap::iterator it = m_mapItem.begin(); it != m_mapItem.end(); ++it)
        g_CoolTimeInfoPool.Free(it->second);
    for (CoolTimeMap::iterator it = m_mapSkill.begin(); it != m_mapSkill.end(); ++it)
        g_CoolTimeInfoPool.Free(it->second);
    m_setRecord.clear();
    m_mapItem.clear();
    m_mapSkill.clear();
    m_mapGroup.clear();
}

namespace
{

// The entries of one cool time map in OnEnterWorld's packet.
void WriteCoolTimes(CMsg* pMsg, PC_BLOCK_1F40::CoolTimeMap& map)
{
    BYTE byCount = (BYTE)map.size();
    pMsg->WriteBytes(&byCount, 1);
    if (!byCount)
        return;
    for (PC_BLOCK_1F40::CoolTimeMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        sCoolTimeInfo* pInfo = it->second;
        if (pInfo->pRecord)
        {
            DWORD dwKey = it->first;
            pMsg->WriteBytes(&dwKey, 4);
            pMsg->WriteBytes(&pInfo->dwDuration, 4);
        }
    }
}

} // namespace

// sub_64BAE0
void PC_BLOCK_1F40::OnEnterWorld()
{
    CMsg* pMsg = m_pOwner->AllocMsgForPeer(0x3077);
    // BUG(GS-2050): the count includes the entries that are skipped below.
    WriteCoolTimes(pMsg, m_mapItem);
    WriteCoolTimes(pMsg, m_mapSkill);
    m_pOwner->SendMsgToPeer(pMsg);
}

// sub_64CC40
PC_BLOCK_1F40* PC_BLOCK_1F40::ResetDelays()
{
    m_dwCommonTick = 0;
    m_dwCommonDelay = 0;
    m_dwChainTick = 0;
    m_dwChainDelay = 0;
    return this;
}
