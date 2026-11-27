#include "SR_GameServer/TrijobMgr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/DateTimeUtil.h"        // GM_GetLocalTimestamp
#include "SR_GameServer/Formulae.h"            // CFormulae::GetLevelValue
#include "SR_GameServer/Game.h"                // CGame::FindObject
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGame
#include "SR_GameServer/GameWorldExtern.h"     // GameReferenceData_GetConfigInt
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/Region.h"
#include "ServerCommon/RefDataObj.h"        // RefObjChar
#include "ServerCommon/ReferenceData.h"     // RefRegionRow

#include <string>
#include "BSNet/Msg.h"
#include "BSNet/NetEngineLog.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery_Trijob.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GObj.h"              // TrijobBlock_GetType
// CGObjPC::SendTrijobState, PC_TRIJOB_BLOCK::SetSafeTradeStatus
#include "SR_GameServer/GObjNPCNPC.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjExtern.h"          // CGObjChar::Sub5237A0
#include "SR_GameServer/Object/GObjPC_MsgHandler.h"
#include "SR_GameServer/Transaction.h"

// GObjPC_Trijob.cpp: the job (trader / hunter / thief) requests of a player at the job NPCs
// (part 42, 0xB0E1 .. 0xB0E6). The database work goes through AQ_Trijob (AQTrijob.h), its
// answers through GObjPC_Query.cpp.

