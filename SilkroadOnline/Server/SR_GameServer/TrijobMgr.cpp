#include "SR_GameServer/TrijobMgr.h"

#include <stdlib.h>
#include <string.h>

#include <map>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/Formulae.h"            // CFormulae::GetLevelValue
#include "SR_GameServer/Game.h"                // CGame::FindObject
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGame
#include "SR_GameServer/GameWorldExtern.h"     // GameReferenceData_GetConfigInt
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/Region.h"
#include "ServerCommon/RefDataObj.h"        // RefObjChar
#include "ServerCommon/ReferenceData.h"     // RefRegionRow

// sub_60BC00
Caravan* Caravan_Alloc()
{
    Caravan* pCaravan = g_CaravanPool.Alloc();
    pCaravan->m_bInUse = 1;
    return pCaravan;
}

int g_anTradeScaleAmountMax[6];
DWORD g_dwTradeMonFactor;

namespace
{

// rand() / 32767 stored as a float, as the binary does.
inline float RandUnit()
{
    return (float)((double)rand() / 32767.0);
}

} // namespace

// sub_60BC10
void Caravan_FreePtr(Caravan*& pCaravan)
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
int Caravan_ResetTime(Caravan* pCaravan)
{
    int nTime = (int)(RandUnit() * 60000.0) + 60000;
    pCaravan->m_dw0C = 0;
    pCaravan->m_dw10 = nTime;
    return nTime;
}

// sub_60BD40
BOOL Caravan_GetTrader(CGObjCOS** ppCOS, CGObjPC** ppPC, const Caravan* pCaravan)
{
    CGObj* pObj = GetSingleton_CGame()->FindObject(pCaravan->m_dwKey);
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

// sub_60C5A0
void Caravan_Add(DWORD dwGameID)
{
    if (g_mapCaravan.find(dwGameID) != g_mapCaravan.end())
        return;
    Caravan* pCaravan = Caravan_Alloc();
    pCaravan->m_dwKey = 0;
    pCaravan->m_dw0C = 0;
    pCaravan->m_dw10 = 0;
    Caravan_ResetTime(pCaravan);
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
    WORD wFactor = GObjCOS_GetRarityFactor(&wRarity);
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
