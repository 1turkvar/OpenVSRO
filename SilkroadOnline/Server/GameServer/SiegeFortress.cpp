#include "GameServer/SiegeFortress.h"

#include <map>
#include <string>

#include "BSLib/Util/TimeSpan.h"
#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "GameServer/AQCharData.h"          // GObjPC_GetGuildID
#include "GameServer/AQSiege.h"             // SiegeFortressMgr_FindFortress
#include "GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "GameServer/GameServerExtern.h"    // SiegeFortressMgr_IsSiegeRunning
#include "GameServer/GameWorldExtern.h"     // GuildManager_FindGuild
#include "GameServer/GItemExpendable.h"     // SiegeFortress_FindStruct
#include "GameServer/GObj.h"                // SiegeFortress_IsAllianceGuild
#include "GameServer/GObjPC_Siege.h"        // SiegeFortressMgr_Sub6353A0
#include "GameServer/GObjSiegeStruct.h"
#include "GameServer/Guild.h"               // Guild_GetAllianceID
#include "GameServer/MainProcess.h"
#include "GameServer/MsgStream.h"

namespace
{

typedef std::map<DWORD, CGObjSiegeStruct*> FortressStructMap;     // +0x24
typedef std::map<DWORD, void*> FortressRequestMap;                // +0x3C

inline FortressStructMap& SiegeFortress_Structs(CSiegeFortress* pFortress)
{
    return *(FortressStructMap*)((BYTE*)pFortress + 0x24);
}

inline FortressRequestMap& SiegeFortress_Requests(CSiegeFortress* pFortress)
{
    return *(FortressRequestMap*)((BYTE*)pFortress + 0x3C);
}

// The record of the fortress (+0x04; the callers assert it).
inline CInstanceSiegeFortress* SiegeFortress_Record(CSiegeFortress* pFortress)
{
    CInstanceSiegeFortress* pRecord = *(CInstanceSiegeFortress**)((BYTE*)pFortress + 4);
    if (!pRecord)
        BSAssertFail();
    return pRecord;
}

} // namespace

// sub_61CBA0
const char* SiegeFortress_GetGuildIntroduction(CSiegeFortress* pFortress)
{
    const BYTE* pRecord = *(const BYTE**)((BYTE*)pFortress + 4);
    if (!pRecord)
        return NULL;
    return ((const std::string*)(pRecord + 0x3C))->c_str();
}

// sub_61E000
BOOL SiegeFortress_WriteStructRemainTimes(CSiegeFortress* pFortress, CMsg* pMsg)
{
    // The components of now are taken once (the _localtime32_s getters of the date-time).
    CDateTime dtCurrent = CDateTime::GetCurrent();
    WORD wYear = (WORD)dtCurrent.GetYear();
    WORD wMonth = (WORD)dtCurrent.GetMonth();
    WORD wDay = (WORD)dtCurrent.GetDay();
    WORD wHour = (WORD)dtCurrent.GetHour();
    WORD wMinute = (WORD)dtCurrent.GetMinute();
    WORD wSecond = (WORD)dtCurrent.GetSecond();

    FortressStructMap& structs = SiegeFortress_Structs(pFortress);
    // The low byte of the map's size (+0x2C).
    BYTE byCount = (BYTE)structs.size();
    pMsg->WriteBytes(&byCount, 1);

    for (FortressStructMap::iterator it = structs.begin(); it != structs.end(); ++it)
    {
        CGObjSiegeStruct* pStruct = it->second;
        if (!pStruct)
            continue;
        DWORD dwValue = pStruct->GetRefEventStructID();
        pMsg->WriteBytes(&dwValue, 4);

        const TIMESTAMP_STRUCT* pMade = pStruct->GetMakeDate();
        CDateTime dtMade(pMade->year, pMade->month, pMade->day, pMade->hour, pMade->minute,
                         pMade->second);
        CDateTime dtNow((short)wYear, wMonth, wDay, wHour, wMinute, wSecond);
        int nMinutes = (dtNow - dtMade).GetTotalMinutes();
        int nRemain = pStruct->GetRefExcept3() - nMinutes;
        dwValue = nRemain <= 0 ? 0 : (DWORD)nRemain;
        pMsg->WriteBytes(&dwValue, 4);
    }
    return TRUE;
}

