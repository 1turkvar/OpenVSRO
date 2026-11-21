#include "GameServer/GObjPC.h"

#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/DateTimeUtil.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RecordT.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "GameServer/AlchemyMeritOp.h"     // GObjPC_CreateAlchemyMeritOps / _Delete..
#include "GameServer/CharData.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GItem.h"
#include "GameServer/GItemExpendable.h"
#include "GameServer/GObjPCProvidedA.h"
#include "GameServer/GObjPCState.h"
#include "GameServer/GObjPC_Calls.h"       // GObjPC_ClearTalkMenu
#include "GameServer/GObjPC_Token.h"       // GObjPC_ReleaseTokens
#include "GameServer/GStorageOP.h"
#include "GameServer/OpenMarket.h"

// GObjPC_Life.cpp: the life cycle of a player object: the destructor, slot 0 (Reset), slot 212
// (Initialize, the creation from the character data), slot 214 (Release), the inventories
// (slots 349 / 352) and the helpers the creation calls.

namespace
{

inline CInstancePC* PCRecord(CInstanceObj* pRecord)
{
    return (CInstancePC*)pRecord;
}

// The binding option operators of CGObjChar (+0x1C78 ..): slot 0 takes the owner.
// Provided by the binding option part (its class replaces this view).
class IBindingOptionOPView
{
public:
    virtual void Init(CGObjPC* pOwner) = 0;                                 // 0
};

// The shard database slot of CInstanceChestInfo.
const int SHARDDB_SLOT_CHEST_INFO = 0x2F;

// The share of the maximum HP / MP an empty record starts with (dbl_B460F0: 0.4f as a double).
const double EMPTY_RECORD_HPMP_RATE = (double)0.4f;

} // namespace

// ---------------------------------------------------------------------------------------------
// Construction and destruction

// CGObjPC::dtor (0x4DE770): the members in reverse order (the compiler's code).
CGObjPC::~CGObjPC()
{
}

// sub_4DE9B0 (slot 0): CGObjChar::Reset, then every member of the player back to its start
// value; the interaction 5 is added and both chests are owned by the player again.
void CGObjPC::Reset()
{
    CGObjChar::Reset();
    m_nChestGold = 0;
    m_dw1CB0 = 0;
    AddAvailableInteraction(5);
    m_fExpRate = 1.0f;
    *(BYTE*)&m_dw1CB4 = 0;
    m_fSpRate = 1.0f;
    m_pParty = NULL;
    m_pGuildMember = NULL;
    m_dwTradeID = 0;
    m_pStall = NULL;
    m_dw1CC8 = 0;
    m_pTrainingCamp = NULL;
    m_dwPartyMatchingID = 0;
    m_dwLostExp = 0;
    m_nLockCount = 0;
    // The block +0x2018 is packed: a BYTE, DWORDs at +01 / +05, then +0C / +10 / +14.
    BYTE* p2018 = (BYTE*)m_adw2018;
    *(DWORD*)(p2018 + 0x05) = 0;
    *(DWORD*)(p2018 + 0x01) = 0;
    p2018[0] = 0;
    *(DWORD*)(p2018 + 0x0C) = 0;
    *(DWORD*)(p2018 + 0x10) = 0;
    m_dw22A0 = 0;
    m_dw1CD4 = 0;
    *(DWORD*)(p2018 + 0x14) = 0;
    m_dw203C = 0;
    m_dw2178 = 0;
    m_dw217C = 0;
    m_dw2180 = 0;
    m_dw2184 = 0;
    m_map2030.clear();
    m_StorageUpdate.Reset();
    m_adw2188[0] = 0;
    m_adw2188[1] = 0;
    m_adw2188[2] = 0;
    m_Transform.fWalkSpeed = 0.0f;
    m_Transform.fRunSpeed = 0.0f;
    m_Transform.pRefObj = NULL;
    m_Transform.bFixedSpeed = 0;
    m_Transform.by05 = 0;
    for (int i = 0; i < 9; ++i)
        m_Transform.adwItem[i] = 0;
    m_dw2300 = 0;
    memset(m_StateBlock.ab00, 0, sizeof(m_StateBlock.ab00));
    m_StateBlock.dw08 = 0;
    m_StateBlock.ab0C[0] = 0;
    m_StateBlock.ab0C[1] = 0;
    m_StateBlock.ab0C[2] = 0;
    m_StateBlock.ab0C[3] = 4;
    m_StateBlock.ab0C[4] = 0;
    m_StateBlock.ab0C[5] = 0;
    m_StateBlock.ab0C[6] = 0;
    m_StateBlock.ab0C[7] = 0;
    m_StateBlock.ab0C[8] = 0;
    m_dw21D4 = 0;
    m_bTalking = 0;
    m_vec2200.clear();
    m_fDropRate = 0.0f;
    m_dw229C = 0;
    m_BuyBackList.Clear();
    m_pRecord21D8 = NULL;
    m_byFreeBattleTeam = 0;
    m_Chest.m_pOwner = this;
    m_GuildChest.m_pOwner = this;
}

