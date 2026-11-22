#include "SR_GameServer/GObjNPCNPC.h"

#include <stdlib.h>
#include <string.h>
#include <string>

#include "BSLib/BSDebug.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/ShardDB.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/GObjPoolT.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/MapFind.h"

// 0xCD3540: the pool of the town NPCs (the dynamic initializer calls the constructor sub_4C9A50
// with an empty init member pointer; the name is set by sub_4CA360; destroyed by sub_4C9B20).
CChunkAllocatorST<CGObjNPCNPC> CGObjNPCNPC::s_Pool(NULL, 0, 500, "CGObjNPCNPC");

// sub_4C5DC0 (GObjFactory_NewObject): an NPC of the pool, reset and marked as alive.
CGObj* GObjPool_New1_2_2()
{
    return GObjPool_New(CGObjNPCNPC::s_Pool);
}

namespace
{
    // The reference object of the record (record +0x18).
    inline const BYTE* NPCNPC_GetRef(CGObj* pObj)
    {
        return *(const BYTE**)((const BYTE*)pObj->m_pRecord + 0x18);
    }

    // CompareStringA (LOCALE_USER_DEFAULT, NORM_IGNORECASE | SORT_STRINGSORT) == CSTR_EQUAL.
    inline BOOL NPCNPC_IsSameName(const char* psz, const char* pszName)
    {
        return CompareStringA(0x400, 0x10001, psz, lstrlenA(psz), pszName,
                              lstrlenA(pszName)) == CSTR_EQUAL;
    }

    // The interactions slot 212 adds by the code name: when the code name contains one of the
    // names (strstr), the kinds are added in order (slot 89). The rules run in this order.
    struct NPCNPC_INTERACTION_RULE
    {
        const char* const*  ppszNames;
        int                 nNames;
        BYTE                abyKind[2];
        int                 nKinds;
    };

