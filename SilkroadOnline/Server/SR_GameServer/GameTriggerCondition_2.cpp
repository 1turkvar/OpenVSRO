#include "SR_GameServer/GameTriggerCommon.h"
#include "SR_GameServer/GameTriggerAction.h"
#include "SR_GameServer/GameTriggerCondition_2.h"

#include <stdlib.h>

#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/PoolObject.h"
#include "BSLib/BSDebug.h"
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameReferenceData
#include "SR_GameServer/AIHive.h"             // AI::CAIHive, AI::AI_HIVE_SLOT
#include "SR_GameServer/EventArg.h"           // CGameWorldLayer, CGameWorldMgr::FindWorld
#include "SR_GameServer/Game.h"               // CGame::FindObject
#include "SR_GameServer/GameAI.h"             // CGameAI::FindHive
#include "SR_GameServer/GameExtern.h"         // GetSingleton_CGameAI
#include "SR_GameServer/GameWorld.h"          // CGameWorld::GetLayer
#include "SR_GameServer/GObjMob.h"            // CGObjMob::m_dw1D20
#include "SR_GameServer/GameEventArg.h"       // CGameEventArg::Read

namespace
{

// The string test of the triggers: CompareStringA(LOCALE_USER_DEFAULT, 0, ...) == CSTR_EQUAL
// with both lengths from lstrlenA (the second one is measured first).
BOOL TriggerString_Equals(const char* pszA, const char* pszB)
{
    int nLenB = lstrlenA(pszB);
    int nLenA = lstrlenA(pszA);
    return CompareStringA(LOCALE_USER_DEFAULT, 0, pszA, nLenA, pszB, nLenB) == CSTR_EQUAL;
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// CReferenceData (game server only)

// sub_68FD20
RefTriggerCommon* CReferenceData::FindTriggerCommon(int nID)
{
    RefTriggerCommonMap::iterator it = m_mapTriggerCommon.find(nID);
    if (it == m_mapTriggerCommon.end())
        return NULL;
    return it->second;
}

// sub_68FE60: the rows of the trigger ID (equal_range) in order.
RefTriggerVariable* CReferenceData::FindTriggerVariable(int nTriggerID, const std::string& strName)
{
    std::pair<RefTriggerVariableMap::iterator, RefTriggerVariableMap::iterator> range =
        m_mmapTriggerVariable.equal_range(nTriggerID);
    for (RefTriggerVariableMap::iterator it = range.first; it != range.second; ++it)
    {
        RefTriggerVariable* pVariable = it->second;
        if (TriggerString_Equals(pVariable->CodeName128.c_str(), strName.c_str()))
            return pVariable;
    }
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// The conditions (chunk 44)

// sub_6919E0 .. sub_691C10 (CGameTriggerCondition_*::Create)
#define GAME_TRIGGER_DEFINE_CREATE(Class)                                                   \
    Class* Class::Create()                                                                  \
    {                                                                                       \
        return PoolObject_Alloc<Class>();                                                   \
    }

GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_POSITION_EVENTZONE_IN)     // sub_6919E0
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_POSITION_EVENTZONE_OUT)    // sub_691A30
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_MONSTER_KILL)              // sub_691A80
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_MONSTER_HIVE_KILL)         // sub_691AD0
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_MONSTER_RARITY_KILL)       // sub_691B20
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_MONSTER_LEVEL_KILL)        // sub_691B70
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_VARIABLE_SINGLE)           // sub_691BC0
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_USER_LEVEL)                // sub_691C10

// Util_StrCompareLocale (0x426F30; defined in GObjPC_2.cpp): 0 when the strings are equal.
int Util_StrCompareLocale(const char* psz1, const char* psz2);

// sub_68FF30
CGameTriggerParam::CGameTriggerParam(const RefTriggerConditionParam& src)
{
    m_strName.assign(src.ValueCodeName128, 0, std::string::npos);
    m_strValue.assign(src.Value, 0, std::string::npos);
    m_strType.assign(src.Type, 0, std::string::npos);
}

// CGameTriggerCondition::vf01_wrap (0x6902B0): slot 1 of the three leaves with +0x7C.
#define GAME_TRIGGER_DEFINE_CLEAR_7C(Class)                                                 \
    void Class::Clear()                                                                     \
    {                                                                                       \
        CGameTriggerCondition::Clear();                                                     \
        m_dw7C = 0;                                                                         \
    }