// CGObjPC::vf214 (0x4DEC10): every member block lets its content go (the COS, the potions, the
// chest, quests, spots, timed jobs, the static avatar, the chat limiter, the trijob, the guild
// chest, the look, the make-stuff block, the client config, the whispers, the buy-back list ..).
// The chest info record goes back to its table (a missing table is logged), then
// CGObjChar::Release.
void CGObjPC::Release()
{
    m_COSManager.Release();
    m_PotionRecovery.Clear();
    m_Chest.Clear();
    QuestManager_Clear(&m_QuestManager);
    SpotManager_Clear(&m_SpotManager);
    TimedJobMgr_Clear(&m_TimedJobMgr);
    m_StaticAvatar.Release();

    m_ChatLimiter.by00 = 0;
    for (int i = 0; i < 2; ++i)
    {
        (&m_ChatLimiter.dwFirstShort)[i] = 0;
        (&m_ChatLimiter.byShortCount)[i] = 0;
    }
    m_ChatLimiter.dwBlockedUntil = 0;

    TrijobBlock_Release(&m_Trijob);
    m_GuildChest.Clear();
    m_nGuildChestGold = 0;
    GObjPC_ClearTalkMenu(this);

    m_Transform.fWalkSpeed = 0.0f;
    m_Transform.fRunSpeed = 0.0f;
    m_Transform.pRefObj = NULL;
    m_Transform.bFixedSpeed = 0;
    m_Transform.by05 = 0;
    for (int i = 0; i < 9; ++i)
        m_Transform.adwItem[i] = 0;

    m_vec21F0.clear();
    m_vec2200.clear();
    m_MakeStuff.Reset();
    m_ClientConfig.ReleaseRecords();
    Block1F40_Clear(&m_Block1F40);
    m_WhisperMgr.Release();
    m_BuyBackList.Clear();
    m_fDropRate = 0.0f;
    m_dw229C = 0;

    if (m_pRecord21D8)
    {
        if (!g_pShardDB)
            BSAssertFail();
        CDBTable* pTable = g_pShardDB->GetTable(SHARDDB_SLOT_CHEST_INFO);
        if (pTable)
            DBTable_ReleaseRecord(pTable, m_pRecord21D8);
        else
            LogPrintf(0x2000000,
                      "Can't find ChestInfo's OwnerTable to delete(PermanentData is not NULL)!");
        m_pRecord21D8 = NULL;
    }

    GObjPC_ReleaseTokens(this);
    GObjPC_DeleteAlchemyMeritOps(this);
    m_OpenMarketAgent.Clear();
    CollectionBook_Release(&m_Block22C0);
    CGObjChar::Release();
}

// ---------------------------------------------------------------------------------------------
// Creation

