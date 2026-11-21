#include "GameServer/GObj.h"
#include "GameServer/GObjPC.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "BSLib/Util/TimeSpan.h"
#include "GameServer/AQCharData.h"
#include "GameServer/AQSiege.h"
#include "GameServer/AsyncJob.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/EventArg.h"
#include "GameServer/FleaMarket.h"
#include "GameServer/Game.h"
#include "GameServer/GameConfig.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameMath.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/MapFind.h"
#include "GameServer/OpenMarket.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/ShardDB.h"

// ---------------------------------------------------------------------------------------------
// The lookups of the game world (CGame, g_pGame) and of the object factory

CGObjChar* Game_FindObjectByID(DWORD dwID)
{
    return (CGObjChar*)GetSingleton_CGame()->FindObject(dwID);
}

CGObjPC* Game_FindPCByJID(DWORD dwJID)
{
    return MapFindValue(GetSingleton_CGame()->m_mapPCByJID, dwJID);
}

CGObjPC* Game_FindPCByCharID(DWORD dwCharID)
{
    return MapFindValue(GetSingleton_CGame()->m_mapPCByCharID, dwCharID);
}

CGObjPC* Game_FindPCByName(const char* pszName)
{
    return GetSingleton_CGame()->FindPCByName(pszName);
}

void Game_RemoveObject(CGObj* pObj)
{
    GetSingleton_CGame()->RemoveObject(pObj);
}

CGObjChar* GObjFactory_CreateNPC(DWORD dwPlace, CDBRecord* pRecord, CMsg* pMsg, void* pInitData,
                                 int nOne)
{
    CGObjFactory* pFactory = GetSingleton_CGObjFactory();
    return (CGObjChar*)GObjFactory_CreateItem(pRecord, pFactory, dwPlace, (int)pMsg,
                                              (int)pInitData, nOne);
}

// ---------------------------------------------------------------------------------------------
// CGObj

const WORD* GObj_GetTID(CGObj* pObj, WORD* pwTypeID)
{
    const BYTE* pRecord = *(const BYTE* const*)((const BYTE*)pObj + 0x34);
    if (!pRecord)
    {
        BSAssertFail();
        LogPrintf(0x2000001, "CGObj::GetTID() GetDataPermanent Error");
        *pwTypeID = 0;
        return pwTypeID;
    }
    const BYTE* pRefObj = *(const BYTE* const*)(pRecord + 0x18);
    if (!pRefObj)
        BSAssertFail();
    *pwTypeID = *(const WORD*)(pRefObj + 0x80);
    return pwTypeID;
}

void GObj_SendToRegion(CGObjChar* pObj, CMsg* pMsg)
{
    void* pLink = *(void**)((BYTE*)pObj + 0x12C);
    if (pLink)
    {
        GOBJ_POSITION pos;
        WORD wRegionID = GObjChar_GetPosition(pObj, &pos)->wRegionID;
        GObjRegionLink_Slot6(pLink, wRegionID, pMsg);
    }
    pMsg->SkipRemaining();
    g_pBSNet->ReleaseMsg(pMsg);
}

// ---------------------------------------------------------------------------------------------
// CGObj: the record accessors and the small slots

// sub_4824F0 (slot 1): the ID of the reference object. A missing reference is asserted and
// still read.
DWORD CGObj::GetRefObjID()
{
    CInstanceObj* pRecord = m_pRecord;
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    return pRecord->m_pRefObj->ID;
}

// CGObj::vf05 (0x482510): the world / layer DWORD of the context (+0x78) into the buffer.
GOBJ_POSITION* CGObj::GetWorldID(GOBJ_POSITION* pOut)
{
    *(DWORD*)pOut = *(const DWORD*)&m_WorldContext.m_wWorldID;
    return pOut;
}

// CGObj::vf58 (0x4824C0): the code name of the reference object.
const char* CGObj::GetCodeName()
{
    CInstanceObj* pRecord = m_pRecord;
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    return pRecord->m_pRefObj->CodeName128.c_str();
}

// CGObj::vf222 (0x4823D0): not supported by the base (asserted, 0).
int CGObj::MoveTo(DWORD* pdwWorldRegion, WORD wRegionID, float x, float y, float z, int nMode)
{
    BSAssertFail();
    return 0;
}

// CGObj::vf225 (0x4823E0): clears the dirty group nGroup (0 .. 63, asserted) of the record.
void CGObj::ClearDirty(unsigned int nGroup)
{
    CInstanceObj* pRecord = m_pRecord;
    if (nGroup > 0x3F)
    {
        BSAssertFail();
        return;
    }
    pRecord->m_qwDirty &= ~((unsigned __int64)1 << nGroup);
}

// CGObj::vf226 (0x482420): slot 124 with (1, 0xFF, 0).
BYTE CGObj::SetSpawnLifeState()
{
    return SetLifeState(1, 0xFF, 0.0f);
}

// CGObj::vf230 (0x482440): the direction of the angle on the ground plane (cos, 0, sin).
void CGObj::SetDirection(float fAngle)
{
    float fCos = (float)cos((double)fAngle);
    float fSin = (float)sin((double)fAngle);
    m_vDir[0] = fCos;
    m_vDir[1] = 0.0f;
    m_vDir[2] = fSin;
}

// CGObj::vf234 (0x482490): the price of the reference object.
int CGObj::GetRefPrice()
{
    CInstanceObj* pRecord = m_pRecord;
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    return pRecord->m_pRefObj->Price;
}

// CGObj::vf235 (0x482520)
void CGObj::SetRegion(void* pRegion)
{
    m_pRegion = pRegion;
}

// ---------------------------------------------------------------------------------------------
// CGObj: the TypeID predicates. A TypeID packs bit 0 (cash item), bit 1 (set for characters,
// clear for items and structures), TypeID1 (bits 2 .. 4), TypeID2 (5 .. 6), TypeID3 (7 .. 10)
// and TypeID4 (11 .. 15). Every predicate reads the TypeID with GetTID and tests the fields in
// that order; -1 leaves a field untested.

namespace
{

inline WORD GObj_ReadTID(CGObj* pObj)
{
    WORD wTypeID;
    return *pObj->GetTID(&wTypeID);
}

inline BOOL TypeID_Is(WORD wTypeID, BOOL bBit1, int nTID1, int nTID2, int nTID3, int nTID4)
{
    if (((wTypeID & 2) != 0) != (bBit1 != FALSE))
        return FALSE;
    if (((wTypeID >> 2) & 7) != nTID1)
        return FALSE;
    if (nTID2 >= 0 && ((wTypeID >> 5) & 3) != nTID2)
        return FALSE;
    if (nTID3 >= 0 && ((wTypeID >> 7) & 0xF) != nTID3)
        return FALSE;
    if (nTID4 >= 0 && (wTypeID >> 11) != nTID4)
        return FALSE;
    return TRUE;
}

// An item TypeID 3-<nTID2> whose TypeID3 is one of the two values.
inline BOOL TypeID_IsItemTID3Of(WORD wTypeID, int nTID2, int nTID3A, int nTID3B)
{
    if (!TypeID_Is(wTypeID, FALSE, 3, nTID2, -1, -1))
        return FALSE;
    WORD wTID3 = (WORD)((wTypeID >> 7) & 0xF);
    return wTID3 == nTID3A || wTID3 == nTID3B;
}

} // namespace

// The field tests: function, bit 1, TypeID1 .. TypeID4 (slot and address in the comment).
#define GOBJ_TID_PREDICATE(func, bBit1, nTID1, nTID2, nTID3, nTID4)                            \
    BOOL CGObj::func()                                                                      \
    {                                                                                       \
        return TypeID_Is(GObj_ReadTID(this), bBit1, nTID1, nTID2, nTID3, nTID4);            \
    }