// sub_62A270
void* SiegeFortress_FindRequest(CSiegeFortress* pFortress, DWORD dwGuildID)
{
    FortressRequestMap& requests = SiegeFortress_Requests(pFortress);
    FortressRequestMap::iterator it = requests.find(dwGuildID);
    if (it == requests.end())
        return NULL;
    return it->second;
}

// sub_62E550
void SiegeQuestAccumulateDamage_Release(sSiegeQuestAccumulateDamage** ppEntry)
{
    sSiegeQuestAccumulateDamage* pEntry = *ppEntry;
    if (!pEntry)
        return;
    if (pEntry->m_bInUse)
    {
        pEntry->m_bInUse = 0;
        pEntry->m_dw04 = 0;
        pEntry->m_dw08 = 0;
        pEntry->m_by0C = 0;
        g_SiegeQuestAccumulateDamagePool.Free(pEntry);
    }
    *ppEntry = NULL;
}

// sub_6353A0: the binary returns the WORD in ax; the upper half of eax is that of the fortress
// pointer (0 without a fortress).
DWORD SiegeFortressMgr_Sub6353A0(CSiegeFortressMgr* pMgr, DWORD dwID)
{
    CSiegeFortress* pFortress = SiegeFortressMgr_FindFortress(pMgr, dwID);
    if (!pFortress)
        return 0;
    return ((DWORD)(DWORD_PTR)pFortress & 0xFFFF0000) | *(const WORD*)((BYTE*)pFortress + 0x10);
}

// sub_61D300
BOOL SiegeFortress_IsAllianceGuild(CSiegeFortress* pFortress, DWORD dwGuildID)
{
    DWORD dwAllianceID = SiegeFortress_GetOwnerAllianceID(pFortress);
    if (!dwAllianceID)
        return FALSE;
    CGuild* pGuild = GuildManager_FindGuild(GetSingleton_CGuildManager(), dwGuildID);
    if (!pGuild)
        return FALSE;
    return Guild_GetAllianceID(pGuild) == dwAllianceID;
}

// sub_61D350: the player is asserted, the record is asserted before each read (and once more
// on the TempGuildID path).
BOOL SiegeFortress_CheckGuildMember(CSiegeFortress* pFortress, CGObjPC* pPC, WORD* pwError)
{
    if (!pPC)
        BSAssertFail();
    DWORD dwGuildID;
    if (SiegeFortress_Record(pFortress)->TempGuildID)
        dwGuildID = (DWORD)SiegeFortress_Record(pFortress)->TempGuildID;
    else
        dwGuildID = (DWORD)SiegeFortress_Record(pFortress)->GuildID;
    if (GObjPC_GetGuildID(pPC) != dwGuildID)
    {
        *pwError = 0x7C07;
        return FALSE;
    }
    if (GObj_Cast(pPC)->GetJobState() != 4)
    {
        *pwError = 0x7C06;
        return FALSE;
    }
    return TRUE;
}

// sub_61D980
void SiegeFortress_WriteHasOpenRequest(CSiegeFortress* pFortress, CMsg* pMsg)
{
    BYTE byResult = 0;
    FortressRequestMap& requests = SiegeFortress_Requests(pFortress);
    if (requests.size())
    {
        for (FortressRequestMap::iterator it = requests.begin(); it != requests.end(); ++it)
        {
            CInstanceSiegeFortressRequest* pRecord =
                *(CInstanceSiegeFortressRequest**)((BYTE*)it->second + 4);
            if (!pRecord)
                BSAssertFail();
            if (!pRecord->RequestType)
            {
                byResult = 1;
                break;
            }
        }
    }
    pMsg->WriteBytes(&byResult, 1);
}

// sub_61DA40: the record is asserted before each read (Tax, TaxRatio, FortressID).
void SiegeFortress_WriteTaxInfo(CMsg* pMsg, CSiegeFortress* pFortress)
{
    __int64 nTax = SiegeFortress_Record(pFortress)->Tax;
    DWORD dwTaxRatio = (WORD)SiegeFortress_Record(pFortress)->TaxRatio;
    DWORD dwFortressID = (DWORD)SiegeFortress_Record(pFortress)->FortressID;
    pMsg->WriteBytes(&dwFortressID, 4);
    pMsg->WriteBytes(&dwTaxRatio, 2);
    pMsg->WriteBytes(&nTax, 8);
}