    const char* const s_apszWarehouse[] = { "WAREHOUSE", "warehouse", "NPC_SD_M_AREA_WAREHOUSE",
                                            "NPC_SD_T_AREA_WAREHOUSE2" };
    const char* const s_apszSmithArmor[] = {
        "NPC_CH_SMITH", "NPC_CH_ARMOR", "NPC_WC_SMITH", "NPC_WC_ARMOR", "NPC_KT_SMITH",
        "NPC_KT_ARMOR", "NPC_EU_SMITH", "NPC_EU_ARMOR", "NPC_CA_SMITH", "NPC_CA_ARMOR",
        "NPC_SD_M_AREA_SMITH", "NPC_SD_M_AREA_ARMOR", "NPC_SD_T_AREA_SMITH", "NPC_SD_T_AREA_ARMOR" };
    const char* const s_apszSmith[] = {
        "NPC_CH_SMITH", "NPC_WC_SMITH", "NPC_KT_SMITH", "NPC_EU_SMITH", "NPC_CA_SMITH",
        "NPC_SD_M_AREA_SMITH", "NPC_SD_T_AREA_SMITH" };
    const char* const s_apszHorse[] = {
        "NPC_CH_HORSE", "NPC_WC_HORSE", "NPC_KT_HORSE", "NPC_EU_HORSE", "NPC_CA_HORSE",
        "NPC_SD_M_AREA_HORSE" };
    const char* const s_apszGuild[] = {
        "NPC_CH_GENARAL_SP", "NPC_WC_GUILD", "NPC_KT_GUILD", "NPC_EU_GUILD", "NPC_CA_GUILD",
        "NPC_SD_M_AREA_GUILD", "NPC_SD_T_AREA_GUILD2" };
    const char* const s_apszSoldier[] = { "NPC_CH_SOLDIER_EM1", "NPC_EU_ADVICE3" };
    const char* const s_apszThiefBuy[] = { "NPC_TD_THIEF_BUY" };
    const char* const s_apszMinister[] = { "NPC_CH_GENARAL_SW", "NPC_WC_GENARAL_SW",
                                           "NPC_KT_MINISTER" };
    const char* const s_apszMerchant[] = {
        "NPC_CH_DOCTOR", "NPC_WC_DOCTOR", "NPC_KT_DESIGNER", "NPC_EU_MERCHANT", "NPC_CA_MERCHANT",
        "NPC_SD_M_AREA_MERCHANT" };
    const char* const s_apszHunter[] = {
        "NPC_CH_GENARAL_SW", "NPC_WC_GENARAL_SW", "NPC_KT_MINISTER", "NPC_EU_HUNTER",
        "NPC_CA_HUNTER", "NPC_SD_M_AREA_HUNTER" };
    const char* const s_apszThiefSell[] = { "NPC_TD_THIEF_SELL", "NPC_SD_T_AREA_THIEF" };
    const char* const s_apszSpecial[] = {
        "NPC_CH_SPECIAL2", "NPC_WC_SPECIAL2", "NPC_TK_SPECIAL", "NPC_RM_SPECIAL", "NPC_EU_SPECIAL",
        "NPC_CA_SPECIAL", "NPC_SD_M_AREA_SPECIAL", "NPC_SD_M_AREA_SPECIAL2",
        "NPC_SD_M_AREA_SPECIAL3" };
    const char* const s_apszOfficial[] = {
        "NPC_CH_FORTRESS_OFFICIAL", "NPC_WC_FORTRESS_OFFICIAL", "NPC_KT_FORTRESS_OFFICIAL",
        "NPC_EU_FORTRESS_OFFICIAL", "NPC_CA_FORTRESS_OFFICIAL" };
    const char* const s_apszManager[] = {
        "NPC_CH_FORTRESS_MANAGER1", "NPC_CH_FORTRESS_MANAGER2", "NPC_WC_FORTRESS_MANAGER1",
        "NPC_WC_FORTRESS_MANAGER2", "NPC_KT_FORTRESS_MANAGER", "NPC_EU_FORTRESS_MANAGER",
        "NPC_CA_FORTRESS_MANAGER1", "NPC_CA_FORTRESS_MANAGER2" };
    const char* const s_apszBattleAide[] = {
        "NPC_CH_FORTRESS_BATTLEAIDE1", "NPC_CH_FORTRESS_BATTLEAIDE2",
        "NPC_WC_FORTRESS_BATTLEAIDE1", "NPC_WC_FORTRESS_BATTLEAIDE2",
        "NPC_KT_FORTRESS_BATTLEAIDE", "NPC_EU_FORTRESS_BATTLEAIDE",
        "NPC_CA_FORTRESS_BATTLEAIDE1", "NPC_CA_FORTRESS_BATTLEAIDE2" };
    const char* const s_apszFortressSmith[] = {
        "NPC_CH_FORTRESS_SMITH1", "NPC_CH_FORTRESS_SMITH2", "NPC_WC_FORTRESS_SMITH1",
        "NPC_WC_FORTRESS_SMITH2", "NPC_KT_FORTRESS_SMITH", "NPC_EU_FORTRESS_SMITH",
        "NPC_CA_FORTRESS_SMITH1", "NPC_CA_FORTRESS_SMITH2" };
    const char* const s_apszTrainer[] = {
        "NPC_CH_FORTRESS_TRAINER1", "NPC_CH_FORTRESS_TRAINER2", "NPC_WC_FORTRESS_TRAINER1",
        "NPC_WC_FORTRESS_TRAINER2", "NPC_KT_FORTRESS_TRAINER", "NPC_EU_FORTRESS_TRAINER",
        "NPC_CA_FORTRESS_TRAINER1", "NPC_CA_FORTRESS_TRAINER2" };
    const char* const s_apszPulley[] = {
        "STRUCTURE_GATE_PULLEY_JA_01", "STRUCTURE_GATE_PULLEY_JA_02",
        "STRUCTURE_GATE_PULLEY_JA_03", "STRUCTURE_GATE_PULLEY_BJ_01",
        "STRUCTURE_GATE_PULLEY_BJ_02", "STRUCTURE_GATE_PULLEY_HT_01",
        "STRUCTURE_GATE_PULLEY_HT_02", "STRUCTURE_GATE_PULLEY_HT_03" };
    const char* const s_apszAgent[] = { "NPC_SD_THIEF_AGENT_CHANGER", "NPC_SD_GUILD_AGENT",
                                        "NPC_SD_GUILD_AGENT2", "NPC_SD_GUILD_AGENT3" };

#define NPCNPC_RULE1(names, k1)     { names, _countof(names), { k1, 0 }, 1 }
#define NPCNPC_RULE2(names, k1, k2) { names, _countof(names), { k1, k2 }, 2 }