// Characters (bit 1 set, TypeID1 1)
GOBJ_TID_PREDICATE(IsChar,              TRUE,  1, -1, -1, -1)   // 6   0x482530
GOBJ_TID_PREDICATE(IsPC,                TRUE,  1,  1, -1, -1)   // 7   0x482560
GOBJ_TID_PREDICATE(IsNPC,               TRUE,  1,  2, -1, -1)   // 8   0x482590
GOBJ_TID_PREDICATE(IsNPCNPC,            TRUE,  1,  2,  2, -1)   // 9   0x4825C0
GOBJ_TID_PREDICATE(IsMonster,           TRUE,  1,  2,  1, -1)   // 10  0x482600
GOBJ_TID_PREDICATE(IsThiefMonster,      TRUE,  1,  2,  1,  2)   // 237 0x482640
GOBJ_TID_PREDICATE(IsMonsterType1,      TRUE,  1,  2,  1,  1)   // 238 0x482690
GOBJ_TID_PREDICATE(IsHunterMonster,     TRUE,  1,  2,  1,  3)   // 239 0x4826E0
GOBJ_TID_PREDICATE(IsMonsterType5,      TRUE,  1,  2,  1,  5)   // 240 0x482730
GOBJ_TID_PREDICATE(IsCOS,               TRUE,  1,  2,  3, -1)   // 11  0x4827B0
GOBJ_TID_PREDICATE(IsCart,              TRUE,  1,  2,  3,  2)   // 12  0x4827F0
GOBJ_TID_PREDICATE(IsVehicle,           TRUE,  1,  2,  3,  1)   // 13  0x482840
GOBJ_TID_PREDICATE(IsGoldPet,           TRUE,  1,  2,  3,  3)   // 270 0x4838E0
GOBJ_TID_PREDICATE(IsSilkPet,           TRUE,  1,  2,  3,  4)   // 271 0x483930
GOBJ_TID_PREDICATE(IsMercenary,         TRUE,  1,  2,  3,  5)   // 15  0x483980
GOBJ_TID_PREDICATE(IsSiegeObject,       TRUE,  1,  2,  4, -1)   // 241 0x482890
GOBJ_TID_PREDICATE(IsSiegeObjectType1,  TRUE,  1,  2,  4,  1)   // 242 0x4828D0
GOBJ_TID_PREDICATE(IsSiegeObjectType2,  TRUE,  1,  2,  4,  2)   // 244 0x482970
GOBJ_TID_PREDICATE(IsSiegeObjectType3,  TRUE,  1,  2,  4,  3)   // 245 0x4829C0
GOBJ_TID_PREDICATE(IsSiegeObjectType4,  TRUE,  1,  2,  4,  4)   // 243 0x482920
GOBJ_TID_PREDICATE(IsSiegeStruct,       TRUE,  1,  2,  5, -1)   // 248 0x482AB0
GOBJ_TID_PREDICATE(IsSiegeStructType1,  TRUE,  1,  2,  5,  1)   // 249 0x482AF0
GOBJ_TID_PREDICATE(IsSiegeStructType2,  TRUE,  1,  2,  5,  2)   // 250 0x482B40
GOBJ_TID_PREDICATE(IsSiegeStructType3,  TRUE,  1,  2,  5,  3)   // 251 0x482B90
GOBJ_TID_PREDICATE(IsSiegeStructType4,  TRUE,  1,  2,  5,  4)   // 252 0x482BE0
GOBJ_TID_PREDICATE(IsSiegeStructType5,  TRUE,  1,  2,  5,  5)   // 253 0x482C30
GOBJ_TID_PREDICATE(IsSiegeStructType6,  TRUE,  1,  2,  5,  6)   // 254 0x482C80
// Structures (TypeID1 4)
GOBJ_TID_PREDICATE(IsStruct,            FALSE, 4, -1, -1, -1)   // 17  0x482D20
GOBJ_TID_PREDICATE(IsTeleportGate,      FALSE, 4,  1, -1, -1)   // 37  0x483490
GOBJ_TID_PREDICATE(IsEventZone,         FALSE, 4,  2, -1, -1)   // 256 0x482D50
// Items (TypeID1 3): equipment (TypeID2 1)
GOBJ_TID_PREDICATE(IsEquip,             FALSE, 3,  1, -1, -1)   // 33  0x483210
GOBJ_TID_PREDICATE(IsWeapon,            FALSE, 3,  1,  6, -1)   // 34  0x4833E0
GOBJ_TID_PREDICATE(IsBow,               FALSE, 3,  1,  6,  6)   // 40  0x4835D0
GOBJ_TID_PREDICATE(IsCrossBow,          FALSE, 3,  1,  6, 12)   // 41  0x483620
GOBJ_TID_PREDICATE(IsWeaponType16,      FALSE, 3,  1,  6, 16)   // 255 0x482CD0
GOBJ_TID_PREDICATE(IsJobEquip,          FALSE, 3,  1,  7, -1)   // 260 0x483240
GOBJ_TID_PREDICATE(IsTraderSuit,        FALSE, 3,  1,  7,  1)   // 262 0x4832A0
GOBJ_TID_PREDICATE(IsJobSuitType2,      FALSE, 3,  1,  7,  2)   // 263 0x4832F0
GOBJ_TID_PREDICATE(IsJobSuitType3,      FALSE, 3,  1,  7,  3)   // 264 0x483340
GOBJ_TID_PREDICATE(IsFreeBattleEquip,   FALSE, 3,  1,  7,  5)   // 45  0x483800
GOBJ_TID_PREDICATE(IsAvatarType4,       FALSE, 3,  1, 13,  4)   // 265 0x483390
GOBJ_TID_PREDICATE(IsAvatarItem,        FALSE, 3,  1, 13, -1)   // 277 0x483B70
GOBJ_TID_PREDICATE(IsAvatarType1,       FALSE, 3,  1, 13,  1)   // 280 0x483BD0
GOBJ_TID_PREDICATE(IsAvatarType2,       FALSE, 3,  1, 13,  2)   // 281 0x483C20
GOBJ_TID_PREDICATE(IsAvatarType3,       FALSE, 3,  1, 13,  3)   // 279 0x483C70
// Slots 282 / 283 (folded with slot 279 / 265 in the original: the same bodies).
GOBJ_TID_PREDICATE(IsAvatarType3_2,     FALSE, 3,  1, 13,  3)   // 282 0x483C70
GOBJ_TID_PREDICATE(IsAvatarType4_2,     FALSE, 3,  1, 13,  4)   // 283 0x483390
GOBJ_TID_PREDICATE(IsDevilSpirit,       FALSE, 3,  1, 14, -1)   // 284 0x483CC0
// Items: containers (TypeID2 2)
GOBJ_TID_PREDICATE(IsContainerItem,     FALSE, 3,  2, -1, -1)   // 20  0x4839D0
GOBJ_TID_PREDICATE(IsContainerSummonerItem, FALSE, 3, 2, 1, -1) // 21  0x483A00
// Items: expendables (TypeID2 3)
GOBJ_TID_PREDICATE(IsItem,              FALSE, 3, -1, -1, -1)   // 18  0x482D80
GOBJ_TID_PREDICATE(IsExpendables,       FALSE, 3,  3, -1, -1)   // 19  0x482DB0
GOBJ_TID_PREDICATE(IsHPPotion,          FALSE, 3,  3,  1,  1)   // 28  0x483030
GOBJ_TID_PREDICATE(IsMPPotion,          FALSE, 3,  3,  1,  2)   // 29  0x483080
GOBJ_TID_PREDICATE(IsElixir,            FALSE, 3,  3,  1,  3)   // 30  0x4830D0
GOBJ_TID_PREDICATE(IsPotionType10,      FALSE, 3,  3,  1, 10)   // 247 0x482A60
GOBJ_TID_PREDICATE(IsScroll,            FALSE, 3,  3,  3, -1)   // 24  0x482F10
GOBJ_TID_PREDICATE(IsTownPortal,        FALSE, 3,  3,  3,  1)   // 32  0x4831C0
GOBJ_TID_PREDICATE(IsSummonScroll,      FALSE, 3,  3,  3,  2)   // 42  0x483670
GOBJ_TID_PREDICATE(IsBullet,            FALSE, 3,  3,  4, -1)   // 25  0x482F50
GOBJ_TID_PREDICATE(IsArrow,             FALSE, 3,  3,  4,  1)   // 26  0x482F90
GOBJ_TID_PREDICATE(IsBolt,              FALSE, 3,  3,  4,  2)   // 27  0x482FE0
GOBJ_TID_PREDICATE(IsGoldType1,         FALSE, 3,  3,  5,  1)   // 259 0x483170
GOBJ_TID_PREDICATE(IsTypeID_3_3_6_2,    FALSE, 3,  3,  6,  2)   // 246 0x482A10
GOBJ_TID_PREDICATE(IsSpecialty,         FALSE, 3,  3,  8, -1)   // 22  0x482DE0
GOBJ_TID_PREDICATE(IsSpecialtyType1,    FALSE, 3,  3,  8,  1)   // 258 0x482E70
GOBJ_TID_PREDICATE(IsSpecialtyType2,    FALSE, 3,  3,  8,  2)   // 257 0x482E20
GOBJ_TID_PREDICATE(IsQuest_n_EventItem, FALSE, 3,  3,  9, -1)   // 46  0x483850
GOBJ_TID_PREDICATE(IsReinforceRecipe,   FALSE, 3,  3, 10,  1)   // 43  0x4836C0
GOBJ_TID_PREDICATE(IsReinforceProbUP,   FALSE, 3,  3, 10,  2)   // 44  0x4837B0
GOBJ_TID_PREDICATE(IsReinforceType4,    FALSE, 3,  3, 10,  4)   // 268 0x483710
GOBJ_TID_PREDICATE(IsTypeID_3_3_14,     FALSE, 3,  3, 14, -1)   // 272 0x483A40
GOBJ_TID_PREDICATE(IsTypeID_3_3_14_1,   FALSE, 3,  3, 14,  1)   // 273 0x483A80
GOBJ_TID_PREDICATE(IsTypeID_3_3_14_2,   FALSE, 3,  3, 14,  2)   // 274 0x483AD0
GOBJ_TID_PREDICATE(IsTypeID_3_3_15,     FALSE, 3,  3, 15, -1)   // 275 0x483B20
GOBJ_TID_PREDICATE(IsScrollType10,      FALSE, 3,  3,  3, 10)   // 285 0x483D00

#undef GOBJ_TID_PREDICATE

// The items whose TypeID3 is one of two values: function, TypeID2, the two TypeID3.
#define GOBJ_TID3_PREDICATE(func, nTID2, nTID3A, nTID3B)                                     \
    BOOL CGObj::func()                                                                      \
    {                                                                                       \
        return TypeID_IsItemTID3Of(GObj_ReadTID(this), nTID2, nTID3A, nTID3B);              \
    }

GOBJ_TID3_PREDICATE(IsPotion,    3,  1,  2)     // 23  0x482EC0
GOBJ_TID3_PREDICATE(IsAccessory, 1,  5, 12)     // 36  0x483440
GOBJ_TID3_PREDICATE(IsRobe,      1,  1,  9)     // 38  0x4834E0
GOBJ_TID3_PREDICATE(IsLightArmor, 1,  2, 10)    // 266 0x483530
GOBJ_TID3_PREDICATE(IsHeavyArmor, 1,  3, 11)    // 267 0x483580
GOBJ_TID3_PREDICATE(IsAlchemyItem, 3, 10, 11)   // 269 0x483760

