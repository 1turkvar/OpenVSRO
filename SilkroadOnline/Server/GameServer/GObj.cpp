#include "GameServer/GObj.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/FleaMarket.h"
#include "GameServer/Game.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/MapFind.h"
#include "GameServer/OpenMarket.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"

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
    return MapFindValue(GetSingleton_CGame()->m_map229C, dwCharID);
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
    *(DWORD*)pOut = *(const DWORD*)(m_WorldContext + 4);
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
BYTE CGObj::vf226()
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
GOBJ_TID_PREDICATE(vf237,               TRUE,  1,  2,  1,  2)   // 237 0x482640
GOBJ_TID_PREDICATE(vf238,               TRUE,  1,  2,  1,  1)   // 238 0x482690
GOBJ_TID_PREDICATE(vf239,               TRUE,  1,  2,  1,  3)   // 239 0x4826E0
GOBJ_TID_PREDICATE(vf240,               TRUE,  1,  2,  1,  5)   // 240 0x482730
GOBJ_TID_PREDICATE(IsCOS,               TRUE,  1,  2,  3, -1)   // 11  0x4827B0
GOBJ_TID_PREDICATE(IsCart,              TRUE,  1,  2,  3,  2)   // 12  0x4827F0
GOBJ_TID_PREDICATE(IsVehicle,           TRUE,  1,  2,  3,  1)   // 13  0x482840
GOBJ_TID_PREDICATE(vf270,               TRUE,  1,  2,  3,  3)   // 270 0x4838E0
GOBJ_TID_PREDICATE(vf271,               TRUE,  1,  2,  3,  4)   // 271 0x483930
GOBJ_TID_PREDICATE(IsMercenary,         TRUE,  1,  2,  3,  5)   // 15  0x483980
GOBJ_TID_PREDICATE(vf241,               TRUE,  1,  2,  4, -1)   // 241 0x482890
GOBJ_TID_PREDICATE(vf242,               TRUE,  1,  2,  4,  1)   // 242 0x4828D0
GOBJ_TID_PREDICATE(vf244,               TRUE,  1,  2,  4,  2)   // 244 0x482970
GOBJ_TID_PREDICATE(vf245,               TRUE,  1,  2,  4,  3)   // 245 0x4829C0
GOBJ_TID_PREDICATE(vf243,               TRUE,  1,  2,  4,  4)   // 243 0x482920
GOBJ_TID_PREDICATE(vf248,               TRUE,  1,  2,  5, -1)   // 248 0x482AB0
GOBJ_TID_PREDICATE(vf249,               TRUE,  1,  2,  5,  1)   // 249 0x482AF0
GOBJ_TID_PREDICATE(vf250,               TRUE,  1,  2,  5,  2)   // 250 0x482B40
GOBJ_TID_PREDICATE(vf251,               TRUE,  1,  2,  5,  3)   // 251 0x482B90
GOBJ_TID_PREDICATE(vf252,               TRUE,  1,  2,  5,  4)   // 252 0x482BE0
GOBJ_TID_PREDICATE(vf253,               TRUE,  1,  2,  5,  5)   // 253 0x482C30
GOBJ_TID_PREDICATE(vf254,               TRUE,  1,  2,  5,  6)   // 254 0x482C80
// Structures (TypeID1 4)
GOBJ_TID_PREDICATE(IsStruct,            FALSE, 4, -1, -1, -1)   // 17  0x482D20
GOBJ_TID_PREDICATE(IsTeleportGate,      FALSE, 4,  1, -1, -1)   // 37  0x483490
GOBJ_TID_PREDICATE(vf256,               FALSE, 4,  2, -1, -1)   // 256 0x482D50
// Items (TypeID1 3): equipment (TypeID2 1)
GOBJ_TID_PREDICATE(IsEquip,             FALSE, 3,  1, -1, -1)   // 33  0x483210
GOBJ_TID_PREDICATE(IsWeapon,            FALSE, 3,  1,  6, -1)   // 34  0x4833E0
GOBJ_TID_PREDICATE(IsBow,               FALSE, 3,  1,  6,  6)   // 40  0x4835D0
GOBJ_TID_PREDICATE(IsCrossBow,          FALSE, 3,  1,  6, 12)   // 41  0x483620
GOBJ_TID_PREDICATE(vf255,               FALSE, 3,  1,  6, 16)   // 255 0x482CD0
GOBJ_TID_PREDICATE(vf260,               FALSE, 3,  1,  7, -1)   // 260 0x483240
GOBJ_TID_PREDICATE(vf262,               FALSE, 3,  1,  7,  1)   // 262 0x4832A0
GOBJ_TID_PREDICATE(vf263,               FALSE, 3,  1,  7,  2)   // 263 0x4832F0
GOBJ_TID_PREDICATE(vf264,               FALSE, 3,  1,  7,  3)   // 264 0x483340
GOBJ_TID_PREDICATE(IsFreeBattleEquip,   FALSE, 3,  1,  7,  5)   // 45  0x483800
GOBJ_TID_PREDICATE(vf265,               FALSE, 3,  1, 13,  4)   // 265 0x483390
// Items: containers (TypeID2 2)
GOBJ_TID_PREDICATE(IsContainerItem,     FALSE, 3,  2, -1, -1)   // 20  0x4839D0
GOBJ_TID_PREDICATE(IsContainerSummonerItem, FALSE, 3, 2, 1, -1) // 21  0x483A00
// Items: expendables (TypeID2 3)
GOBJ_TID_PREDICATE(IsItem,              FALSE, 3, -1, -1, -1)   // 18  0x482D80
GOBJ_TID_PREDICATE(IsExpendables,       FALSE, 3,  3, -1, -1)   // 19  0x482DB0
GOBJ_TID_PREDICATE(IsHPPotion,          FALSE, 3,  3,  1,  1)   // 28  0x483030
GOBJ_TID_PREDICATE(IsMPPotion,          FALSE, 3,  3,  1,  2)   // 29  0x483080
GOBJ_TID_PREDICATE(IsElixir,            FALSE, 3,  3,  1,  3)   // 30  0x4830D0
GOBJ_TID_PREDICATE(vf247,               FALSE, 3,  3,  1, 10)   // 247 0x482A60
GOBJ_TID_PREDICATE(IsScroll,            FALSE, 3,  3,  3, -1)   // 24  0x482F10
GOBJ_TID_PREDICATE(IsTownPortal,        FALSE, 3,  3,  3,  1)   // 32  0x4831C0
GOBJ_TID_PREDICATE(IsSummonScroll,      FALSE, 3,  3,  3,  2)   // 42  0x483670
GOBJ_TID_PREDICATE(IsBullet,            FALSE, 3,  3,  4, -1)   // 25  0x482F50
GOBJ_TID_PREDICATE(IsArrow,             FALSE, 3,  3,  4,  1)   // 26  0x482F90
GOBJ_TID_PREDICATE(IsBolt,              FALSE, 3,  3,  4,  2)   // 27  0x482FE0
GOBJ_TID_PREDICATE(vf259,               FALSE, 3,  3,  5,  1)   // 259 0x483170
GOBJ_TID_PREDICATE(vf246,               FALSE, 3,  3,  6,  2)   // 246 0x482A10
GOBJ_TID_PREDICATE(IsSpecialty,         FALSE, 3,  3,  8, -1)   // 22  0x482DE0
GOBJ_TID_PREDICATE(vf258,               FALSE, 3,  3,  8,  1)   // 258 0x482E70
GOBJ_TID_PREDICATE(vf257,               FALSE, 3,  3,  8,  2)   // 257 0x482E20
GOBJ_TID_PREDICATE(IsQuest_n_EventItem, FALSE, 3,  3,  9, -1)   // 46  0x483850
GOBJ_TID_PREDICATE(IsReinforceRecipe,   FALSE, 3,  3, 10,  1)   // 43  0x4836C0
GOBJ_TID_PREDICATE(IsReinforceProbUP,   FALSE, 3,  3, 10,  2)   // 44  0x4837B0
GOBJ_TID_PREDICATE(vf268,               FALSE, 3,  3, 10,  4)   // 268 0x483710
GOBJ_TID_PREDICATE(vf272,               FALSE, 3,  3, 14, -1)   // 272 0x483A40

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
GOBJ_TID3_PREDICATE(vf266,       1,  2, 10)     // 266 0x483530
GOBJ_TID3_PREDICATE(vf267,       1,  3, 11)     // 267 0x483580
GOBJ_TID3_PREDICATE(vf269,       3, 10, 11)     // 269 0x483760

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
BOOL CGObj::vf261()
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
