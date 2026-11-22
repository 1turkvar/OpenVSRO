#include "SR_GameServer/AlchemyMeritOp.h"

#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjPC.h"

namespace
{

// The reference item of the item record (NULL when it is not resolved).
inline RefObjItem* ItemRef(CGItem* pItem)
{
    return (RefObjItem*)GItem_GetRecord(pItem)->m_pRefObj;
}

// The magic option tables of the game reference data (+0x268).
inline RefMagicOptTables* GameReferenceData_GetMagicOptTables(CGameReferenceData* pRef)
{
    return (RefMagicOptTables*)((BYTE*)pRef + 0x268);
}

// The groups of the operations (their index in the vector of the player).
enum
{
    ALCHEMY_GROUP_RARITY    = 0,
    ALCHEMY_GROUP_OPTLV     = 1,
    ALCHEMY_GROUP_ATTR      = 2,
    ALCHEMY_GROUP_3         = 3,
    ALCHEMY_GROUP_MAGPARAM  = 4,
    ALCHEMY_GROUP_RESULT    = 5,
    ALCHEMY_GROUP_CLASS     = 6,
    ALCHEMY_GROUP_COUNT     = 7
};

// GItem_GetMagParamNum logs and asserts the same limit.
const BYTE ITEM_MAX_MAGPARAM = 12;

// The attribute values of the variance: twelve 5-bit values (0 .. 31) from bit 0.
const int ATTR_VALUE_BITS = 5;
const int ATTR_VALUE_END = 0x3C;
const double ATTR_VALUE_MAX = 31.0;

} // namespace

// ---------------------------------------------------------------------------------------------
// AlchemyMeritOp

float AlchemyMeritOp::GetMerit(int nCategory, BYTE byValue)
{
    if (!g_pGameReferenceData)
        BSAssertFail();
    return GameReferenceData_GetAlchemyMerit(g_pGameReferenceData, nCategory, m_dwGroup, byValue);
}

float AlchemyMeritOp::GetItemMerit(CGItem* pItem)
{
    int nCategory = GetCategory(pItem);
    if (nCategory == 4)
        return 0.0f;
    BYTE byValue = (BYTE)GetValue(pItem);
    if (!g_pGameReferenceData)
        BSAssertFail();
    return GameReferenceData_GetAlchemyMerit(g_pGameReferenceData, nCategory, m_dwGroup, byValue);
}

int AlchemyMeritOp::GetCategory(CGItem* pItem)
{
    if (pItem->IsWeapon())
        return 0;
    if (pItem->IsArmor())
        return 1;
    if (pItem->IsAccessory())
        return 2;
    if (pItem->IsShield())
        return 3;
    BSAssertFail();
    return 4;
}

__int64 RarityGroupOp::GetValue(CGItem* pItem)
{
    RefObjItem* pRef = ItemRef(pItem);
    if (!pRef)
        return 0;
    return pRef->Rarity;
}

__int64 OptLvGroupOp::GetValue(CGItem* pItem)
{
    return GItem_GetOptLevel(pItem, 1, 0);
}

__int64 ATTRGroupOp::GetValue(CGItem* pItem)
{
    return GItem_GetRecord(pItem)->Variance;
}

__int64 ClassGroupOp::GetValue(CGItem* pItem)
{
    RefObjItem* pRef = ItemRef(pItem);
    if (!pRef)
        return 0;
    BYTE byClass = pRef->ItemClass;
    return (BYTE)(byClass - (BYTE)(((byClass + 2) / 3 - 1) * 3));
}

// ---------------------------------------------------------------------------------------------
// The operations of a player

BOOL __stdcall GObjPC_CreateAlchemyMeritOps(CGObjPC* pPC)
{
    for (int i = 0; i < ALCHEMY_GROUP_COUNT; ++i)
    {
        AlchemyMeritOp* pOp;
        switch (i)
        {
        case ALCHEMY_GROUP_RARITY:
            pOp = new RarityGroupOp;
            break;
        case ALCHEMY_GROUP_OPTLV:
            pOp = new OptLvGroupOp;
            break;
        case ALCHEMY_GROUP_ATTR:
            pOp = new ATTRGroupOp;
            break;
        case ALCHEMY_GROUP_3:
        case ALCHEMY_GROUP_MAGPARAM:
        case ALCHEMY_GROUP_RESULT:
            pOp = new AlchemyMeritOp(i);
            break;
        case ALCHEMY_GROUP_CLASS:
            pOp = new ClassGroupOp;
            break;
        default:
            BSAssertFail();
            return 0;
        }
        pPC->m_vecAlchemyMeritOp.push_back(pOp);
    }
    return 1;
}