#undef GOBJ_TID3_PREDICATE

// CGObj::vf14 (0x4838C0): RefTypeID_Is_1_2_3_PetCOS (0x44B460), TypeID 1-2-3-3 or 1-2-3-4.
BOOL CGObj::IsPet()
{
    return InstanceRecord_IsCOSTypeID4_3or4(GObj_ReadTID(this));
}

// CGObj::vf16 (0x482780): a COS (slot 11) whose reference object has a default skill.
BOOL CGObj::IsAttackableCOS()
{
    return IsCOS() && ((const RefObjChar*)m_pRecord->m_pRefObj)->HasDefaultSkill;
}

// CGObj::vf31 (0x483120): TypeID 3-3-5 with any TypeID4 but 1.
BOOL CGObj::IsGold()
{
    WORD wTypeID = GObj_ReadTID(this);
    return TypeID_Is(wTypeID, FALSE, 3, 3, 5, -1) && (wTypeID >> 11) != 1;
}

// CGObj::vf35 (0x483420)
BOOL CGObj::IsShield()
{
    WORD wTypeID;
    return TypeID_IsShield(GetTID(&wTypeID));
}

// CGObj::vf39 (0x4834C0)
BOOL CGObj::IsArmor()
{
    WORD wTypeID;
    return TypeID_IsArmor(GetTID(&wTypeID));
}

// CGObj::vf261 (0x483280)
BOOL CGObj::IsJobSuit()
{
    WORD wTypeID;
    return TypeID_Is3_1_7_123(GetTID(&wTypeID));
}

// CGObj::vf47 (0x483890): an item (TypeID1 3) with the cash item bit.
BOOL CGObj::IsCashItem()
{
    WORD wTypeID = GObj_ReadTID(this);
    return (wTypeID & 2) == 0 && (wTypeID & 0x1C) == 0xC && (wTypeID & 1) != 0;
}

// ---------------------------------------------------------------------------------------------
// GameWorldContextEX: the position of a game object and the _CharInstanceWorldData records

namespace
{

// The slot of the _CharInstanceWorldData table (CCharInstanceGameWorldData) in g_pShardDB.
const unsigned int GOBJ_CHAR_INSTANCE_WORLD_TABLE = 0x1A;

} // namespace

GameWorldContextEX::GameWorldContextEX()
{
    m_pLayer = NULL;
    m_pGameWorld = NULL;
    m_pActiveData = NULL;
    m_pController = NULL;
}

GameWorldContextEX::~GameWorldContextEX()
{
    Clear();
}

void GameWorldContextEX::Clear()
{
    m_pLayer = NULL;
    m_pGameWorld = NULL;
    m_pController = NULL;
    ReleaseInstanceData();
    m_dw08 = 0;
    m_fX = 0.0f;
    m_wRegionID = 0;
    m_fY = 0.0f;
    m_fZ = 0.0f;
}

void GameWorldContextEX::AddInstanceData(std::list<CCharInstanceGameWorldData*>* pList)
{
    for (std::list<CCharInstanceGameWorldData*>::iterator it = pList->begin();
         it != pList->end(); ++it)
    {
        CCharInstanceGameWorldData* pData = *it;
        GetSingleton_CGameWorldMgr();
        if (GameWorldMgr_IsInstanceDataOpen(pData) && pData->IsActivated == 1)
            m_pActiveData = pData;
        m_vecInstanceData.push_back(pData);
    }
}

void GameWorldContextEX::CollectSaveQuery(std::list<std::string>* pList)
{
    CCharInstanceGameWorldData* pData = m_pActiveData;
    if (!pData)
        return;
    if ((WORD)pData->WorldID >= 0xFFFF)
        BSAssertFail();
    const CDBTableInfo& info = CCharInstanceGameWorldData::s_TableInfo;
    DBRecord_SetColumn(pData, info, pData->RegionID, (short)m_wRegionID, 3);
    DBRecord_SetColumn(pData, info, pData->PosX, (int)m_fX, 3);
    DBRecord_SetColumn(pData, info, pData->PosY, (int)m_fY, 3);
    DBRecord_SetColumn(pData, info, pData->PosZ, (int)m_fZ, 3);
    std::string strQuery;
    pData->BuildUpdate(strQuery, -1);
    if (strQuery.size() != 0)
        pList->push_back(strQuery);
}

CCharInstanceGameWorldData* GameWorldContextEX::FindInstanceData(const WORD* pwWorldID)
{
    for (std::vector<CCharInstanceGameWorldData*>::iterator it = m_vecInstanceData.begin();
         it != m_vecInstanceData.end(); ++it)
    {
        if ((DWORD)(*it)->WorldID == *pwWorldID)
            return *it;
    }
    return NULL;
}

BOOL GameWorldContextEX::RemoveInstanceData(const WORD* pwWorldID)
{
    if (m_vecInstanceData.empty())
        return FALSE;
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(GOBJ_CHAR_INSTANCE_WORLD_TABLE);
    if (!pTable)
        BSAssertFail();
    for (std::vector<CCharInstanceGameWorldData*>::iterator it = m_vecInstanceData.begin();
         it != m_vecInstanceData.end(); ++it)
    {
        CCharInstanceGameWorldData* pData = *it;
        if (pData && (DWORD)pData->WorldID == *pwWorldID)
        {
            if (pData == m_pActiveData)
                m_pActiveData = NULL;
            pTable->FreeRecord(pData);
            m_vecInstanceData.erase(it);
            return TRUE;
        }
    }
    return FALSE;
}

void GameWorldContextEX::ReleaseInstanceData()
{
    if (!m_vecInstanceData.empty())
    {
        CDBTable* pTable = GetSingleton_CShardDB()->GetTable(GOBJ_CHAR_INSTANCE_WORLD_TABLE);
        if (!pTable)
            BSAssertFail();
        for (std::vector<CCharInstanceGameWorldData*>::iterator it = m_vecInstanceData.begin();
             it != m_vecInstanceData.end(); ++it)
        {
            if (pTable)
                pTable->FreeRecord(*it);
        }
        m_vecInstanceData.erase(m_vecInstanceData.begin(), m_vecInstanceData.end());
    }
    m_pActiveData = NULL;
}

CCharInstanceGameWorldData* GameWorldContextEX::FindLastEnteredInstanceData()
{
    CCharInstanceGameWorldData* pLast = NULL;
    for (std::vector<CCharInstanceGameWorldData*>::iterator it = m_vecInstanceData.begin();
         it != m_vecInstanceData.end(); ++it)
    {
        CCharInstanceGameWorldData* pData = *it;
        if (!pLast)
            pLast = pData;
        const TIMESTAMP_STRUCT& last = pLast->LastEnterTime;
        CDateTime timeLast(last.year, last.month, last.day, last.hour, last.minute, last.second);
        const TIMESTAMP_STRUCT& cur = pData->LastEnterTime;
        CDateTime timeData(cur.year, cur.month, cur.day, cur.hour, cur.minute, cur.second);
        if ((timeData - timeLast).m_lSpan > 0)
            pLast = pData;
    }
    return pLast;
}

// ---------------------------------------------------------------------------------------------
// CGObj: construction, reset, release

BS_IMPLEMENT_RUNTIME_CLASS(CGObj, NULL, NULL, &CBase::classCBase)

namespace
{

const char s_szGObjFile[] = "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GObj.cpp";

// The texts of slot 231 on the display window: "MoveTo failed : tries to go to a strange
// region" (0xAE787C) and "MoveTo failed : collided" (0xAE78A8).
const char s_szMoveToBadRegion[] =
    "MoveTo\xBD\xC7\xC6\xD0 : \xC0\xCC\xBB\xF3\xC7\xD1 \xB8\xAE\xC0\xFC\xC0\xB8\xB7\xCE "
    "\xB0\xA5\xB7\xC1\xB0\xED \xC7\xD1\xB4\xD9";
const char s_szMoveToCollided[] = "MoveTo\xBD\xC7\xC6\xD0 : \xC3\xE6\xB5\xB9\xB3\xB5\xB4\xD9";

// sub_4840B0 (region in edi, buffer in esi): the region ID (+0x10 points to it, asserted).
WORD* GameRegion_GetID(void* pRegion, WORD* pwRegionID)
{
    if (!*(const WORD* const*)((const BYTE*)pRegion + 0x10))
        BSAssertFail();
    *pwRegionID = **(const WORD* const*)((const BYTE*)pRegion + 0x10);
    return pwRegionID;
}

} // namespace

CGObj::CGObj()
    : m_dw0C(0), m_dw10(0), m_w14(0), m_f18(0.0f), m_f1C(0.0f), m_f20(0.0f)
{
    m_pLifeState = NULL;
}

CGObj::~CGObj()
{
}

// sub_4848E0 (slot 0)
void CGObj::Reset()
{
    m_dwGameID = 0;
    m_pRecord = NULL;
    m_WorldContext.Clear();
    m_pRegion = NULL;
    m_fLifeStateTime = 0.0f;
    m_vDir[0] = 0.0f;
    m_vDir[1] = 0.0f;
    m_vDir[2] = 0.0f;
    m_pRegionLink = NULL;
    m_dw38 = 1;
    m_pEventHandlerList = NULL;
    m_setInteraction.clear();
    m_byInUse = 0;
    m_dwFortressID = 0;
    m_dwEventResult = 1;
}