GAME_TRIGGER_DEFINE_CLEAR_7C(CGameTriggerCondition_POSITION_EVENTZONE_IN)
GAME_TRIGGER_DEFINE_CLEAR_7C(CGameTriggerCondition_POSITION_EVENTZONE_OUT)
GAME_TRIGGER_DEFINE_CLEAR_7C(CGameTriggerCondition_MONSTER_KILL)

namespace
{

// The result text of OnTrue / OnFalse: "NEXT" (CompareStringA, the literal's length first),
// "RETURN_TRUE", "RETURN_FALSE" (Util_StrCompareLocale); 0 for another text.
DWORD TriggerCondition_ParseResult(const std::string& strText)
{
    if (TriggerScope_Equals(strText, "NEXT"))
        return GAME_TRIGGER_COND_NEXT;
    if (!Util_StrCompareLocale(strText.c_str(), "RETURN_TRUE"))
        return GAME_TRIGGER_COND_RETURN_TRUE;
    if (!Util_StrCompareLocale(strText.c_str(), "RETURN_FALSE"))
        return GAME_TRIGGER_COND_RETURN_FALSE;
    return 0;
}

}  // namespace

// CGameTriggerCondition::vf05: OnTrue is stored before OnFalse is parsed, so a bad OnFalse
// (asserted, 0) leaves OnTrue set.
int CGameTriggerCondition::Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger)
{
    if (!pRef || !pTrigger)
        return 0;
    const RefTriggerCommon* pCommon = reinterpret_cast<CReferenceData*>(
        GetSingleton_CGameReferenceData())->FindTriggerCommon(pRef->RefTriggerCommonID);
    if (!SetFromRef(pCommon))
        return 0;
    DWORD dwOnTrue = TriggerCondition_ParseResult(pRef->OnTrue);
    if (!dwOnTrue)
    {
        BSAssertFail();
        return 0;
    }
    m_dwOnTrue = dwOnTrue;
    DWORD dwOnFalse = TriggerCondition_ParseResult(pRef->OnFalse);
    if (!dwOnFalse)
    {
        BSAssertFail();
        return 0;
    }
    m_dwOnFalse = dwOnFalse;
    m_wSequence = (WORD)pRef->Sequence;
    m_strParamGroup.assign(pRef->ParamGroupCodeName128, 0, std::string::npos);
    m_pTrigger = pTrigger;
    return LoadParams(pRef->ParamGroupCodeName128) != 0;
}

// sub_6922E0: the range of the group in the multimap +0xC24 of the reference data (the end
// first: upper_bound, then lower_bound). A duplicate ValueCodeName128 keeps the first entry
// (the copy of the second leaks).
BOOL CGameTriggerCondition::LoadParams(const std::string& strGroup)
{
    CReferenceData::RefTriggerConditionParamMap& mmapParam = reinterpret_cast<CReferenceData*>(
        GetSingleton_CGameReferenceData())->m_mmapTriggerConditionParam;
    CReferenceData::RefTriggerConditionParamMap::iterator itEnd = mmapParam.upper_bound(strGroup);
    for (CReferenceData::RefTriggerConditionParamMap::iterator it = mmapParam.lower_bound(strGroup);
         it != itEnd; ++it)
    {
        const RefTriggerConditionParam* pRow = it->second;
        CGameTriggerParam* pParam = pRow ? new CGameTriggerParam(*pRow) : NULL;
        if (!pParam)
        {
            m_mapParam.clear();
            BSAssertFail();
            return FALSE;
        }
        m_mapParam.insert(GameTriggerParamMap::value_type(pParam->m_strName, pParam));
    }
    return TRUE;
}

// sub_691F30
BOOL CGameTriggerCondition::CompareSequence(const CGameTriggerCondition* pLeft,
                                            const CGameTriggerCondition* pRight)
{
    return pLeft->m_wSequence < pRight->m_wSequence;
}

// sub_691ED0: list::sort with the predicate (sub_699080 / sub_699350 are the STL sort / merge).
int CGameTriggerConditionComposite::AddCondition(CGameTriggerCondition* pCondition)
{
    if (!pCondition)
        return 0;
    m_listCondition.push_back(pCondition);
    m_listCondition.sort(CGameTriggerCondition::CompareSequence);
    return 1;
}