    // The rules before the agents (0x4C6501 .. 0x4C6D5D).
    const NPCNPC_INTERACTION_RULE s_aRuleFirst[] =
    {
        NPCNPC_RULE2(s_apszWarehouse, 3, 1),
        NPCNPC_RULE1(s_apszSmithArmor, 4),
        NPCNPC_RULE1(s_apszSmith, 0x20),
        NPCNPC_RULE2(s_apszHorse, 1, 0x0B),
        NPCNPC_RULE2(s_apszGuild, 0x0F, 1),
        NPCNPC_RULE1(s_apszSoldier, 0x1E),
        NPCNPC_RULE2(s_apszThiefBuy, 0x0C, 0x0D),
        NPCNPC_RULE1(s_apszMinister, 0x0E),
        NPCNPC_RULE1(s_apszMerchant, 0x14),
        NPCNPC_RULE1(s_apszHunter, 0x16),
        NPCNPC_RULE1(s_apszThiefSell, 0x15),
    };
    // The rules after the agents (0x4C6E0B .. 0x4C75B1).
    const NPCNPC_INTERACTION_RULE s_aRuleSecond[] =
    {
        NPCNPC_RULE1(s_apszSpecial, 0x0C),
        NPCNPC_RULE2(s_apszOfficial, 0x18, 1),
        NPCNPC_RULE1(s_apszManager, 0x17),
        NPCNPC_RULE2(s_apszBattleAide, 0x19, 1),
        NPCNPC_RULE2(s_apszFortressSmith, 0x1A, 4),
        NPCNPC_RULE1(s_apszTrainer, 0x1B),
        NPCNPC_RULE1(s_apszPulley, 0x1F),
    };

#undef NPCNPC_RULE1
#undef NPCNPC_RULE2

    BOOL NPCNPC_ContainsAny(const char* pszCode, const char* const* ppszNames, int nNames)
    {
        for (int i = 0; i < nNames; ++i)
        {
            if (strstr(pszCode, ppszNames[i]))
                return TRUE;
        }
        return FALSE;
    }

    void NPCNPC_ApplyRules(CGObjNPCNPC* pNPC, const char* pszCode,
                           const NPCNPC_INTERACTION_RULE* pRules, int nRules)
    {
        for (int i = 0; i < nRules; ++i)
        {
            const NPCNPC_INTERACTION_RULE& rule = pRules[i];
            if (!NPCNPC_ContainsAny(pszCode, rule.ppszNames, rule.nNames))
                continue;
            for (int k = 0; k < rule.nKinds; ++k)
                pNPC->AddAvailableInteraction(rule.abyKind[k]);
        }
    }
}

void CGObjNPCNPC::Reset()
{
    CGObjNPC::Reset();                                                  // sub_4C3600
    m_setInteraction.clear();
    m_pShop = NULL;
}

BOOL CGObjNPCNPC::SetTalkMenuTitle(DWORD dwTitle)
{
    if (!dwTitle)
    {
        BSAssertFail();
        return 0;
    }
    m_dwTalkMenuTitle = dwTitle;
    return dwTitle;
}

BOOL CGObjNPCNPC::RegisterTalkMenuItem(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3)
{
    if (!dwArg1)
        BSAssertFail();
    GOBJ_TALK_MENU_ITEM item;
    item.adw[0] = dwArg1;
    item.adw[1] = dwArg2;
    item.adw[2] = dwArg3;
    m_vecTalkMenu.push_back(item);                                      // sub_4C99A0
    // The original returns eax of the push_back helper (an address, never 0).
    return TRUE;
}