// CGObj::vf212 (0x484B80): the game ID and the record; the world / layer DWORD last. A game ID
// whose local part does not fit 21 bits is logged and refused (it cannot happen: the test
// masks the ID with 21 bits first).
BOOL CGObj::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord, DWORD dwArg4,
                       DWORD dwArg5)
{
    if (!pRecord)
        BSAssertFail();
    if (!dwGameID)
        BSAssertFail();
    m_dwGameID = dwGameID;
    if ((double)(dwGameID & 0x1FFFFF) >= pow(2.0, 21))
    {
        LogPrintf(0x2000000, "GOBJID is Overflow!! [Max: %d]", (unsigned int)(__int64)pow(2.0, 21));
        if (!((double)(m_dwGameID & 0x1FFFFF) < pow(2.0, 21)) &&
            !BSAssertDialog(382, s_szGObjFile,
                            "m_GID._LocalID < ::pow((double)2, MAX_LOCALOBJID_BITS)"))
        {
            DebugBreak();
        }
        return FALSE;
    }
    if (m_pRecord)
        BSAssertFail();
    if (pRecord && m_pRecord)
        BSAssertFail();
    m_pRecord = pRecord;
    if (!InitFortressID())
        return FALSE;
    *(DWORD*)&m_WorldContext.m_wWorldID = dwWorldLayer;
    return TRUE;
}

// sub_486140
BOOL CGObj::InitFortressID()
{
    const RefObjCommon* pRef = m_pRecord->m_pRefObj;
    if (!pRef)
    {
        BSAssertFail();
        return FALSE;
    }
    if (IsNPCNPC() || IsStruct())
    {
        std::string strName(pRef->AssocFile[3], 0, std::string::npos);
        const char* pszName = strName.c_str();
        if (CompareStringA(LOCALE_SYSTEM_DEFAULT, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszName,
                           lstrlenA(pszName), "xxx", lstrlenA("xxx")) != CSTR_EQUAL)
        {
            m_dwFortressID =
                GameReferenceData_FindFortressID(GetSingleton_CGameReferenceData(), strName);
        }
    }
    return TRUE;
}

// CGObj::vf214 (0x484A80): leaves the world, gives the record back to its table (pets keep
// theirs), drops the event handler list, the context, the game ID and the handlers.
void CGObj::Release()
{
    if (!g_pGame || !g_pShardDB)
        return;
    LeaveWorld();
    if (m_pRecord && !IsPet())
    {
        CDBTable* pTable = m_pRecord->GetOwner();
        if (pTable)
            pTable->FreeRecord(m_pRecord);
        else
            LogPrintf(0x2000000, "Cant't find OwnerTable to delete(PermanentData is not NULL)!");
        m_pRecord = NULL;
    }
    if (m_pEventHandlerList)
    {
        GObjEventHandlerList_Delete(&m_pEventHandlerList);
        m_pEventHandlerList = NULL;
    }
    m_WorldContext.Clear();
    DetachCustomTeleportCapability();
    if (m_dwGameID)
    {
        GObjFactory_ReleaseGameID(GetSingleton_CGObjFactory(), m_dwGameID);
        m_dwGameID = 0;
    }
    m_EventHandlers.Clear();
    m_setInteraction.clear();
}

// CGObj::vf216 (0x484FD0): a copy of the item (a new record of its table) at the place (the
// item's own one when pdwPlace is NULL); the copy's record goes back to table 4 when the
// factory fails.
CGObj* CGObj::CloneItem(const DWORD* pdwPlace)
{
    if (!m_pRecord)
        BSAssertFail();
    if (IsItem() != 1)
        BSAssertFail();
    CInstanceObj* pRecord = m_pRecord;
    if (!pRecord->GetTableInfo()->m_pTable)
        return NULL;
    CDBRecord* pClone = pRecord->GetTableInfo()->m_pTable->CreateRecord();
    pRecord->CopyTo(pClone);
    if (!pClone)
        return NULL;
    GOBJ_POSITION pos;
    if (!pdwPlace)
        pdwPlace = (const DWORD*)GetWorldID(&pos);
    CGObjChar* pObj = GObjFactory_CreateNPC(*pdwPlace, pClone, NULL, NULL, 1);
    if (pObj)
    {
        GObj_Cast(pObj)->SetID64(0);
        pClone->ClearAllDirty();
        return GObj_Cast(pObj);
    }
    GetSingleton_CShardDB()->GetTable(4)->FreeRecord(pClone);
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// CGObj: the world

// CGObj::vf172 (0x485360)
BOOL CGObj::EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2, float f,
                       DWORD dwFlag)
{
    GOBJ_PLACE& cur = GObj_Place(this);
    cur = place;
    if (!cur.dw00 && !GameObjIDAllocator_Assign(g_pCC387C, &cur, 0))
    {
        LogPrintf(0x2000001,
                  "CGObj::EnterWorld Failed!!! at ResolveCellAndHeight() GAMEWORLDID[%d,%d], "
                  "Pos(%.3f,%.3f,%.3f)",
                  LOWORD(dwWorldRegion), HIWORD(dwWorldRegion), (double)place.x,
                  (double)place.y, (double)place.z);
        return FALSE;
    }
    SetDirection(f);
    SetSpawnLifeState();
    WORD wWorldID = LOWORD(dwWorldRegion);
    WORD wLayerID = HIWORD(dwWorldRegion);
    if (wWorldID < 1)
        BSAssertFail();
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    *(DWORD*)&m_WorldContext.m_wWorldID = dwWorldRegion;
    m_WorldContext.m_pGameWorld = GameWorldMgr_FindWorld(pMgr, wWorldID);
    if (!m_WorldContext.m_pGameWorld)
    {
        LogPrintf(0x2000001, "CGObj::EnterWorld Failed!!! at GetWorld() GAMEWORLDID[%d,%d]",
                  wWorldID, wLayerID);
        if (!m_WorldContext.m_pGameWorld)
            BSAssertFail();
        return FALSE;
    }
    m_WorldContext.m_pLayer = GameWorld_GetLayer(m_WorldContext.m_pGameWorld, wLayerID);
    if (!m_WorldContext.m_pLayer)
    {
        LogPrintf(0x2000001, "CGObj::EnterWorld Failed!!! at GetWorldLayer() GAMEWORLDID[%d,%d]",
                  wWorldID, wLayerID);
        return FALSE;
    }
    m_WorldContext.m_pController =
        GameWorld_GetWorldContextController(m_WorldContext.m_pGameWorld);
    if (!m_WorldContext.m_pController)
    {
        LogPrintf(0x2000001,
                  "CGObj::EnterWorld Failed!!! at GetWorldContextController() "
                  "GAMEWORLDID[%d,%d]",
                  wWorldID, wLayerID);
        if (!m_WorldContext.m_pController)
            BSAssertFail();
        return FALSE;
    }
    if (!m_EventHandlers.IsEventBlocked(0, 3))
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)this);
        m_EventHandlers.Fire(0, 3, &arg);
    }
    if (!MoveToPlace(place2, (BYTE)dwFlag))
    {
        LogPrintf(0x2000001,
                  "CGObj::EnterWorld Failed!!! at MoveTo() GAMEWORLDID[%d,%d] "
                  "Pos(%.3f,%.3f, %.3f) Reason(%d) Err(%d)",
                  wWorldID, wLayerID, (double)place2.x, (double)place2.y, (double)place2.z,
                  (BYTE)dwFlag, 0);
        return FALSE;
    }
    // The original tests kind 0 again before it fires kind 2.
    if (!m_EventHandlers.IsEventBlocked(0, 3))
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)this);
        m_EventHandlers.Fire(2, 3, &arg);
    }
    BYTE byResult =
        GameWorldMgr_EnterInstanceWorld(GetSingleton_CGameWorldMgr(), dwWorldRegion, this);
    if (byResult == 1)
        return TRUE;
    BSAssertFail();
    LogPrintf(0x2000001,
              "CGame::EnterWorld Instance GameWorld Enter Failed!!! GAMEWORLDID[%d,%d] error[%d]",
              wWorldID, wLayerID, byResult);
    return FALSE;
}

// CGObj::vf217 (0x485150): the leave events (0 before, 2 after the link is dropped); the region
// and its link are only dropped while the game is not closing.
void CGObj::LeaveWorld()
{
    if (!m_EventHandlers.IsEventBlocked(0, 4))
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)this);
        m_EventHandlers.Fire(0, 4, &arg);
    }
    if (!g_pGame || g_pGame->m_bClosing == 1)
        return;
    if (!m_pRegionLink)
    {
        m_pRegion = NULL;
        return;
    }
    ChangeRegionLink(NULL, 0, 0);
    m_pRegion = NULL;
    m_pRegionLink = NULL;
    if (!m_EventHandlers.IsEventBlocked(2, 4))
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)this);
        m_EventHandlers.Fire(2, 4, &arg);
    }
}

// CGObj::vf231 (0x485740): reason 7 places the object without the move check; otherwise the
// move is resolved first (refused: 0). 2 after a clean move, 1 after a collision.
int CGObj::MoveToPlace(GOBJ_PLACE place, BYTE byReason)
{
    DWORD dwResult = 0;
    GOBJ_PLACE& cur = GObj_Place(this);
    if (byReason == 7)
    {
        ChangeRegionLink(NULL, 0, 0);
        if (!GameObjIDAllocator_Assign(g_pCC387C, &place, 0))
            return 0;
        cur = place;
        m_pRegion = NULL;
        m_pRegionLink = NULL;
    }
    else
    {
        if (IsPC() || IsCOS())
            dwResult = GameObjIDAllocator_ResolveMove(g_pCC387C, 1, m_dw38, &cur, &place, 0, this);
        else
            dwResult = GameObjIDAllocator_ResolveMove(g_pCC387C, 0, m_dw38, &cur, &place, 0, this);
        if (dwResult & 0x10000000)
        {
            place = cur;
            AddDisplayEffect(s_szMoveToBadRegion);
            return 0;
        }
    }
    if (!UpdatePlace(place, byReason))
        return 0;
    if (!(dwResult & 1))
        return 2;
    AddDisplayEffect(s_szMoveToCollided);
    return 1;
}