// CGObjPC::vf212 (0x4E0DC0): the character object from the record and the loaded data
// (dwArg4: the message of the world entry, dwArg5: the PCData). A negative experience offset is
// logged and set to 0. Every member block takes its records; the world records go to the world
// context; the position is read from the message; the inventories are checked (a failure
// disconnects the player, reason 4). The chest info record is taken from the data. FALSE on any
// failure.
BOOL CGObjPC::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                         DWORD dwArg4, DWORD dwArg5)
{
    CMsg* pMsg = (CMsg*)dwArg4;
    PCData* pData = (PCData*)dwArg5;

    if (!CGObjChar::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5))
        return FALSE;

    CInstancePC* pPCRecord = PCRecord(m_pRecord);
    if (pPCRecord->ExpOffset < 0)
    {
        LogPrintf(0x1000000,
                  "%s: PC::Create() ExpOffset is minus!!!!: ExpOffset: %I64d [CurLvl: %d, MaxLvl: "
                  "%d]",
                  GetCharName(), pPCRecord->ExpOffset, (int)pPCRecord->CurLevel,
                  (int)pPCRecord->MaxLevel);
        PCRecord(m_pRecord)->SetColumn(&InstancePCData::ExpOffset, 0);      // group 2
    }

    if (!SkillBlock_LoadPCSkills(&pData->m_listSkill, &m_SkillBlock, this,
                                 &pData->m_listSkillMastery))
        return FALSE;
    ReadMoveState(pMsg);
    // CGObjPC::SetField_0x10 (0x5797D0): the spot manager's owner (+0x10).
    *(CGObjPC**)(m_SpotManager.m_ab04 + 0x0C) = this;
    // CTJ_PenaltyKeeper::SetField_0x0 (0x9753F0): the owner of the block +0x1F40 (+0x00).
    *(CGObjPC**)m_Block1F40.m_ab00 = this;

    if (!CollectionBook_Init(&m_Block22C0, this, &pData->m_listCollectionBook))
    {
        LogPrintf(0x2000000, "Create CollectionBook manager failed!! (CharID : %d)", GetID64());
        return FALSE;
    }
    if (!QuestManager_Init(&m_QuestManager, this, &pData->m_listQuest) ||
        !TimedJobMgr_Init(&m_TimedJobMgr, this, &pData->m_listTimedJob) ||
        !m_StaticAvatar.Take(&pData->m_listStaticAvatar, (DWORD)this) ||
        !TrijobBlock_Init(&m_Trijob, this, pData->m_pTrijob, pData->m_pSafeTrade))
    {
        return FALSE;
    }

    m_ClientConfig.Load((ClientConfigRecordList*)&pData->m_listClientConfig,
                        PCRecord(pRecord)->CharID);
    if (pData->m_listGameWorldData.size())
    {
        m_WorldContext.AddInstanceData(
            (std::list<CCharInstanceGameWorldData*>*)&pData->m_listGameWorldData);
        pData->m_listGameWorldData.clear();
    }

    std::vector<CharData>* pvecCharData = &pData->m_vecCharData;
    if (!m_COSManager.Initialize(this, pvecCharData))
        return FALSE;

    InitParams();
    GObjPC_UpdateExpRates(this);
    m_WorldContext.Read(pMsg);
    PostInitialize();
    for (int i = 1; i <= 3; ++i)
    {
        IBindingOptionOPView* pOP = (IBindingOptionOPView*)GetBindingOptionOP(i);
        if (pOP)
            pOP->Init(this);
    }

    GStorage_RefreshEquipParamEntryForPC(&m_Inventory, 0);
    GStorage_RefreshEngagedCOSItem(&m_Inventory, pvecCharData);
    GStorage_RefreshEquipParamEntryForPC(&m_AvatarInventory, 0);

    // A new day since the last logout clears the daily PK count.
    TIMESTAMP_STRUCT tsNow;
    GM_GetLocalTimestamp(&tsNow);
    CInstancePC* pRec = PCRecord(m_pRecord);
    if (tsNow.year != pRec->LastLogout.year || tsNow.month != pRec->LastLogout.month ||
        tsNow.day != pRec->LastLogout.day)
    {
        pRec->SetColumn(&InstancePCData::DailyPK, 0);         // group 9
    }

    GObjPC_InitStates(this);
    m_PotionRecovery.Init(this);
    if (!GStorage_CheckEquipsetIntegrity(&m_Inventory))
    {
        LogPrintf(0x2000001, "CheckEquipsetIntegrity() failed while Creating PC (CharID : %d)",
                  GetID64());
        GObjPC_Disconnect(this, 4);
        return FALSE;
    }
    if (!GStorage_CheckAvatarsetIntegrity(&m_AvatarInventory))
    {
        LogPrintf(0x2000001, "CheckAvatarsetIntegrity() failed while Creating PC (CharID : %d)",
                  GetID64());
        GObjPC_Disconnect(this, 4);
        return FALSE;
    }

    m_WhisperMgr.Init(this, PCRecord(pRecord)->CharID);
    m_byHwanLevel = PCRecord(m_pRecord)->HwanLevel;
    if (!pData->m_pChestInfo)
        return FALSE;
    m_pRecord21D8 = pData->m_pChestInfo;
    pData->m_pChestInfo = NULL;
    if (!GStorage_AttachLinkedStorageToItem(&m_Inventory, (DWORD)pData))
        return FALSE;
    return GObjPC_CreateAlchemyMeritOps(this) != 0;
}

