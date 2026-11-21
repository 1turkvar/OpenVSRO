#include "GameServer/SiegeFortress.h"

#include <map>
#include <string>

#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg.h"
#include "GameServer/AQSiege.h"             // SiegeFortressMgr_FindFortress
#include "GameServer/GObjPC_Siege.h"        // SiegeFortressMgr_Sub6353A0
#include "GameServer/GObjSiegeStruct.h"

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