// sub_4858E0: the place is taken when the link of the current region keeps it (or reason 3);
// otherwise the region of the place is entered: a region that refuses a player moves him with
// slot 222 instead (mode 3).
BOOL CGObj::UpdatePlace(GOBJ_PLACE place, BYTE byReason)
{
    void* pRegion = NULL;
    if (!place.dw00)
        return FALSE;
    BOOL bEnterRegion = FALSE;
    BOOL bSetRegion = FALSE;
    GOBJ_PLACE& cur = GObj_Place(this);
    if (m_pRegionLink)
    {
        if (cur.wRegionID != place.wRegionID)
        {
            if (byReason == 3)
                goto Commit;
            if (GObjRegionLink_Slot4(m_pRegionLink, place))
                BSAssertFail();
        }
        if (byReason == 3)
            goto Commit;
        if (GObjRegionLink_Slot4(m_pRegionLink, place))
            goto Commit;
    }
    bEnterRegion = TRUE;
    GetSingleton_CMap();
    pRegion = Map_FindRegion((DWORD*)&m_WorldContext.m_wWorldID, place.wRegionID);
    if (!pRegion)
        return FALSE;
    if (pRegion == m_pRegion)
        goto Commit;
    if (m_pRegion && !CanChangeRegion((DWORD)m_pRegion, (DWORD)pRegion))
        return FALSE;
    if (!GameRegion_Enter(pRegion, this, m_pRegion))
        return FALSE;
    if (GameRegion_Slot11(pRegion))
    {
        bSetRegion = TRUE;
        goto Commit;
    }
    if (!IsPC())
    {
        BSAssertFail();
        return FALSE;
    }
    {
        WORD wRegionID;
        GameRegion_GetID(pRegion, &wRegionID);
        GOBJ_POSITION pos;
        MoveTo((DWORD*)GetWorldID(&pos), wRegionID, place.x, place.y, place.z, 3);
        return TRUE;
    }

Commit:
    cur = place;
    if (bEnterRegion == 1)
    {
        if (!pRegion)
            BSAssertFail();
        if (bSetRegion == 1)
            SetRegion(pRegion);
        void* pLink = GameRegion_GetLink(pRegion, cur);
        if (!pLink)
            BSAssertFail();
        ChangeRegionLink(pLink, bSetRegion, byReason ? byReason : 4);
    }
    return TRUE;
}

// CGObj::vf236 (0x485BB0): the old link is left, the new one entered (with the old link and
// the reason), then slot 299.
BOOL CGObj::ChangeRegionLink(void* pLink, DWORD dwArg2, BYTE byReason)
{
    if (m_pRegionLink)
        GObjRegionLink_Leave(m_pRegionLink, this, pLink);
    if (pLink)
        GObjRegionLink_Enter(pLink, this, m_pRegionLink, byReason);
    SetRegionLink(pLink, dwArg2);
    return TRUE;
}

// CGObj::vf299 (0x484040)
void CGObj::SetRegionLink(void* pLink, DWORD dwArg2)
{
    m_pRegionLink = pLink;
}

// CGObj::vf183 (0x485B80)
WORD CGObj::LeaveWorldReq()
{
    return GameWorldMgr_LeaveWorld(GetSingleton_CGameWorldMgr(), this);
}

// CGObj::vf150 (0x4850D0)
int CGObj::GetWorldLayerData(DWORD dwArg1)
{
    CGameWorldLayer* pLayer = m_WorldContext.m_pLayer;
    if (!pLayer)
        BSAssertFail();
    return GameWorldLayer_GetData(pLayer, dwArg1);
}

// CGObj::vf151 (0x485100)
int CGObj::SetWorldLayerData(DWORD dwArg1, DWORD dwArg2)
{
    CGameWorldLayer* pLayer = m_WorldContext.m_pLayer;
    if (!pLayer)
        BSAssertFail();
    return GameWorldLayer_SetData(pLayer, dwArg1, dwArg2);
}

// CGObj::vf152 (0x485130)
GObjUserMap* CGObj::GetInstanceWorldUsers()
{
    CGameWorldLayer* pLayer = m_WorldContext.m_pLayer;
    if (!pLayer)
        BSAssertFail();
    return GameWorldLayer_GetUsers(pLayer);
}

// CGObj::vf181 (0x485B60)
CEventHandlers* CGObj::GetEventHandlers()
{
    return &m_EventHandlers;
}

// CGObj::vf182 (0x485B70)
CEventHandlers* CGObj::GetWorldLayerEventHandlers()
{
    CGameWorldLayer* pLayer = m_WorldContext.m_pLayer;
    if (!pLayer)
        return NULL;
    return GameWorldLayer_GetEventHandlers(pLayer);
}

// CGObj::vf297 (0x4860B0): slot 81 of every object of the layer.
void CGObj::RaiseEventToWorldUsers(int nEvent, int nArg2, void* pParam)
{
    GObjUserMap* pUsers = GetInstanceWorldUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pObj = it->second;
        if (pObj)
            pObj->RaiseEvent2(nEvent, nArg2, pParam);
    }
}

// CGObj::vf61 (0x485EB0): region and position, packed (GOBJ_ENTRY_POINT).
int CGObj::GetPosInfo(void* pOut)
{
    GOBJ_ENTRY_POINT* pPoint = (GOBJ_ENTRY_POINT*)pOut;
    const GOBJ_PLACE& cur = GObj_Place(this);
    pPoint->wRegionID = cur.wRegionID;
    pPoint->afPos[0] = cur.x;
    pPoint->afPos[1] = cur.y;
    pPoint->afPos[2] = cur.z;
    return (int)pOut;
}

WORD* CGObj::GetRegionID(WORD* pwRegionID)
{
    *pwRegionID = GObj_Place(this).wRegionID;
    return pwRegionID;
}

// The intrinsic of the original (__CIatan2 through __cintrindisp2) takes Z and X of the offset.
float CGObj::GetAngleTo(const float* pPos, WORD wRegionID)
{
    const GOBJ_PLACE& cur = GObj_Place(this);
    float afFrom[3];
    afFrom[0] = cur.x;
    afFrom[1] = cur.y;
    afFrom[2] = cur.z;
    WORD wFromRegion;
    GetRegionID(&wFromRegion);
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, afFrom, pPos, &wFromRegion, &wRegionID);
    return (float)atan2((double)afOffset[2], (double)afOffset[0]);
}

void CGObj::WritePositionAndID(CMsg* pMsg)
{
    GObj_WritePosition(this, pMsg);
    DWORD dwGameID = m_dwGameID;
    pMsg->WriteBytes(&dwGameID, 4);
}

// CGObj::vf293 (0x484FB0)
void CGObj::WriteStateToStream(CByteStream* pStream, int nMode)
{
    pStream->Write<DWORD>(m_dwGameID);
    GObj_WritePositionToStream(this, pStream);
}

// ---------------------------------------------------------------------------------------------
// CGObj: the life state (the block +0x30 belongs to the derived class)

// CGObj::vf124 (0x484A20): 0 resets the time, 2 adds fTime to it.
BYTE CGObj::SetLifeState(BYTE byState, BYTE byArg2, float fTime)
{
    if (!m_pLifeState)
        BSAssertFail();
    if (byState == 0)
        m_fLifeStateTime = 0.0f;
    else if (byState == 2)
        m_fLifeStateTime += fTime;
    if (m_pLifeState)
        *m_pLifeState = byState;
    return byState;
}

// CGObj::vf62 (0x485EE0)
BYTE CGObj::GetLifeState()
{
    return *m_pLifeState;
}

// CGObj::vf232 (0x485EF0)
BYTE CGObj::vf232()
{
    return m_pLifeState[1];
}

// CGObj::vf298 (0x484A60)
int CGObj::vf298(BYTE byValue)
{
    if (m_pLifeState)
        m_pLifeState[1] = byValue;
    return (int)(DWORD_PTR)m_pLifeState;
}

// CGObj::vf218 (0x484CF0)
BYTE CGObj::OnDecayed()
{
    return SetLifeState(3, 0xFF, 0.0f);
}

// CGObj::vf211 (0x484D10): in life state 2 the time runs; at the decay time of the reference
// object slot 218.
void CGObj::Update(float fElapsed)
{
    if (GetLifeState() == 2)
    {
        m_fLifeStateTime += fElapsed;
        if (m_pRecord->m_pRefObj->DecayTime <= m_fLifeStateTime)
            OnDecayed();
    }
}

// CGObj::vf04 (0x485CE0)
WORD CGObj::GetTypeID()
{
    WORD wTypeID;
    return *GetTID(&wTypeID);
}

// ---------------------------------------------------------------------------------------------
// CGObj: the available interactions (+0x130)

// CGObj::vf89 (0x484E40). The original returns the pointer the insert helper leaves in eax.
int CGObj::AddAvailableInteraction(DWORD dwArg1)
{
    int nResult = HasAvailableInteraction((BYTE)dwArg1);
    if (nResult)
        return nResult;
    m_setInteraction.insert((BYTE)dwArg1);
    return 0;
}