// sub_691C60: the switch over TID2 / TID3 of the common row (asm; the low bytes of the
// shorts). The common row is not checked for NULL.
CGameTriggerCondition* CGameTriggerCondition::Create(const RefTriggerCondition* pRef,
                                                     CGameTrigger* pTrigger)
{
    if (!pRef || !pTrigger)
        return NULL;
    const RefTriggerCommon* pCommon = reinterpret_cast<CReferenceData*>(
        GetSingleton_CGameReferenceData())->FindTriggerCommon(pRef->RefTriggerCommonID);
    BYTE byTID1 = (BYTE)pCommon->TID1;
    BYTE byTID2 = (BYTE)pCommon->TID2;
    BYTE byTID3 = (BYTE)pCommon->TID3;
    CGameTriggerCondition* pCondition = NULL;
    BOOL bKnown = FALSE;
    if (byTID1 == 2)
    {
        bKnown = TRUE;
        if (byTID2 == 1 && byTID3 == 1)
            pCondition = CGameTriggerCondition_POSITION_EVENTZONE_IN::Create();
        else if (byTID2 == 1 && byTID3 == 2)
            pCondition = CGameTriggerCondition_POSITION_EVENTZONE_OUT::Create();
        else if (byTID2 == 2 && byTID3 == 1)
            pCondition = CGameTriggerCondition_MONSTER_KILL::Create();
        else if (byTID2 == 2 && byTID3 == 2)
            pCondition = CGameTriggerCondition_MONSTER_HIVE_KILL::Create();
        else if (byTID2 == 2 && byTID3 == 3)
            pCondition = CGameTriggerCondition_MONSTER_RARITY_KILL::Create();
        else if (byTID2 == 2 && byTID3 == 4)
            pCondition = CGameTriggerCondition_MONSTER_LEVEL_KILL::Create();
        else if (byTID2 == 3 && byTID3 == 1)
            pCondition = CGameTriggerCondition_VARIABLE_SINGLE::Create();
        else if (byTID2 == 4 && byTID3 == 1)
            pCondition = CGameTriggerCondition_USER_LEVEL::Create();
        else
            bKnown = FALSE;
    }
    if (!bKnown)
    {
        BSAssertFail();
        return NULL;
    }
    if (!pCondition || pCondition->Init(pRef, pTrigger) != 1)
        return NULL;
    return pCondition;
}

// ---------------------------------------------------------------------------------------------
// CGameTriggerCondition_USER_LEVEL (chunk 62)

// CGameTriggerCondition_USER_LEVEL::ctor
CGameTriggerCondition_USER_LEVEL::CGameTriggerCondition_USER_LEVEL()
{
    CGameTriggerCondition::Clear();
    m_str7C.clear();
    m_dw98 = 0;
}

// CGameTriggerCondition_USER_LEVEL::dtor
CGameTriggerCondition_USER_LEVEL::~CGameTriggerCondition_USER_LEVEL()
{
    CGameTriggerCondition::Clear();
    m_str7C.clear();
    m_dw98 = 0;
}

// CGameTriggerCondition_USER_LEVEL::vf01
void CGameTriggerCondition_USER_LEVEL::Clear()
{
    CGameTriggerCondition::Clear();
    m_str7C.clear();
    m_dw98 = 0;
}

// CGameTriggerCondition_USER_LEVEL::vf04
void CGameTriggerCondition_USER_LEVEL::Release()
{
    PoolObject_Release(this, "CGameTriggerCondition_USER_LEVEL");
}

// ---------------------------------------------------------------------------------------------
// CGameTriggerCondition_MONSTER_HIVE_KILL / _MONSTER_RARITY_KILL (chunk 70; slot 5 chunk 111)

namespace
{

// The event 1-4-1 (a monster was killed): the three type bytes.
inline bool TriggerEvent_IsMonsterKill(const DWORD* pdwType)
{
    const BYTE* pbyType = (const BYTE*)pdwType;
    return pbyType[0] == 1 && pbyType[1] == 4 && pbyType[2] == 1;
}

}  // namespace

// CGameTriggerCondition_MONSTER_HIVE_KILL::ctor
CGameTriggerCondition_MONSTER_HIVE_KILL::CGameTriggerCondition_MONSTER_HIVE_KILL()
{
    CGameTriggerCondition::Clear();
    m_pHive = NULL;
    m_pSlot = NULL;
    m_dwHiveID = 0;
    m_dwMaxCount = 0;
}