int CGObjNPCNPC::IsFirstTalkMenuEnable()
{
    if (m_dwTalkMenuTitle && !m_vecTalkMenu.empty())
        return 1;
    return 0;
}

void CGObjNPCNPC::Update(float fElapsed)
{
    CGObj::Update(fElapsed);
}

BOOL CGObjNPCNPC::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                             DWORD dwArg4, DWORD dwArg5)
{
    if (!CGObjNPC::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5) || !InitShop())
        return 0;
    InitParams();                                                       // slot 345
    PostInitialize();                                                   // slot 215

    // The interactions of the reference object (the set +0x90, when +0x190 is set).
    const BYTE* pRef = NPCNPC_GetRef(this);
    if (*(const DWORD*)(pRef + 0x190))
    {
        const std::set<BYTE>& setKind = *(const std::set<BYTE>*)(pRef + 0x90);
        for (std::set<BYTE>::const_iterator it = setKind.begin(); it != setKind.end(); ++it)
        {
            if (!HasAvailableInteraction(*it))
                m_setInteraction.insert(*it);                           // sub_486FE0
        }
    }

    if (!g_pMainProcess)
        BSAssertFail();
    BYTE byTeenage = g_pMainProcess->m_ShardInfo.bTeenage;              // +0x42404

    const char* pszCodeName = GetCodeName();
    std::string strCode(pszCodeName, strlen(pszCodeName));
    const char* pszCode = strCode.c_str();

    NPCNPC_ApplyRules(this, pszCode, s_aRuleFirst, _countof(s_aRuleFirst));
    if (NPCNPC_ContainsAny(pszCode, s_apszAgent, _countof(s_apszAgent)) && byTeenage == 1)
        SetBodyMode(4, 0xFF, 0.0f, 0);
    NPCNPC_ApplyRules(this, pszCode, s_aRuleSecond, _countof(s_aRuleSecond));

    if (strstr(pszCode, "NPC_BATTLE_ARENA_MANAGER"))
        AddAvailableInteraction(0x21);
    else if (strstr(pszCode, "NPC_BATTLE_ARENA_EXCHANGER"))
        AddAvailableInteraction(0x22);
    if (strstr(pszCode, "NPC_OPEN_MARKET_JUEL"))
        AddAvailableInteraction(0x23);
    if (strstr(pszCode, "NPC_FWORLD_RECALL_PARTY"))
        AddAvailableInteraction(0x27);
    if (strstr(pszCode, "NPC_INS_EXIT_TELEPORT"))
        AddAvailableInteraction(0x29);
    if (NPCNPC_IsSameName(pszCode, "NPC_SIEGE_DUNGEON_TELEPORT"))
        AddAvailableInteraction(0x28);

    if (byTeenage)
    {
        LogPrintf(0x1000000, "%s", strCode.c_str());
        if (!_stricmp(strCode.c_str(), "NPC_CH_GACHA_MACHINE")
            || !_stricmp(strCode.c_str(), "NPC_CH_GACHA_OPERATOR"))
            SetBodyMode(4, 0xFF, 0.0f, 0);

        // A link of the reference object to "GATE_TD" removes interaction 8.
        const BYTE* pLinks = *(const BYTE* const*)(pRef + 0x190);
        if (pLinks)
        {
            const std::vector<const BYTE*>& vecLink =
                *(const std::vector<const BYTE*>*)(pLinks + 0x38);
            int nCount = (int)vecLink.size();
            for (int i = 0; i < nCount; ++i)
            {
                const BYTE* pLink = vecLink[i];
                if (!pLink)
                    continue;
                const BYTE* pTarget = *(const BYTE* const*)pLink;
                if (!pTarget)
                    continue;
                const std::string& strName = *(const std::string*)(pTarget + 4);
                if (NPCNPC_IsSameName(strName.c_str(), "GATE_TD"))
                {
                    RemoveAvailableInteraction(8);
                    break;
                }
            }
        }
    }
    else
    {
        if (!g_pGameReferenceData)
            BSAssertFail();
        const RefGachaNpcMapData* pEntry = MapFindValue(
            ((CReferenceData*)g_pGameReferenceData)->m_mapGachaNpcMap,
            (DWORD)GetRefObjID());                                      // sub_4CCB70
        if (pEntry && pEntry->Service)
            AddAvailableInteraction(0x11);
        if (strstr(strCode.c_str(), "NPC_CH_GACHA_OPERATOR"))
            AddAvailableInteraction(0x12);
    }
    return 1;
}