// CGObj::vf228 (0x484DF0)
BOOL CGObj::HasAvailableInteraction(BYTE byKind)
{
    return m_setInteraction.find(byKind) != m_setInteraction.end();
}

// CGObj::vf229 (0x484E80): a missing one is asserted.
void CGObj::RemoveAvailableInteraction(BYTE byKind)
{
    std::set<BYTE>::iterator it = m_setInteraction.find(byKind);
    if (it == m_setInteraction.end())
        BSAssertFail();
    else
        m_setInteraction.erase(it);
}

// CGObj::vf227 (0x484F70): sub_484EE0 (object in eax, message in edi: the count as a BYTE,
// then the kinds), then the spawn description with interaction 28.
void CGObj::WriteAvailableInteractions(DWORD dwArg1, CMsg* pMsg)
{
    BYTE byCount = (BYTE)m_setInteraction.size();
    pMsg->WriteBytes(&byCount, 1);
    for (std::set<BYTE>::const_iterator it = m_setInteraction.begin();
         it != m_setInteraction.end(); ++it)
    {
        pMsg->WriteBytes(&*it, 1);
    }
    if (HasAvailableInteraction(0x1C) == 1)
        GObjSpawnInfo_Write(&m_SpawnInfo, pMsg);
}

BOOL CGObj::HasAnyInteraction_8_28_9_30()
{
    return HasAvailableInteraction(8) == 1 || HasAvailableInteraction(0x1C) == 1 ||
           HasAvailableInteraction(9) == 1 || HasAvailableInteraction(0x1E) == 1;
}

// ---------------------------------------------------------------------------------------------
// CGObj: the event handler list (+0x144). Without a list slots 79 .. 83 return what the
// original leaves in eax; 0 here.

// CGObj::vf78 (0x485F00)
void* CGObj::RegisterEventHandler(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3)
{
    if (!m_pEventHandlerList)
    {
        m_pEventHandlerList = GObjEventHandlerList_New();
        GObjEventHandlerList_SetOwner(m_pEventHandlerList, this);
    }
    return GObjEventHandlerList_Register(m_pEventHandlerList, dwArg1, dwArg2, dwArg3);
}

// CGObj::vf79 (0x485F40)
int CGObj::UnregisterEventHandler(DWORD dwArg1)
{
    if (!m_pEventHandlerList)
        return 0;
    return GObjEventHandlerList_Unregister(m_pEventHandlerList, dwArg1);
}

// CGObj::vf80 (0x485F90)
int CGObj::RaiseEvent(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4)
{
    m_dwEventResult = 1;
    if (!m_pEventHandlerList)
        return 0;
    return GObjEventHandlerList_RaiseEvent(m_pEventHandlerList, dwArg1, dwArg2, dwArg3, dwArg4);
}

// CGObj::vf81 (0x485F60)
int CGObj::RaiseEvent2(int nEvent, int nArg2, void* pParam)
{
    m_dwEventResult = 1;
    if (!m_pEventHandlerList)
        return 0;
    return GObjEventHandlerList_RaiseEvent2(m_pEventHandlerList, nEvent, nArg2, pParam);
}

// CGObj::vf82 (0x484030)
int CGObj::SetEventResult(DWORD dwArg1)
{
    m_dwEventResult = dwArg1;
    return (int)dwArg1;
}

// CGObj::vf83 (0x486080)
void* CGObj::RaiseEventSingle(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3)
{
    if (!m_pEventHandlerList)
        return NULL;
    return GObjEventHandlerList_RaiseEventSingle(m_pEventHandlerList, dwArg1, dwArg2, dwArg3);
}

// CGObj::vf148 (0x485FD0): the text at the place of the object on the display window (only
// with the display updates on).
void CGObj::AddDisplayEffect(const char* pszFormat, ...)
{
    if (!g_bDisplayWindowUpdate || !g_pDisplayWindowGame)
        return;
    char szText[0x104];
    va_list args;
    va_start(args, pszFormat);
    int nLength = _vsnprintf_s(szText, 0x104, 0x103, pszFormat, args);
    va_end(args);
    if (nLength < 0 || nLength > 0x103)
    {
        szText[0x103] = 0;
        BSAssertFail();
    }
    else if (nLength == 0x103)
    {
        szText[0x103] = 0;
    }
    if (!g_pDisplayWindowGame)
        BSAssertFail();
    // BUG(GS-383): the formatted text is passed as the format of the display call.
    DisplayWindowGame_AddEffect(g_pDisplayWindowGame, &GObj_Place(this), szText);
}

// ---------------------------------------------------------------------------------------------
// CGObj: the reference object

// The flag tests of the reference object (RefObjCommon::Flags): function, the slot that must
// hold, the bit.
#define GOBJ_REF_FLAG(func, gate, nBit)                                                    \
    int CGObj::func()                                                                       \
    {                                                                                       \
        if (!(gate))                                                                        \
            return 0;                                                                       \
        return (m_pRecord->m_pRefObj->Flags >> nBit) & 1;                                   \
    }

GOBJ_REF_FLAG(CanTrade,  IsItem(), 0)               // 49  0x483D50
GOBJ_REF_FLAG(CanSell,   IsItem() || IsCOS(), 1)    // 50  0x483D80
// BUG(GS-553): bit 3 (0x8) is never set by RefObjCommon::Read; always FALSE.
GOBJ_REF_FLAG(CanBorrow, IsItem(), 3)               // 51  0x483DB0
GOBJ_REF_FLAG(CanDrop,   IsItem(), 4)               // 52  0x483DE0
GOBJ_REF_FLAG(CanPick,   IsItem(), 5)               // 53  0x483E50
GOBJ_REF_FLAG(CanRepair, IsItem(), 6)               // 54  0x483E80
GOBJ_REF_FLAG(CanRevive, IsItem(), 7)               // 55  0x483EB0
GOBJ_REF_FLAG(CanUse,    IsItem(), 8)               // 56  0x483EE0
GOBJ_REF_FLAG(CanThrow,  IsItem(), 9)               // 57  0x483F10
GOBJ_REF_FLAG(CanBeVehicle, IsCOS(), 10)            // 287 0x483F40
GOBJ_REF_FLAG(CanControl, IsCOS(), 11)              // 288 0x483F70
GOBJ_REF_FLAG(CanBorrowFlag80, IsItem(), 12)        // 289 0x483FA0
GOBJ_REF_FLAG(CanBorrowFlag40, IsItem(), 13)        // 290 0x483FD0
GOBJ_REF_FLAG(CanDropFlag2, IsItem() && IsCashItem() != 1, 14) // 286 0x483E10

#undef GOBJ_REF_FLAG

// CGObj::vf276 (0x483B60)
BOOL CGObj::HasFortressID()
{
    return m_dwFortressID != 0;
}

// CGObj::vf278 (0x483BB0)
BOOL CGObj::vf278()
{
    WORD wTypeID;
    return TypeID_Is3_1_13_124(GetTID(&wTypeID));
}

RefTeleLink* CGObj::FindTeleportLink(DWORD dwTargetID)
{
    RefTeleportRow* pTeleport = m_pRecord->m_pRefObj->pTeleport;
    if (!pTeleport)
        return NULL;
    return RefTeleport_FindLink(pTeleport, dwTargetID);
}

// The rate is the WORD +0x20 of the fortress data (+4, asserted).
WORD CGObj::GetFortressTaxRate(DWORD dwGuildID)
{
    if (!m_dwFortressID)
        return 0;
    WORD wRate = 0;
    CSiegeFortress* pFortress =
        SiegeFortressMgr_FindFortress(GetSingleton_CSiegeFortressMgr(), m_dwFortressID);
    if (pFortress)
    {
        if (!*(const BYTE* const*)((const BYTE*)pFortress + 4))
            BSAssertFail();
        wRate = *(const WORD*)(*(const BYTE* const*)((const BYTE*)pFortress + 4) + 0x20);
        if ((short)wRate > 0)
        {
            if (SiegeFortress_GetOwnerGuild(pFortress) &&
                dwGuildID == Guild_GetID(SiegeFortress_GetOwnerGuild(pFortress)))
            {
                wRate = 0;
            }
            else if (SiegeFortress_IsAllianceGuild(pFortress, dwGuildID))
            {
                wRate = 0;
            }
        }
    }
    return wRate;
}

// CGObj::vf291 (0x484000) / vf292 (0x484010): a BYTE from / into the message.
BYTE CGObj::ReadMoveState(CMsg* pMsg)
{
    return pMsg->ReadForwardOnly<BYTE>();
}

void CGObj::WriteMoveState(CMsg* pMsg, BYTE byValue)
{
    pMsg->WriteBytes(&byValue, 1);
}

// ---------------------------------------------------------------------------------------------
// The fortress tax of an object (0x486330 / 0x486390)

void GObj_AddFortressTax(CGObj* pObj, __int64 nAmount)
{
    if (nAmount <= 0 || !pObj->m_dwFortressID)
        return;
    CSiegeFortress* pFortress =
        SiegeFortressMgr_FindFortress(GetSingleton_CSiegeFortressMgr(), pObj->m_dwFortressID);
    if (!pFortress)
        return;
    SiegeFortress_AddTaxIncome(pFortress, nAmount);
    SiegeFortress_Save(0, pFortress);
}

__int64 GObj_GetFortressTax(CGObj* pObj, DWORD dwGuildID, __int64 nAmount)
{
    short nRate = (short)pObj->GetFortressTaxRate(dwGuildID);
    return (__int64)((double)nRate / 100.0 * (double)nAmount);
}

