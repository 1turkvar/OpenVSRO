#include "GameServer/GObjPC_TailHelpers.h"

#include <hash_map>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "GameServer/GItemExpendableUse.h"  // GObjPC_RegisterCollectionBookItem
#include "GameServer/GObjPC.h"
#include "GameServer/LogBuilder.h"          // GObjPC_GetService11Days
#include "GameServer/OpenMarket.h"          // GOBJ_SERVICE_SET

namespace
{

// The service kind of sub_4F2B10 and the seconds of a day.
const BYTE SERVICE_KIND_11 = 11;
const int SECONDS_PER_DAY = 86400;

// The hash map +0xB0C of the game reference data (the value of a code name).
typedef stdext::hash_map<std::string, DWORD> GameRefNameMapB0C;

inline GameRefNameMapB0C* GameReferenceData_GetB0C(CGameReferenceData* pRef)
{
    return (GameRefNameMapB0C*)((BYTE*)pRef + 0xB0C);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The collection book of the player (PC_BLOCK_22C0, +0x22C0)

// sub_4F2A80
BOOL GObjPC_RegisterCollectionBookItem(CGObjChar* pPC, const char* pszCodeName)
{
    return CollectionBook_RegisterItem(&static_cast<CGObjPC*>(pPC)->m_Block22C0, pszCodeName);
}

// CGObjPC::vf207 (0x4F2AB0)
int CGObjPC::IsAccomplishedCollectionBook_Theme(DWORD dwArg1)
{
    return CollectionBook_IsThemeAccomplished(dwArg1, &m_Block22C0);
}

// CGObjPC::vf208 (0x4F2A90): the theme by its code name.
int CGObjPC::IsAccomplishedCollectionBook_Theme2(DWORD dwArg1)
{
    return CollectionBook_IsThemeAccomplishedByName((const char*)dwArg1, &m_Block22C0);
}

// CGObjPC::vf209 (0x4F2AF0): the theme ID, then the slot.
int CGObjPC::IsRegisteredCollectionBook_Item(DWORD dwArg1, DWORD dwArg2)
{
    return CollectionBook_IsItemRegistered(dwArg2, dwArg1, &m_Block22C0);
}

// CGObjPC::vf210 (0x4F2AD0): the item by its code name.
int CGObjPC::IsRegisteredCollectionBook_Item2(DWORD dwArg1)
{
    return CollectionBook_IsItemRegisteredByName((const char*)dwArg1, &m_Block22C0);
}

// ---------------------------------------------------------------------------------------------
// Helpers

// sub_4F2B10: the time of the first service of kind 11 in whole days.
int GObjPC_GetService11Days(CGObjPC* pPC)
{
    GOBJ_SERVICE_ENTRY* pEntry =
        GObjServiceSet_FindByKind((GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr, SERVICE_KIND_11);
    if (!pEntry)
        return 0;
    return GServiceItem_Slot30(pEntry->pItem) / SECONDS_PER_DAY;
}

GAMEWORLD_CREATE_REQUEST::GAMEWORLD_CREATE_REQUEST()
{
    wWorldID = 1;
    wLayer = 1;
}

GAMEWORLD_CREATE_REQUEST::~GAMEWORLD_CREATE_REQUEST()
{
}

void Msg_WriteWordByteByte(const BYTE* pData, CMsg* pMsg)
{
    pMsg->WriteBytes(pData, 2);
    pMsg->WriteBytes(pData + 2, 1);
    pMsg->WriteBytes(pData + 3, 1);
}

BOOL TypeID_Is4_1_1_1(const WORD* pwTypeID)
{
    WORD w = *pwTypeID;
    return !(w & 2) && (w & 0x1C) == 0x10 && (w & 0x60) == 0x20 && (w & 0x780) == 0x80 &&
           (w & 0xF800) == 0x800;
}

DWORD* SystemTime_Pack(const SYSTEMTIME* pTime, DWORD* pdwOut)
{
    DWORD dw = ((DWORD)pTime->wSecond << 6) | (pTime->wMinute & 0x3F);
    dw = (dw << 5) | (pTime->wHour & 0x1F);
    dw = (dw << 5) | (pTime->wDay & 0x1F);
    dw = (dw << 4) | (pTime->wMonth & 0x0F);
    dw = (dw << 6) | ((pTime->wYear - 16) & 0x3F);
    *pdwOut = dw;
    return pdwOut;
}

DWORD Vector3C_Front(const void* pObj)
{
    const std::vector<DWORD>& vec = *(const std::vector<DWORD>*)((const BYTE*)pObj + 0x3C);
    if (vec.empty())
        return 0;
    return vec.front();
}

void* DwordPtrMap_Find(DwordPtrMap* pMap, DWORD dwKey)
{
    DwordPtrMap::iterator it = pMap->find(dwKey);
    if (it == pMap->end())
        return NULL;
    return it->second;
}

DWORD GameReferenceData_FindB0CByName(const char* pszName, CGameReferenceData* pRef)
{
    GameRefNameMapB0C* pMap = GameReferenceData_GetB0C(pRef);
    GameRefNameMapB0C::iterator it = pMap->find(std::string(pszName));
    if (it == pMap->end())
        return 0;
    return it->second;
}