// sub_62E540
sSiegeQuestAccumulateDamage* SiegeQuestAccumulateDamage_New()
{
    sSiegeQuestAccumulateDamage* pEntry = g_SiegeQuestAccumulateDamagePool.Alloc();
    pEntry->m_bInUse = 1;
    return pEntry;
}

namespace
{

typedef std::map<DWORD, CSiegeFortress*> SiegeFortressMgrMap;      // CSiegeFortressMgr +0x04

inline SiegeFortressMgrMap& SiegeFortressMgr_Map(CSiegeFortressMgr* pMgr)
{
    return *(SiegeFortressMgrMap*)((BYTE*)pMgr + 0x04);
}

} // namespace

// sub_62EBE0. The stream asserts and throws when it is full (CByteStream::Write).
void SiegeFortressMgr_WriteGuildInfo(CSiegeFortressMgr* pMgr, CMsgStream* pStream,
                                     DWORD dwGuildID)
{
    SiegeFortressMgrMap& fortresses = SiegeFortressMgr_Map(pMgr);
    DWORD dwCollected = 0;
    pStream->Write<BYTE>(0);
    pStream->Write<BYTE>((BYTE)fortresses.size());
    for (SiegeFortressMgrMap::iterator it = fortresses.begin(); it != fortresses.end(); ++it)
    {
        if (!it->second)
            BSAssertFail();
        SiegeFortress_WriteGuildInfo(it->second, pStream, dwGuildID, &dwCollected);
    }
    DWORD dwFlags = SiegeFortressMgr_IsSiegeRunning(pMgr);
    if (SiegeFortressMgr_IsRequestPeriod(pMgr))
        dwFlags |= 2;
    if (SiegeFortressMgr_IsTaxPeriod(pMgr))
        dwFlags |= 4;
    pStream->Write<BYTE>((BYTE)dwFlags);
    pStream->Write<DWORD>(dwCollected);
}

// sub_62ED60
int SiegeFortressMgr_HasStruct(CSiegeFortressMgr* pMgr, DWORD dwSpotID)
{
    SiegeFortressMgrMap& fortresses = SiegeFortressMgr_Map(pMgr);
    for (SiegeFortressMgrMap::iterator it = fortresses.begin(); it != fortresses.end(); ++it)
    {
        if (!it->second)
            BSAssertFail();
        if (SiegeFortress_FindStruct(it->second, dwSpotID))
            return 1;
    }
    return 0;
}

// sub_62EDF0: the state is tested as a WORD (ax).
int SiegeFortressMgr_HasActiveStruct(CSiegeFortressMgr* pMgr, DWORD dwSpotID)
{
    SiegeFortressMgrMap& fortresses = SiegeFortressMgr_Map(pMgr);
    for (SiegeFortressMgrMap::iterator it = fortresses.begin(); it != fortresses.end(); ++it)
    {
        if (!it->second)
            BSAssertFail();
        CGObj* pStruct = SiegeFortress_FindStruct(it->second, dwSpotID);
        if (pStruct && ((CGObjSiegeStruct*)pStruct)->GetState())
            return 1;
    }
    return 0;
}

// sub_62EB50
BOOL SiegeFortressMgr_IsSiegeRunning(CSiegeFortressMgr* /*pMgr*/)
{
    return GetSingleton_CMainProcess()->GetShardInfo().bSiegeRunning == 1;
}

// sub_62EB80
BOOL SiegeFortressMgr_IsRequestPeriod(CSiegeFortressMgr* /*pMgr*/)
{
    return GetSingleton_CMainProcess()->GetShardInfo().bRequestPeriod == 1;
}

// sub_62EBB0
BOOL SiegeFortressMgr_IsTaxPeriod(CSiegeFortressMgr* /*pMgr*/)
{
    return GetSingleton_CMainProcess()->GetShardInfo().bTaxPeriod == 1;
}