// ---------------------------------------------------------------------------------------------
// The custom teleport capability (slots 77 / 296): the spawn description +0xDC

// CGObj::vf77 (0x4863C0): only structures and NPC NPCs take a (valid) description; it adds
// the available interaction 28 and calls slot 295.
int CGObj::AttachCustomTeleportCapability(DWORD dwArg1)
{
    if (!IsStruct() && !IsNPCNPC())
        return 0;
    if (!m_SpawnInfo.Assign((const GOBJ_SPAWN_INFO*)dwArg1))
        return 0;
    if (!HasAvailableInteraction(28))
        AddAvailableInteraction(28);
    OnCustomTeleportChanged();
    return 1;
}

// CGObj::vf296 (0x486430): drops a set description and the available interaction 28, then
// calls slot 295.
void CGObj::DetachCustomTeleportCapability()
{
    if (!m_SpawnInfo.bSet)
        return;
    m_SpawnInfo.Reset();
    std::set<BYTE>::iterator it = m_setInteraction.find(28);
    if (it != m_setInteraction.end())
        m_setInteraction.erase(it);
    OnCustomTeleportChanged();
}

BOOL GamePoint_IsValid(const GAME_POINT* pPoint)
{
    switch (pPoint->dw00)
    {
    case 0:
        return TRUE;
    case 1:
        return pPoint->dw04 != 0;
    case 2:
        return pPoint->wRegionID != 0;
    default:
        return FALSE;
    }
}

BOOL GamePoint_GetTarget(float* pPos, WORD* pwRegionID, const GAME_POINT* pPoint,
                         WORD* pwWorld, CGObj* pObj)
{
    WORD wWorld;
    switch (pPoint->dw00)
    {
    case 0:
        GObjChar_GetReturnPointB((CGObjChar*)pObj, pwRegionID, pPos, &wWorld);
        pwWorld[0] = wWorld;
        pwWorld[1] = 1;
        return TRUE;
    case 1:
        AJPointRecord_Get48((const AJ_POINT_RECORD*)pPoint->dw04, pPos, pwRegionID, &wWorld);
        pwWorld[0] = wWorld;
        pwWorld[1] = 1;
        return TRUE;
    case 2:
        *(DWORD*)pwWorld = pPoint->dw08;
        *pwRegionID = pPoint->wRegionID;
        pPos[0] = pPoint->x;
        pPos[1] = pPoint->y;
        pPos[2] = pPoint->z;
        return TRUE;
    default:
        BSAssertFail();
        return FALSE;
    }
}

#pragma warning(push)
#pragma warning(disable: 4355)  // the condition keeps a pointer to its description

GOBJ_SPAWN_INFO::GOBJ_SPAWN_INFO()
    : x(this)
{
    Reset();
}

#pragma warning(pop)

GOBJ_SPAWN_X::GOBJ_SPAWN_X(GOBJ_SPAWN_INFO* pOwnerInfo)
{
    pOwner = pOwnerInfo;
    nKind = -1;
    pfnCheck = NULL;
    setID.clear();
    dwValue = 0;
}

BOOL GOBJ_SPAWN_X::IsValid() const
{
    if (pfnCheck || (unsigned int)nKind <= 8)
        return TRUE;
    BSAssertFail();
    return FALSE;
}

BOOL GOBJ_SPAWN_X::Check(CGObj* pObj) const
{
    if (pfnCheck)
        return pfnCheck(pOwner->strName.c_str(), pObj);
    if (!IsValid())
    {
        BSAssertFail();
        return FALSE;
    }
    // The trijob block of a player (+0x1FB4), tested against NULL as the original does.
    BYTE* pTrijob = (BYTE*)&static_cast<CGObjPC*>(pObj)->m_Trijob;
    if ((nKind == GOBJ_SPAWN_TRADER || nKind == GOBJ_SPAWN_HUNTER ||
         nKind == GOBJ_SPAWN_THIEF || nKind == GOBJ_SPAWN_TRADER_THIEF) && !pTrijob)
    {
        BSAssertFail();
        return FALSE;
    }
    switch (nKind)
    {
    case GOBJ_SPAWN_TRADER:
        return TrijobBlock_GetType(pTrijob) == 1;
    case GOBJ_SPAWN_HUNTER:
        return TrijobBlock_GetType(pTrijob) == 2;
    case GOBJ_SPAWN_THIEF:
        return TrijobBlock_GetType(pTrijob) == 3;
    case GOBJ_SPAWN_TRADER_THIEF:
        if (TrijobBlock_GetType(pTrijob) == 1 || TrijobBlock_GetType(pTrijob) == 3)
            return TRUE;
        return FALSE;
    case GOBJ_SPAWN_ID:
        return (DWORD)pObj->GetID64() == dwValue;
    case GOBJ_SPAWN_PARTY:
        return GObjPC_GetPartyID(pObj) == dwValue;
    case GOBJ_SPAWN_GUILD:
        return GObjPC_GetGuildID((CGObjPC*)pObj) == dwValue;
    default:
        {
            DWORD dwID = (DWORD)pObj->GetID64();
            if (setID.find(dwID) != setID.end())
                return nKind == GOBJ_SPAWN_IN_SET;
            return nKind != GOBJ_SPAWN_IN_SET;
        }
    }
}

BOOL GOBJ_SPAWN_X::SetValueFrom(CGObj* pObj)
{
    if (!pObj)
    {
        BSAssertFail();
        return FALSE;
    }
    switch (nKind)
    {
    case GOBJ_SPAWN_TRADER:
    case GOBJ_SPAWN_HUNTER:
    case GOBJ_SPAWN_THIEF:
    case GOBJ_SPAWN_TRADER_THIEF:
        dwValue = 0xFFFFFFFF;
        break;
    case GOBJ_SPAWN_ID:
        dwValue = (DWORD)pObj->GetID64();
        break;
    case GOBJ_SPAWN_PARTY:
        dwValue = GObjPC_GetPartyID(pObj);
        break;
    case GOBJ_SPAWN_GUILD:
        dwValue = GObjPC_GetGuildID((CGObjPC*)pObj);
        break;
    default:
        break;
    }
    return dwValue != 0;
}

int GOBJ_SPAWN_X::GetKind() const
{
    switch (nKind)
    {
    case 2: return 2;
    case 3: return 3;
    case 4: return 4;
    case 5: return 5;
    case 6: return 6;
    case 7: return 7;
    case 8: return 8;
    default: return 1;
    }
}

void GOBJ_SPAWN_INFO::Reset()
{
    strName.assign("Nonamed", 7);
    vecPoint.clear();
    x.nKind = -1;
    x.pfnCheck = NULL;
    x.setID.clear();
    x.dwValue = 0;
    bSet = FALSE;
}

BOOL GOBJ_SPAWN_INFO::IsValid() const
{
    if (!x.IsValid())
        return FALSE;
    int nCount = (int)vecPoint.size();
    if (nCount == 0)
        return FALSE;
    for (int i = 0; i < nCount; ++i)
    {
        if (!GamePoint_IsValid(&vecPoint.at(i)))
            return FALSE;
    }
    return TRUE;
}

BOOL GOBJ_SPAWN_INFO::Assign(const GOBJ_SPAWN_INFO* pSource)
{
    if (!pSource->IsValid())
        return FALSE;
    strName.assign(pSource->strName, 0, std::string::npos);
    vecPoint = pSource->vecPoint;
    x = pSource->x;     // sub_486950: the owner is copied too
    bSet = TRUE;
    return TRUE;
}

BOOL GOBJ_SPAWN_INFO::Check(CGObj* pObj) const
{
    if (!bSet)
    {
        BSAssertFail();
        return FALSE;
    }
    return x.Check(pObj) != FALSE;
}

BOOL GOBJ_SPAWN_INFO::GetTarget(int nIndex, CGObj* pObj, WORD* pwWorld, WORD* pwRegionID,
                                float* pPos) const
{
    if (!bSet)
    {
        BSAssertFail();
        return FALSE;
    }
    int nCount = (int)vecPoint.size();
    if (nIndex < 0 || nIndex >= nCount || !x.Check(pObj))
        return FALSE;
    GamePoint_GetTarget(pPos, pwRegionID, &vecPoint.at(nIndex), pwWorld, pObj);
    return TRUE;
}