void CGObjNPCNPC::FreeToPool(CGObj** ppObj)
{
    GObjPool_Delete(s_Pool, ppObj, "CGObjNPCNPC");
}

void CGObjNPCNPC::Release()
{
    for (size_t i = 0; i < m_vecStorage.size(); ++i)
        m_vecStorage[i].Clear();                                        // sub_4B75D0
    m_vecStorage.erase(m_vecStorage.begin(), m_vecStorage.end());

    for (NPCCharDataHashMap::iterator it = m_hashCharData.begin(); it != m_hashCharData.end();
         ++it)
        CharDataVector_Release(&it->second);                            // sub_431420
    m_hashCharData.clear();

    // The quotation rows go back to instance table 9.
    if (!g_pShardDB)
        BSAssertFail();
    CDBTable* pTable = g_pShardDB->GetTable(9);
    if (pTable && !m_mapQuotation.empty())
    {
        for (NPCQuotationMap::iterator it = m_mapQuotation.begin(); it != m_mapQuotation.end();
             ++it)
        {
            if (!it->second.pRecord)
                BSAssertFail();
            DBTable_ReleaseRecord(pTable, it->second.pRecord);          // sub_972210
        }
        m_mapQuotation.clear();
    }
    CGObjNPC::Release();
}

void CGObjNPCNPC::WriteToStream(CByteStream* pStream, int nMode)
{
    CGObjNPC::WriteToStream(pStream, nMode);
}

void CGObjNPCNPC::WriteVitalInfo(BYTE byMode, CMsg* pMsg)
{
    BYTE byValue = 0;
    pMsg->WriteBytes(&byValue, 1);
}

void CGObjNPCNPC::OnTalkStart(CGObj* pTalker)
{
    if (!IsFirstTalkMenuEnable())
        return;
    std::set<BYTE>::iterator it = m_setInteractionPerGObj.find(2);
    if (it != m_setInteractionPerGObj.end() && !pTalker->IsFirstTalkMenuEnable())
        m_setInteractionPerGObj.erase(it);                              // sub_488650
}

// GObjChar.h's wrapper of slot 400 (CGObjChar::vf227).
void GObjNPC_Slot400(CGObjChar* pNPC, CGObjChar* pPC)
{
    static_cast<CGObjNPCNPC*>(pNPC)->OnTalkStart(pPC);
}

BOOL CGObjNPCNPC::InitShop()
{
    if (!g_pGameReferenceData)
        BSAssertFail();
    const BYTE* pShopRef = GameReferenceData_FindSilkmallEntryByNPC(g_pGameReferenceData,
                                                                    GetRefObjID());
    if (!pShopRef)
        return 1;
    if (m_pShop)
        BSAssertFail();
    if (!g_pSilkmall)
        BSAssertFail();
    m_pShop = Silkmall_AddItem(g_pSilkmall, pShopRef);                  // sub_411BC0
    if (!m_pShop)
    {
        BSAssertFail();
        return 0;
    }
    *(CGObjNPCNPC**)((BYTE*)m_pShop + 0x30) = this;
    AddAvailableInteraction(1);
    DWORD dwKey = 0x46C;
    if (SilkmallItem_HasChild(m_pShop, &dwKey))
    {
        AddAvailableInteraction(0x0C);
        LoadQuotations();                                               // sub_4C8220
    }
    return 1;
}