// sub_4E1120 (player in edi; CGObjPC::vf212): an empty HP / MP of the record becomes 40 % of
// the maximum (params 3 / 4). The PK state: 2 with penalty points, else 1 while the map +0x2030
// has entries; a PK count without the penalty service (kind 2) is logged and turned into one
// penalty point and state 2. The job state starts at 4 and follows the job suit of slot 8.
void GObjPC_InitStates(CGObjPC* pPC)
{
    CInstancePC* pRec = PCRecord(pPC->m_pRecord);
    if (!pRec->GetHP())
        PCRecord(pPC->m_pRecord)->SetHP((int)(pPC->GetParam(3) * EMPTY_RECORD_HPMP_RATE));
    if (!PCRecord(pPC->m_pRecord)->GetMP())
        PCRecord(pPC->m_pRecord)->SetMP((int)(pPC->GetParam(4) * EMPTY_RECORD_HPMP_RATE));

    if (PCRecord(pPC->m_pRecord)->PKPenaltyPoint > 0)
    {
        GObjPC_SetPKState(pPC, 2);
    }
    else
    {
        GObjPC_SetPKState(pPC, pPC->m_map2030.size() != 0 ? 1 : 0);
        if (PCRecord(pPC->m_pRecord)->TotalPK > 0)
        {
            if (!pPC->vf374() || !GObjServiceSet_Sub656570((GOBJ_SERVICE_SET*)pPC->vf374(), 2))
            {
                LogPrintf(0x2000001, "kek! Penalty ( record empty ) -_-; [ID: %s]",
                          pPC->GetCharName());
                CInstancePC* pPCRec = PCRecord(pPC->m_pRecord);
                pPCRec->SetColumn(&InstancePCData::PKPenaltyPoint, 1);   // group 9
                GObjPC_SetPKState(pPC, 2);
            }
        }
    }

    GObjChar_4E0B20(pPC, 4);
    CGItem* pSuit = pPC->m_Inventory.GetItem(8);
    if (!pSuit || !GObj_Cast(pSuit)->IsJobSuit())
        return;
    if (GObj_Cast(pSuit)->IsTraderSuit())
        GObjChar_4E0B20(pPC, 1);
    else if (GObj_Cast(pSuit)->IsJobSuitType2())
        GObjChar_4E0B20(pPC, 2);
    else if (GObj_Cast(pSuit)->IsJobSuitType3())
        GObjChar_4E0B20(pPC, 3);
}

// sub_4E30D0 (player in esi): with the highest mastery level up to 120, the experience rate is
// 1 - (level - mastery) / 10 and the skill point rate 1 - (mastery - level) / 10, each clamped
// to 0.1 .. 1.9; a higher mastery level gives 1.0 for both.
void GObjPC_UpdateExpRates(CGObjPC* pPC)
{
    BYTE byMastery = SkillBlock_GetMaxMasteryLevel(&pPC->m_SkillBlock);
    if (byMastery > 120)
    {
        pPC->m_fExpRate = 1.0f;
        pPC->m_fSpRate = 1.0f;
        return;
    }

    const double dStep = (double)0.1f;          // dbl_B45EC0
    int nMastery = byMastery;
    int nDiff = pPC->GetLevel() - nMastery;
    pPC->m_fExpRate = (float)(1.0 - (double)nDiff * dStep);
    nDiff = nMastery - pPC->GetLevel();
    float fSp = (float)(1.0 - (double)nDiff * dStep);
    pPC->m_fSpRate = fSp;

    if (pPC->m_fExpRate < 0.1f)
        pPC->m_fExpRate = 0.1f;
    else if (pPC->m_fExpRate >= (double)1.9f)
        pPC->m_fExpRate = 1.9f;

    if (fSp < (double)0.1f)
        pPC->m_fSpRate = 0.1f;
    else if ((double)1.9f <= fSp)
        pPC->m_fSpRate = 1.9f;
    else
        pPC->m_fSpRate = fSp;
}

// ---------------------------------------------------------------------------------------------
// The inventories

// CGObjPC::vf349 (0x4E12E0): the inventory with the size of the record (asserted not below the
// loaded slots), type 0, the items, binding options and rent infos of the data.
int CGObjPC::CreateInventory(DWORD dwArg1)
{
    CharData* pData = (CharData*)dwArg1;
    int nSize = PCRecord((CInstanceObj*)pData->m_pRecord)->InventorySize;
    std::vector<DWORD>* pSlots = &pData->m_vecInventorySlot;
    if (!pSlots->empty() && (unsigned int)nSize < pSlots->size())
        BSAssertFail();
    return m_Inventory.Init(nSize, nSize, 0, this, &pData->m_listItem, &pData->m_listBindingOption,
                            &pData->m_listRentItemInfo, (PCDATA_ITEM_ENTRY*)pSlots) != 0;
}

// CGObjPC::vf352 (0x4E1340): the avatar inventory, 5 slots of type 5 (more loaded slots
// assert); a failure is logged.
int CGObjPC::CreateAvatarInventory(DWORD dwArg1)
{
    CharData* pData = (CharData*)dwArg1;
    std::vector<DWORD>* pSlots = &pData->m_vecAvatarSlot;
    if (!pSlots->empty() && pSlots->size() > 5)
        BSAssertFail();
    if (m_AvatarInventory.Init(5, 5, 5, this, &pData->m_listAvatarItem,
                               &pData->m_listBindingOption, &pData->m_listRentItemInfo,
                               (PCDATA_ITEM_ENTRY*)pSlots))
        return 1;
    LogPrintf(0, "Can't Create Avatar Inventory!");
    return 0;
}