void __stdcall GObjSpawnInfo_Write(GOBJ_SPAWN_INFO* pInfo, CMsg* pMsg)
{
    BYTE byValue = (BYTE)pInfo->vecPoint.size();
    pMsg->WriteBytes(&byValue, 1);
    for (unsigned int i = 0; i < pInfo->vecPoint.size(); ++i)
    {
        switch (pInfo->vecPoint.at(i).dw00)
        {
        case 0:
            byValue = 0;
            pMsg->WriteBytes(&byValue, 1);
            break;
        case 1:
            if (!pInfo->vecPoint.at(i).dw04)
            {
                BSAssertFail();
                break;
            }
            byValue = 1;
            pMsg->WriteBytes(&byValue, 1);
            // The code name of the point record (std::string at +4).
            *pMsg << *(const std::string*)((const BYTE*)pInfo->vecPoint.at(i).dw04 + 4);
            break;
        case 2:
            {
                byValue = 2;
                pMsg->WriteBytes(&byValue, 1);
                pMsg->WriteBytes(&pInfo->vecPoint.at(i).wRegionID, 2);
                int nX = 0;
                int nY = 0;
                int nZ = 0;
                nX = (int)pInfo->vecPoint.at(i).x;
                nY = (int)pInfo->vecPoint.at(i).y;
                nZ = (int)pInfo->vecPoint.at(i).z;
                pMsg->WriteBytes(&nX, 4);
                pMsg->WriteBytes(&nY, 4);
                pMsg->WriteBytes(&nZ, 4);
            }
            break;
        default:
            BSAssertFail();
            break;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Distance, position and direction

BOOL GObj_IsInRange(CGObj* pObj, CGObj* pOther, float fRange)
{
    GOBJ_POSITION posObj;
    GOBJ_POSITION posOther;
    const GOBJ_POSITION* pPosObj = pObj->GetWorldID(&posObj);
    if (*(const DWORD*)pPosObj != *(const DWORD*)pOther->GetWorldID(&posOther))
        return FALSE;
    const GOBJ_PLACE& placeOther = GObj_Place(pOther);
    const GOBJ_PLACE& placeObj = GObj_Place(pObj);
    float afTo[3] = { placeOther.x, placeOther.y, placeOther.z };
    float afFrom[3] = { placeObj.x, placeObj.y, placeObj.z };
    WORD wOtherRegion;
    WORD wObjRegion;
    const WORD* pwOtherRegion = pOther->GetRegionID(&wOtherRegion);
    const WORD* pwObjRegion = pObj->GetRegionID(&wObjRegion);
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, afFrom, afTo, pwObjRegion, pwOtherRegion);
    float fSquare = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0] +
                    afOffset[2] * afOffset[2];
    if (fRange < (float)sqrt(fSquare))
        return FALSE;
    return TRUE;
}

// CGObj::vf195 (0x486EA0): a monster whose reference has bit 0 of SpecialFlag2 set.
int CGObj::IsChinsTombMonster()
{
    if (IsMonster() && (m_pRecord->m_pRefObj->SpecialFlag2 & 1))
        return 1;
    return 0;
}

// The radians become degrees as a float, then 0 .. 360 degrees 0 .. 65535 (truncated).
GOBJ_POS_ANGLE::GOBJ_POS_ANGLE(const float* pPos, float fAngle)
{
    if (fAngle < 0.0f)
        fAngle = (float)(fAngle + 6.283185482025146);
    x = pPos[0];
    y = pPos[1];
    z = pPos[2];
    float fDegree = (float)(fAngle * 57.295780181884766);
    wAngle = (WORD)(int)(fDegree / 360.0 * 65535.0);
}

float GameMath_Atan2(float fY, float fX)
{
    return (float)atan2((double)fY, (double)fX);
}

void GObj_WritePosition(CGObj* pObj, CMsg* pMsg)
{
    float fAngle = (float)atan2((double)pObj->m_vDir[2], (double)pObj->m_vDir[0]);
    GOBJ_POS_ANGLE pos(&GObj_Place(pObj).x, fAngle);
    pMsg->WriteBytes(&GObj_Place(pObj).wRegionID, 2);
    pMsg->WriteBytes(&pos, 0x0E);
}

void GObj_WritePositionToStream(CGObj* pObj, CByteStream* pStream)
{
    float fAngle = (float)atan2((double)pObj->m_vDir[2], (double)pObj->m_vDir[0]);
    GOBJ_POS_ANGLE pos(&GObj_Place(pObj).x, fAngle);
    pStream->Write<WORD>(GObj_Place(pObj).wRegionID).Write<GOBJ_POS_ANGLE>(pos);
}

// ---------------------------------------------------------------------------------------------
// Reference lookups

DWORD GameReferenceData_FindFortressID(CGameReferenceData* pRef,
                                       const std::string& strCodeName)
{
    const CReferenceData::RefSiegeFortressVector& vec =
        ((CReferenceData*)pRef)->m_vecSiegeFortress;
    for (CReferenceData::RefSiegeFortressVector::const_iterator it = vec.begin();
         it != vec.end(); ++it)
    {
        const char* pszName = (*it)->CodeName128.c_str();
        const char* pszFind = strCodeName.c_str();
        if (CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszName,
                           lstrlenA(pszName), pszFind, lstrlenA(pszFind)) == CSTR_EQUAL)
        {
            return (*it)->FortressID;
        }
    }
    return 0;
}

RefTeleLink* RefTeleport_FindLink(RefTeleportRow* pTeleport, DWORD dwTargetID)
{
    for (unsigned int i = 0; i < pTeleport->vecLink.size(); ++i)
    {
        if (pTeleport->vecLink.at(i)->pTargetTeleport->ID == dwTargetID)
            return pTeleport->vecLink.at(i);
    }
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// The TypeID tests (0x488DB0 .. 0x489440): bit 1, TypeID1 .. 4 (-1: any)

#define GOBJ_TYPEID_TEST(Name, bBit1, nTID1, nTID2, nTID3, nTID4)                           \
    BOOL Name(const WORD* pwTypeID)                                                         \
    {                                                                                       \
        return TypeID_Is(*pwTypeID, bBit1, nTID1, nTID2, nTID3, nTID4);                     \
    }

GOBJ_TYPEID_TEST(TypeID_Is3_3_3_10, FALSE, 3, 3, 3, 10)    // sub_488DB0
GOBJ_TYPEID_TEST(TypeID_Is3_3_14_1, FALSE, 3, 3, 14, 1)    // sub_488E70
GOBJ_TYPEID_TEST(TypeID_Is4_1,      FALSE, 4, 1, -1, -1)   // sub_488F00
GOBJ_TYPEID_TEST(TypeID_Is3_1_6,    FALSE, 3, 1, 6, -1)    // sub_488FB0
GOBJ_TYPEID_TEST(TypeID_Is3_3_1_2,  FALSE, 3, 3, 1, 2)     // sub_489070
GOBJ_TYPEID_TEST(TypeID_Is3_3_1_1,  FALSE, 3, 3, 1, 1)     // sub_4890B0
GOBJ_TYPEID_TEST(TypeID_Is3_3_4,    FALSE, 3, 3, 4, -1)    // sub_4890F0
GOBJ_TYPEID_TEST(TypeID_Is3_3_3,    FALSE, 3, 3, 3, -1)    // sub_489120
GOBJ_TYPEID_TEST(TypeID_Is4_2,      FALSE, 4, 2, -1, -1)   // sub_489150
GOBJ_TYPEID_TEST(TypeID_Is1_2_5_6,  TRUE,  1, 2, 5, 6)     // sub_489170
GOBJ_TYPEID_TEST(TypeID_Is1_2_5_5,  TRUE,  1, 2, 5, 5)     // sub_4891B0
GOBJ_TYPEID_TEST(TypeID_Is1_2_3_1,  TRUE,  1, 2, 3, 1)     // sub_489310
GOBJ_TYPEID_TEST(TypeID_Is1_2_3_2,  TRUE,  1, 2, 3, 2)     // sub_489350
GOBJ_TYPEID_TEST(TypeID_Is1_2_1_3,  TRUE,  1, 2, 1, 3)     // sub_489390
GOBJ_TYPEID_TEST(TypeID_Is1_2_1_2,  TRUE,  1, 2, 1, 2)     // sub_4893D0
GOBJ_TYPEID_TEST(TypeID_Is1_2_1,    TRUE,  1, 2, 1, -1)    // sub_489410
GOBJ_TYPEID_TEST(TypeID_Is1_2_2,    TRUE,  1, 2, 2, -1)    // sub_489440
GOBJ_TYPEID_TEST(TypeID_Is3_3_1_8,  FALSE, 3, 3, 1, 8)     // sub_51DC30 (part 43)

#undef GOBJ_TYPEID_TEST

// The tests with a list of TypeID3 / TypeID4 values.
BOOL TypeID_Is3_1_13_124(const WORD* pwTypeID)
{
    WORD wTypeID = *pwTypeID;
    if (!TypeID_Is(wTypeID, FALSE, 3, 1, 13, -1))
        return FALSE;
    WORD wTID4 = (WORD)(wTypeID >> 11);
    return wTID4 == 1 || wTID4 == 2 || wTID4 == 4;
}

// sub_51DC70 (TypeID in eax; part 43, sub_510980): TypeID 3-3-12 with TypeID4 1, 2 or 3.
BOOL TypeID_Is3_3_12_1to3(const WORD* pwTypeID)
{
    WORD wTypeID = *pwTypeID;
    if (!TypeID_Is(wTypeID, FALSE, 3, 3, 12, -1))
        return FALSE;
    WORD wTID4 = (WORD)(wTypeID >> 11);
    return wTID4 == 1 || wTID4 == 2 || wTID4 == 3;
}

BOOL TypeID_IsArmor(const WORD* pwTypeID)
{
    WORD wTypeID = *pwTypeID;
    if (!TypeID_Is(wTypeID, FALSE, 3, 1, -1, -1))
        return FALSE;
    WORD wTID3 = (WORD)((wTypeID >> 7) & 0xF);
    return wTID3 == 2 || wTID3 == 3 || wTID3 == 1 || wTID3 == 10 || wTID3 == 11 || wTID3 == 9;
}

BOOL TypeID_IsShield(const WORD* pwTypeID)
{
    WORD wTypeID = *pwTypeID;
    if (!TypeID_Is(wTypeID, FALSE, 3, 1, 4, -1))
        return FALSE;
    WORD wTID4 = (WORD)(wTypeID >> 11);
    return wTID4 == 1 || wTID4 == 2;
}

BOOL TypeID_Is3_1_7_123(const WORD* pwTypeID)
{
    WORD wTypeID = *pwTypeID;
    if (!TypeID_Is(wTypeID, FALSE, 3, 1, 7, -1))
        return FALSE;
    WORD wTID4 = (WORD)(wTypeID >> 11);
    return wTID4 == 1 || wTID4 == 2 || wTID4 == 3;
}