void GObjPC_DeleteAlchemyMeritOps(CGObjPC* pPC)
{
    std::vector<AlchemyMeritOp*>& vecOp = pPC->m_vecAlchemyMeritOp;
    size_t nCount = vecOp.size();
    for (size_t i = 0; i < nCount; ++i)
    {
        if (vecOp.at(i))
        {
            delete vecOp.at(i);
            vecOp.at(i) = NULL;
        }
    }
    vecOp.erase(vecOp.begin(), vecOp.end());
}

float __stdcall GObjPC_CalcAlchemyMerit(CGObjPC* pPC, CGItem* pItem)
{
    if (!pItem->CanTrade())
        return 0.0f;

    std::vector<AlchemyMeritOp*>& vecOp = pPC->m_vecAlchemyMeritOp;
    int nCategory = vecOp.at(ALCHEMY_GROUP_RESULT)->GetCategory(pItem);
    if (nCategory >= 4)
        return 0.0f;

    std::vector<float> vecMerit;
    vecMerit.resize(ALCHEMY_GROUP_COUNT, 0.0f);
    for (int i = 0; i < ALCHEMY_GROUP_COUNT; ++i)
    {
        if (i != ALCHEMY_GROUP_RESULT && i != ALCHEMY_GROUP_ATTR)
            vecMerit.at(i) = vecOp.at(i)->GetItemMerit(pItem);
    }

    // The attributes: each 5-bit value of the variance (as a part of 31) weighs the attribute
    // merit in percent by the merit of group 3.
    float fWeight3 = vecMerit.at(ALCHEMY_GROUP_3);
    __int64 nVariance = vecOp.at(ALCHEMY_GROUP_ATTR)->GetValue(pItem);
    int nAttr = 0;
    for (int nShift = 0; nShift < ATTR_VALUE_END; nShift += ATTR_VALUE_BITS)
    {
        int nValue = (BYTE)(nVariance >> nShift) & 0x1F;
        float fRatio = (float)(nValue / ATTR_VALUE_MAX);
        if (fRatio != 0.0)
        {
            float fAttrMerit = vecOp.at(ALCHEMY_GROUP_ATTR)->GetMerit(nCategory, (BYTE)nAttr);
            vecMerit.at(ALCHEMY_GROUP_ATTR) =
                (float)(fRatio / 100.0 * fAttrMerit * fWeight3 + vecMerit.at(ALCHEMY_GROUP_ATTR));
        }
        ++nAttr;
    }

    // The magic parameters: the value of each in units of its maximum, times Param10 of the
    // option, weighed by the merit of group 4.
    float fMagParam = 0.0f;
    float fWeight4 = vecMerit.at(ALCHEMY_GROUP_MAGPARAM);
    BYTE byNum = GItem_GetRecord(pItem)->MagParamNum;
    if (byNum > ITEM_MAX_MAGPARAM)
    {
        LogPrintf(0x2000001, "Item's MagParamNum(%d) is out of range", byNum);
        BSAssertFail();
    }
    for (int i = 0; i < byNum; ++i)
    {
        WORD wID;
        WORD wHigh;
        DWORD dwValue;
        mfunc_desc* pDesc = GItem_GetMagParamAt(pItem, i, &wID, &wHigh, &dwValue);
        if (!pDesc)
            continue;
        if (!g_pGameReferenceData)
            BSAssertFail();
        // BUG(GS-730): the option of the parameter code is used without a NULL check.
        DWORD dwParam10 = GameReferenceData_GetMagicOptTables(g_pGameReferenceData)
                              ->FindMagicOptById(pDesc->m_dwCode)->dwParam10;
        DWORD dwMax = pDesc->GetMax();
        if (dwValue && dwMax && dwParam10)
        {
            DWORD dwUnits = dwParam10 * (dwValue / dwMax);
            fMagParam = (float)((double)dwUnits * fWeight4 + fMagParam);
        }
    }

    vecMerit.at(ALCHEMY_GROUP_RESULT) = vecMerit.at(1) + fMagParam + vecMerit.at(2) +
                                        vecMerit.at(6) * vecMerit.at(0);
    if (vecMerit.at(ALCHEMY_GROUP_RESULT) >= 255.0)
        BSAssertFail();
    return vecOp.at(ALCHEMY_GROUP_RESULT)->GetMerit(
        nCategory, (BYTE)(int)vecMerit.at(ALCHEMY_GROUP_RESULT));
}