namespace
{

// rand() / 32767 stored as a float, as the binary does.
inline float RandUnit()
{
    return (float)((double)rand() / 32767.0);
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// The monsters of the trade (CReferenceData, game server only)

// The shared body of sub_6BC4B0 / sub_6BC760.
static RefObjCommonRow* RefData_PickBandMonster(CReferenceData::RefObjBandVector& vecBand,
                                                DWORD dwKind, int nLevel)
{
    if ((int)dwKind >= 3)
        BSAssertFail();
    int nBand = nLevel - 1;
    if (nBand < 0)
        return NULL;
    if (nBand >= 139)
        nBand = 139;
    else if (nBand <= 0)
        return NULL;
    // BUG(GS-1771): the search stops above band 0; the level 1 monsters are never picked.
    for (;;)
    {
        CReferenceData::RefObjVector& vecMonster = vecBand.at(dwKind).at(nBand);
        if (vecMonster.size())
            break;
        if (--nBand <= 0)
            return NULL;
    }
    CReferenceData::RefObjVector& vecMonster = vecBand.at(dwKind).at(nBand);
    UINT nCount = vecMonster.size();
    if (!nCount)
        return NULL;
    return vecMonster.at(rand() % nCount);
}

namespace
{

// ---------------------------------------------------------------------------------------------
// PC_TRIJOB_BLOCK


// The record back to the table that made it; logged when it has none.
void FreeTrijobRecord(CDBRecord* pRecord, const char* pszText)
{
    CDBTable* pTable = pRecord->GetOwner();
    if (pTable)
        pTable->FreeRecord(pRecord);
    else
        LogPrintf(0x2000000, pszText);
}

}  // namespace

// sub_60BC00
Caravan* Caravan::Alloc()
{
    Caravan* pCaravan = g_CaravanPool.Alloc();
    pCaravan->m_bInUse = 1;
    return pCaravan;
}

int g_anTradeScaleAmountMax[6];

DWORD g_dwTradeMonFactor;

// sub_60BC10
void Caravan::FreePtr(Caravan*& pCaravan)
{
    if (pCaravan)
    {
        if (pCaravan->m_bInUse)
        {
            pCaravan->m_bInUse = 0;
            pCaravan->m_dwKey = 0;
            pCaravan->m_dw0C = 0;
            pCaravan->m_dw10 = 0;
            g_CaravanPool.Free(pCaravan);
        }
        pCaravan = NULL;
    }
}

// sub_60BD00
int Caravan::ResetTime()
{
    int nTime = (int)(RandUnit() * 60000.0) + 60000;
    m_dw0C = 0;
    m_dw10 = nTime;
    return nTime;
}

// sub_60BD40
BOOL Caravan::GetTrader(CGObjCOS** ppCOS, CGObjPC** ppPC) const
{
    CGObj* pObj = GetSingleton_CGame()->FindObject(m_dwKey);
    *ppPC = (CGObjPC*)pObj;
    if (!pObj)
        return FALSE;
    if (!pObj->IsPC() || !(*ppPC)->m_pRegion)
        return FALSE;
    CGObjCOS* pCOS = (*ppPC)->m_COSManager.GetCart();
    *ppCOS = pCOS;
    if (!pCOS)
        return FALSE;
    if (pCOS->m_pRegion && pCOS->IsCart() && (*ppCOS)->IHaveTradeItem())
        return TRUE;
    return FALSE;
}

// 0xCC3FC8: the caravans by game ID (dynamic initializer sub_60C550, the map constructor
// sub_60C810).
std::map<DWORD, Caravan*> g_mapCaravan;

// sub_60C5A0
void Caravan::Add(DWORD dwGameID)
{
    if (g_mapCaravan.find(dwGameID) != g_mapCaravan.end())
        return;
    Caravan* pCaravan = Caravan::Alloc();
    pCaravan->m_dwKey = 0;
    pCaravan->m_dw0C = 0;
    pCaravan->m_dw10 = 0;
    pCaravan->ResetTime();
    pCaravan->m_dwKey = dwGameID;
    g_mapCaravan.insert(std::map<DWORD, Caravan*>::value_type(dwGameID, pCaravan));
}

// sub_60C6C0
void GameInit_60C6C0()
{
    int nValue = 0;
    g_anTradeScaleAmountMax[0] = 0;
    GetSingleton_CGameReferenceData();
    g_anTradeScaleAmountMax[1] =
        GameReferenceData_GetConfigInt("TRADESCALE1_AMOUNT_MAX", &nValue) ? nValue : 408;
    GetSingleton_CGameReferenceData();
    g_anTradeScaleAmountMax[2] =
        GameReferenceData_GetConfigInt("TRADESCALE2_AMOUNT_MAX", &nValue) ? nValue : 918;
    GetSingleton_CGameReferenceData();
    g_anTradeScaleAmountMax[3] =
        GameReferenceData_GetConfigInt("TRADESCALE3_AMOUNT_MAX", &nValue) ? nValue : 1428;
    GetSingleton_CGameReferenceData();
    g_anTradeScaleAmountMax[4] =
        GameReferenceData_GetConfigInt("TRADESCALE4_AMOUNT_MAX", &nValue) ? nValue : 2142;
    GetSingleton_CGameReferenceData();
    g_anTradeScaleAmountMax[5] =
        GameReferenceData_GetConfigInt("TRADESCALE5_AMOUNT_MAX", &nValue) ? nValue : -1;
    GetSingleton_CGameReferenceData();
    g_dwTradeMonFactor =
        GameReferenceData_GetConfigInt("TRADE_MON_FACTOR", &nValue) ? (DWORD)nValue : 306;
}

// sub_60BDD0
int Trade_GetContinentSide(CGObjPC* pPC)
{
    const RefRegionRow* pRef = (const RefRegionRow*)((CRegion*)pPC->m_pRegion)->m_pRef;
    const char* pszName = pRef->ContinentName.c_str();
    if (!_stricmp(pszName, "CHINA") || !_stricmp(pszName, "West_China") ||
        !_stricmp(pszName, "Oasis_Kingdom") || !_stricmp(pszName, "Roc"))
        return 0;
    if (!_stricmp(pszName, "Eu") || !_stricmp(pszName, "Am") || !_stricmp(pszName, "Ca") ||
        !_stricmp(pszName, "DELTA") || !_stricmp(pszName, "SD") ||
        !_stricmp(pszName, "KingsValley"))
        return 1;
    BSAssertFail();
    return 2;
}

// sub_60C1F0
int Trade_GetGoodsScale(CGObjCOS* pCOS, CGObjPC* pPC)
{
    if (!pCOS)
    {
        pCOS = pPC->m_COSManager.GetCart();
        if (!pCOS)
            return 0;
    }
    if (!pCOS->IsCart())
        return 0;
    if (!pCOS->GetInventoryValue())
        return 0;
    int nLevel = pPC->GetMaxLevel();
    if (nLevel < 20)
        nLevel = 20;
    else if (nLevel >= 140)
        nLevel = 140;
    const RefObjChar* pRef = (const RefObjChar*)pCOS->m_pRecord->m_pRefObj;
    WORD wRarity = pRef->Rarity;
    WORD wFactor = CGObjCOS::GetRarityFactor(&wRarity);
    if (!wFactor)
        wFactor = pRef->Speed2;
    int nLevelValue = CFormulae::GetLevelValue(GetSingleton_CGameReferenceData(), nLevel);
    DWORD dwCount = (DWORD)pCOS->CountSpecialtyGoods();
    double dScale = (double)dwCount * 348.0 / (double)nLevelValue;
    dScale = dScale / (40.0 / (double)(int)wFactor);
    if (dScale <= 0.0 || dScale >= 1.0)
        return (int)dScale;
    return (int)1.0;
}

// sub_60C160
int Trade_GetMonsterCount(CGObjPC* pPC)
{
    CGObjCOS* pCart = pPC->m_COSManager.GetCart();
    int nScale = Trade_GetGoodsScale(pCart, pPC);
    if (!nScale)
        return nScale;
    if (pCart->GetWorldLayerEventHandlers2())
        return (int)(((double)nScale * (double)1.55f - 1.0) / (double)g_dwTradeMonFactor + 1.0);
    if ((DWORD)nScale > (DWORD)g_anTradeScaleAmountMax[1])
        return (int)(((DWORD)nScale - 1) / g_dwTradeMonFactor + 1);
    return 1;
}

// sub_60C360. The x87 code: the level value times 10 times 0.125, truncated (__ftol2_sse),
// times TRADESCALE3_AMOUNT_MAX / 348 (unsigned) times 348 as an unsigned value (fild plus 2^32
// for a negative int), times 40 / the size factor; __ftol2 gives the 64-bit result.
__int64 Trade_GetCartValueLimit(CGObjPC* pPC)
{
    CGObjCOS* pCOS = pPC->m_COSManager.GetCart();
    if (!pCOS || !pCOS->IsCart())
        return 0;
    const RefObjChar* pRef = (const RefObjChar*)pCOS->m_pRecord->m_pRefObj;
    WORD wRarity = pRef->Rarity;
    WORD wFactor = CGObjCOS::GetRarityFactor(&wRarity);
    if (!wFactor)
        wFactor = pRef->Speed2;
    CReferenceData* pRefData = (CReferenceData*)GetSingleton_CGameReferenceData();
    BYTE byLevel = pPC->GetMaxLevel();
    int nLevelValue = pRefData->m_MagicOpt.GetDropGoldMin(byLevel);
    int nBase = (int)((double)(10 * nLevelValue) * 0.125);
    DWORD dwScaled = nBase * ((DWORD)g_anTradeScaleAmountMax[3] / 348) * 348;
    double dScaled = (double)dwScaled;
    return (__int64)(dScaled * (40.0 / (double)(int)wFactor));
}

// sub_60C460
int Trade_RollCount(int nCount)
{
    if (!nCount)
        nCount = 1;
    if (RandUnit() >= 0.5f)
        ++nCount;
    if (rand() % 100 < 2)
        return 2 * nCount;
    return nCount;
}

// sub_60C4B0
int Trade_RollLevel(CGObjPC* pPC, int nCount)
{
    if (nCount <= 0)
        nCount = 1;
    if (rand() % 100 < 2)
        nCount *= 2;
    BYTE byLevel = pPC->GetLevel();
    BYTE byMax;
    if (byLevel < pPC->m_SkillBlock.GetMaxMasteryLevel())
        byMax = pPC->m_SkillBlock.GetMaxMasteryLevel();
    else
        byMax = pPC->GetLevel();
    int nLevel = byMax - 4;
    if (nLevel < 16)
        nLevel = 16;
    return nLevel - (int)(RandUnit() * -4.0) + nCount - 1;
}

// sub_60D950
PC_TRIJOB_BLOCK::~PC_TRIJOB_BLOCK()
{
    Release();
}

// sub_60D960
void PC_TRIJOB_BLOCK::Release()
{
    if (m_pTrijob)
        FreeTrijobRecord(m_pTrijob, "Cant't find OwnerTable to delete(Trijob is not NULL)!");
    m_pTrijob = NULL;
    if (m_pSafeTrade)
        FreeTrijobRecord(m_pSafeTrade, "Cant't find OwnerTable to delete(SafeTrade is not NULL)!");
    m_pSafeTrade = NULL;
    m_pOwner = NULL;
}

// sub_60D9D0
BOOL PC_TRIJOB_BLOCK::Init(CGObjPC* pOwner, CDBRecord* pTrijob, CDBRecord* pSafeTrade)
{
    if (m_pOwner)
        BSAssertFail();
    if (m_pTrijob)
        BSAssertFail();
    if (m_pSafeTrade)
        BSAssertFail();
    m_pOwner = pOwner;
    m_pTrijob = (CInstanceCharTrijob*)pTrijob;
    m_pSafeTrade = (CInstanceCharTrijobSafeTrade*)pSafeTrade;
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// Chunk 80: the job of the trijob block

// sub_60DA10
void PC_TRIJOB_BLOCK::GetJobTypeName(std::string& strName)
{
    if (!m_pTrijob)
        BSAssertFail();
    switch (m_pTrijob->JobType)
    {
    case 0:
        strName.assign("None", 4);
        break;
    case 1:
        strName.assign("Trader", 6);
        break;
    case 2:
        strName.assign("Robber", 6);
        break;
    case 3:
        strName.assign("Hunter", 6);
        break;
    default:
        strName.assign("UNKNOWN", 7);
        break;
    }
}

// sub_60DAC0
void PC_TRIJOB_BLOCK::SetJob(BYTE byType, BYTE byLevel, int nExp)
{
    if (!m_pTrijob)
        BSAssertFail();
    if (m_pTrijob->JobType)
        BSAssertFail();
    if (byType > 3)
        BSAssertFail();
    m_pTrijob->SetColumn(&InstanceCharTrijobData::JobType, byType);
    m_pTrijob->SetColumn(&InstanceCharTrijobData::Level, byLevel);
    m_pTrijob->SetColumn(&InstanceCharTrijobData::Exp, nExp);
}

// sub_60DA90
void PC_TRIJOB_BLOCK::SetTraderJob(BYTE byType, BYTE byLevel, int nExp,
                                   CInstanceCharTrijobSafeTrade* pSafeTrade)
{
    SetJob(byType, byLevel, nExp);
    if (byType != 1)
        BSAssertFail();
    m_pSafeTrade = pSafeTrade;
}

// sub_60DB70
void PC_TRIJOB_BLOCK::ResetJob()
{
    if (!m_pTrijob)
        BSAssertFail();
    std::string strJob;
    GetJobTypeName(strJob);
    char szBuffer[0x400];
    sprintf_s(szBuffer, 0x400, "NickName: %s, JobType: %s, Lvl: %d, Exp: %d, Contribution: %d",
              m_pOwner->GetNickName(), strJob.c_str(), m_pTrijob->Level, m_pTrijob->Exp,
              m_pTrijob->Contribution);
    GetSingleton_CLogBuilder()->LogChar(szBuffer, m_pOwner, 94, 0, 0);
    m_pTrijob->SetColumn(&InstanceCharTrijobData::JobType, 0);
    m_pTrijob->SetColumn(&InstanceCharTrijobData::Level, 1);
    m_pTrijob->SetColumn(&InstanceCharTrijobData::Exp, 0);
    m_pTrijob->SetColumn(&InstanceCharTrijobData::Contribution, 0);
    m_pTrijob->SetColumn(&InstanceCharTrijobData::Reward, 0);
    if (m_pSafeTrade)
        FreeTrijobRecord(m_pSafeTrade, "Cant't find OwnerTable to delete(SafeTrade is not NULL)!");
    m_pSafeTrade = NULL;
}

// sub_60E060
BYTE PC_TRIJOB_BLOCK::GetLevel()
{
    if (!m_pTrijob)
        BSAssertFail();
    return m_pTrijob->Level;
}

// sub_60E080
int PC_TRIJOB_BLOCK::GetExp()
{
    if (!m_pTrijob)
        BSAssertFail();
    return m_pTrijob->Exp;
}

// sub_60E040
BYTE PC_TRIJOB_BLOCK::GetJobType()
{
    if (!m_pTrijob)
        BSAssertFail();
    return m_pTrijob->JobType;
}

// sub_60E1E0
int PC_TRIJOB_BLOCK::GetReward()
{
    if (!m_pTrijob)
        BSAssertFail();
    return m_pTrijob->Reward;
}

// sub_60E200
void PC_TRIJOB_BLOCK::ClearReward()
{
    if (!m_pTrijob)
        BSAssertFail();
    m_pTrijob->SetColumn(&InstanceCharTrijobData::Reward, 0);
}

// sub_60E0A0 (asm): the 64-bit compare chain of the binary as it is.
void PC_TRIJOB_BLOCK::AddContribution(int nOffset)
{
    if (!m_pTrijob)
        BSAssertFail();
    CInstanceCharTrijob* pRecord = m_pTrijob;
    __int64 nCur = pRecord->Contribution;
    __int64 nAdd = nOffset;
    __int64 nSum = nCur + nAdd;
    if (nSum <= 0)
    {
        DBRecord_SetColumn(pRecord, CInstanceCharTrijob::s_TableInfo, pRecord->Contribution, 0, 2);
        return;
    }
    if (nSum > 2000000000)
    {
        NetEngineLog(0x2000001,
                     "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                     (double)nSum, 2000000000.0,
                     "D:\WORK2005\Source\SilkroadOnline\Server\SR_GameServer\TrijobMgr.cpp",
                     306);
        // BUG(GS-2510): the sum takes the place of the old value and the offset is added again
        // below (stored truncated to 32 bits); a negative offset that leaves a positive sum is
        // not applied at all (the old value is kept).
        nCur = nSum;
    }
    __int64 nNew = nCur + nAdd;
    int nResult;
    if (nCur < nNew)
        nResult = (int)nNew;
    else if (nCur >= 2000000000)
        nResult = 2000000000;
    else
        nResult = (int)nCur;
    DBRecord_SetColumn(pRecord, CInstanceCharTrijob::s_TableInfo, pRecord->Contribution, nResult,
                       2);
}

// sub_60E240
void PC_TRIJOB_BLOCK::CollectUpdateQueries(std::list<std::string>* pList)
{
    if (!m_pTrijob || (GetJobType() == 1 && !m_pSafeTrade))
        return;
    std::string strQuery;
    m_pTrijob->BuildUpdate(strQuery, -1);
    if (strQuery.size())
        pList->push_back(strQuery);
    if (GetJobType() == 1)
    {
        strQuery.clear();
        m_pSafeTrade->BuildUpdate(strQuery, -1);
        if (strQuery.size())
            pList->push_back(strQuery);
    }
}

// sub_60E3D0
int PC_TRIJOB_BLOCK::GetSafeTradeAbleCount()
{
    if (!m_pTrijob)
        BSAssertFail();
    if (GetJobType() != 1)
        return 0;
    if (!m_pSafeTrade)
        BSAssertFail();
    return m_pSafeTrade->AbleCount;
}

// sub_60E400
void PC_TRIJOB_BLOCK::ClearSafeTradeAbleCount()
{
    if (!m_pTrijob)
        BSAssertFail();
    if (GetJobType() == 1)
    {
        if (!m_pSafeTrade)
            BSAssertFail();
        DBRecord_SetColumn(m_pSafeTrade, CInstanceCharTrijobSafeTrade::s_TableInfo,
                           m_pSafeTrade->AbleCount, 0, 2);
    }
}

// sub_60E370
void PC_TRIJOB_BLOCK::WriteToStream(CByteStream* pStream, int nMode)
{
    if (!m_pTrijob)
        BSAssertFail();
    BYTE byLevel = m_pTrijob->Level;
    pStream->Write<BYTE>(m_pTrijob->JobType);
    pStream->Write<BYTE>(byLevel);
    if (nMode == 1)
    {
        int nReward = m_pTrijob->Reward;
        int nContribution = m_pTrijob->Contribution;
        pStream->Write<int>(m_pTrijob->Exp);
        pStream->Write<int>(nContribution);
        pStream->Write<int>(nReward);
    }
}

// sub_6BC4B0
RefObjCommonRow* CReferenceData::PickThiefMonster(DWORD dwKind, int nLevel)
{
    return RefData_PickBandMonster(m_vecThiefMonster, dwKind, nLevel);
}

// sub_6BC760
RefObjCommonRow* CReferenceData::PickHunterMonster(DWORD dwKind, int nLevel)
{
    return RefData_PickBandMonster(m_vecHunterMonster, dwKind, nLevel);
}

// ---------------------------------------------------------------------------------------------
// Chunk 86: the safe trade record of a trader

namespace
{

const char* const TRIJOB_NOT_TRADER = "I'm Not Trader, My JID is %d !!!";

}  // namespace

// sub_60E4D0
BYTE PC_TRIJOB_BLOCK::GetSafeTradeStatus()
{
    if (!m_pTrijob)
        BSAssertFail();
    if (m_pSafeTrade && GetJobType() == 1)
        return (BYTE)m_pSafeTrade->Status;
    LogPrintf(0x2000000, TRIJOB_NOT_TRADER, m_pOwner->GetJID());
    return 0;
}

// sub_60E520: the BYTE is compared with and stored into the whole DWORD.
void PC_TRIJOB_BLOCK::SetSafeTradeStatus(BYTE byStatus)
{
    if (!m_pTrijob)
        BSAssertFail();
    if (m_pSafeTrade && GetJobType() == 1)
    {
        m_pSafeTrade->SetColumn(&InstanceCharTrijobSafeTradeData::Status, byStatus);
        return;
    }
    LogPrintf(0x2000000, TRIJOB_NOT_TRADER, m_pOwner->GetJID());
}

// sub_60E5A0
TIMESTAMP_STRUCT* PC_TRIJOB_BLOCK::GetLastSafeTrade(TIMESTAMP_STRUCT* pOut)
{
    if (!m_pTrijob)
        BSAssertFail();
    if (m_pSafeTrade && GetJobType() == 1)
    {
        *pOut = m_pSafeTrade->LastSafeTrade;
        return pOut;
    }
    LogPrintf(0x2000000, TRIJOB_NOT_TRADER, m_pOwner->GetJID());
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    *pOut = now;
    return pOut;
}

// sub_60E630 (the setter sub_60E950: update group 3)
void PC_TRIJOB_BLOCK::SetLastSafeTrade(const TIMESTAMP_STRUCT* pTime)
{
    if (!m_pTrijob)
        BSAssertFail();
    if (m_pSafeTrade && GetJobType() == 1)
    {
        m_pSafeTrade->SetColumn(&InstanceCharTrijobSafeTradeData::LastSafeTrade, *pTime);
        return;
    }
    LogPrintf(0x2000000, TRIJOB_NOT_TRADER, m_pOwner->GetJID());
}

// sub_60E450 (the setter sub_60E9D0: update group 2)
int PC_TRIJOB_BLOCK::UpdateSafeTradeAbleCount()
{
    if (!m_pTrijob)
        BSAssertFail();
    if (GetJobType() != 1)
        return 0;
    if (!m_pSafeTrade)
        BSAssertFail();
    int nNum = 0;
    GetSingleton_CGameReferenceData();
    if (!GameReferenceData_GetConfigInt("TRADE_SAFETY_NUM", &nNum))
        return 0;
    int nAbleCount = m_pSafeTrade->AbleCount;
    int nNew = nNum;
    if (nNum > nAbleCount)
        nNew = nAbleCount + 1;
    m_pSafeTrade->SetColumn(&InstanceCharTrijobSafeTradeData::AbleCount, nNew);
    return 1;
}

// sub_60E690
void PC_TRIJOB_BLOCK::WriteSafeTradeState(CGObjChar* pTarget, CMsg* pMsg)
{
    if (!pTarget)
    {
        BSAssertFail();
        return;
    }
    if (!pTarget->IsNPCNPC() || !pTarget->HasAvailableInteraction(12) || GetJobType() != 1)
        return;
    int nOption = 0;
    GetSingleton_CGameReferenceData();
    int nSafetyOption = 0xFF;
    if (GameReferenceData_GetConfigInt("TRADE_SAFETY_OPTION", &nOption))
        nSafetyOption = nOption;
    int nNum = 0;
    GetSingleton_CGameReferenceData();
    if (!GameReferenceData_GetConfigInt("TRADE_SAFETY_NUM", &nNum))
        nNum = 0;
    BYTE byOption = (BYTE)nSafetyOption;
    pMsg->WriteBytes(&byOption, 1);
    if (nSafetyOption)
        return;
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    TIMESTAMP_STRUCT last;
    GetLastSafeTrade(&last);
    if (last.day != now.day || last.month != now.month || last.year != now.year)
    {
        ClearSafeTradeAbleCount();
        now.hour = 0;
        now.minute = 0;
        now.second = 0;
        SetLastSafeTrade(&now);
        m_pOwner->BackupData(0x400, 0);
    }
    BYTE byNum = (BYTE)nNum;
    pMsg->WriteBytes(&byNum, 1);
    BYTE byAbleCount = (BYTE)GetSafeTradeAbleCount();
    pMsg->WriteBytes(&byAbleCount, 1);
}