// sub_690910
CGameTriggerCondition_MONSTER_HIVE_KILL::~CGameTriggerCondition_MONSTER_HIVE_KILL()
{
    CGameTriggerCondition::Clear();
    m_pHive = NULL;
    m_pSlot = NULL;
    m_dwHiveID = 0;
    m_dwMaxCount = 0;
}

// CGameTriggerCondition_MONSTER_HIVE_KILL::vf01
void CGameTriggerCondition_MONSTER_HIVE_KILL::Clear()
{
    CGameTriggerCondition::Clear();
    m_pHive = NULL;
    m_pSlot = NULL;
    m_dwHiveID = 0;
    m_dwMaxCount = 0;
}

// CGameTriggerCondition_MONSTER_HIVE_KILL::vf03
DWORD CGameTriggerCondition_MONSTER_HIVE_KILL::Test(const DWORD* pdwType, CGameEventArg* pArg)
{
    if (!TriggerEvent_IsMonsterKill(pdwType))
        return m_dwOnFalse;
    WORD awWorldLayer[2] = { 1, 1 };
    pArg->Read(awWorldLayer, 4);
    DWORD dwGameID;
    pArg->Read(&dwGameID, 4);
    pArg->Read(&dwGameID, 4);
    CGObj* pObj = GetSingleton_CGame()->FindObject(dwGameID);
    if (!pObj || !pObj->IsMonster() || ((CGObjMob*)pObj)->m_dw1D20 != m_dwHiveID)
        return m_dwOnFalse;
    // BUG(GS-2591): the slot of the first counted kill's layer is kept for good; kills in other
    // layers count there, and the pointer into the layer's vector is never refreshed.
    if (!m_pSlot)
    {
        WORD wWorldID = awWorldLayer[0];
        m_pHive = GetSingleton_CGameAI()->FindHive(wWorldID, m_dwHiveID);
        CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(wWorldID);
        if (!m_pHive || !pWorld)
            return m_dwOnFalse;
        CGameWorldLayer* pLayer = pWorld->GetLayer(awWorldLayer[1]);
        if (!pLayer)
            return m_dwOnFalse;
        m_pSlot = &pLayer->m_vecHiveSlot.at(m_pHive->m_dwIndex);
        if (!m_pSlot)
            return m_dwOnFalse;
        m_dwMaxCount = m_pHive->GetNestMaxTotalCount();
    }
    if (++m_pSlot->dw34 < m_dwMaxCount)
        return m_dwOnFalse;
    return m_dwOnTrue;
}

// CGameTriggerCondition_MONSTER_HIVE_KILL::vf04
void CGameTriggerCondition_MONSTER_HIVE_KILL::Release()
{
    PoolObject_Release(this, "CGameTriggerCondition_MONSTER_HIVE_KILL");
}

// CGameTriggerCondition_MONSTER_RARITY_KILL::ctor
CGameTriggerCondition_MONSTER_RARITY_KILL::CGameTriggerCondition_MONSTER_RARITY_KILL()
{
    CGameTriggerCondition::Clear();
    m_byRarity = 0xFF;
}

// sub_690C60
CGameTriggerCondition_MONSTER_RARITY_KILL::~CGameTriggerCondition_MONSTER_RARITY_KILL()
{
    CGameTriggerCondition::Clear();
    m_byRarity = 0xFF;
}

// CGameTriggerCondition_MONSTER_RARITY_KILL::vf01
void CGameTriggerCondition_MONSTER_RARITY_KILL::Clear()
{
    CGameTriggerCondition::Clear();
    m_byRarity = 0xFF;
}

// CGameTriggerCondition_MONSTER_RARITY_KILL::vf03: the BYTE read replaces only the low byte of
// the local.
DWORD CGameTriggerCondition_MONSTER_RARITY_KILL::Test(const DWORD* pdwType, CGameEventArg* pArg)
{
    if (!TriggerEvent_IsMonsterKill(pdwType))
        return m_dwOnFalse;
    DWORD dwValue = 0x00010001;
    pArg->Read(&dwValue, 4);
    pArg->Read(&dwValue, 4);
    pArg->Read(&dwValue, 4);
    pArg->Read(&dwValue, 1);
    if (m_byRarity == (BYTE)dwValue)
        return m_dwOnTrue;
    return m_dwOnFalse;
}

// CGameTriggerCondition_MONSTER_RARITY_KILL::vf04
void CGameTriggerCondition_MONSTER_RARITY_KILL::Release()
{
    PoolObject_Release(this, "CGameTriggerCondition_MONSTER_RARITY_KILL");
}
