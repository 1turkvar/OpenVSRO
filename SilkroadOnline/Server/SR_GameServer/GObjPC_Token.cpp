#include "SR_GameServer/GObjPC_Token.h"

#include <map>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/StorageUpdate.h"

namespace
{

// The inventory slots before the first bag slot (the equipment).
const int INVENTORY_FIRST_BAG_SLOT = 13;

// The sub-update of a used token stack.
const BYTE TOKEN_UPDATE_OPERATION = 0x0F;

// The code name of the token item of a kind (6 .. 10), NULL (asserted) for another kind.
const char* TokenKind_GetItemName(int nKind)
{
    switch (nKind)
    {
    case 6:     return "ITEM_ETC_SD_TOKEN_01";
    case 7:     return "ITEM_ETC_SD_TOKEN_02";
    case 8:     return "ITEM_ETC_SD_TOKEN_03";
    case 9:     return "ITEM_ETC_SD_TOKEN_04";
    case 10:    return "ITEM_ETC_ARENA_COIN";
    default:
        BSAssertFail();
        return NULL;
    }
}

// TypeID 3-3-5-1 (the token items).
inline BOOL TypeID_IsToken(WORD wTypeID)
{
    return !(wTypeID & 2) && (wTypeID & 0x1C) == 0x0C && (wTypeID & 0x60) == 0x60 &&
           (wTypeID & 0x780) == 0x280 && (wTypeID & 0xF800) == 0x800;
}

} // namespace

std::vector<GOBJPC_TOKEN>* __stdcall GObjPC_GetTokens(CGObjPC* pPC, int nKind, int bRefresh)
{
    const char* pszName = TokenKind_GetItemName(nKind);
    GObjPCTokenMap& mapToken = pPC->m_mapToken;

    if (bRefresh == 1)
    {
        std::vector<GOBJPC_TOKEN> vecToken;
        int nSize = pPC->m_Inventory.m_nSize;
        for (int nSlot = INVENTORY_FIRST_BAG_SLOT; nSlot < nSize; ++nSlot)
        {
            CGItem* pItem = pPC->GetInventoryItem(nSlot);
            if (!pItem)
                continue;
            WORD wTypeID;
            if (!TypeID_IsToken(*pItem->GetTID(&wTypeID)))
                continue;
            const char* pszCodeName = pItem->GetCodeName();
            int nNameLen = lstrlenA(pszName);
            if (CompareStringA(LOCALE_USER_DEFAULT, 0, pszCodeName, lstrlenA(pszCodeName), pszName,
                               nNameLen) != CSTR_EQUAL)
                continue;
            GOBJPC_TOKEN token;
            token.nSlot = nSlot;
            token.pItem = pItem;
            token.nCount = pItem->GetStockCount();
            vecToken.push_back(token);
        }

        // BUG(GS-732): an empty search keeps the stacks of the last search.
        GObjPCTokenMap::iterator it = mapToken.find((DWORD)nKind);
        if (it == mapToken.end())
        {
            if (!vecToken.empty())
                mapToken.insert(std::make_pair((DWORD)nKind, vecToken));
        }
        else if (!vecToken.empty())
        {
            mapToken.erase(it);
            mapToken.insert(std::make_pair((DWORD)nKind, vecToken));
        }
    }

    GObjPCTokenMap::iterator it = mapToken.find((DWORD)nKind);
    if (it == mapToken.end())
        return NULL;
    return &it->second;
}

void GObjPC_ReleaseTokens(CGObjPC* pPC)
{
    GObjPCTokenMap& mapToken = pPC->m_mapToken;
    for (GObjPCTokenMap::iterator it = mapToken.begin(); it != mapToken.end(); ++it)
    {
        // A copy of the stacks is emptied; the entry itself is left as it is.
        std::vector<GOBJPC_TOKEN> vecToken;
        vecToken = it->second;
        vecToken.erase(vecToken.begin(), vecToken.end());
    }
    mapToken.clear();
}

void GObjPC_PayWithTokens(CGObjPC* pPC, STORAGE_UPDATE* pUpdate, int nKind)
{
    std::vector<GOBJPC_TOKEN>* pTokens = GObjPC_GetTokens(pPC, nKind, 0);
    __int64 nRemain = pUpdate->m_List.anValue[nKind];
    // BUG(GS-731): a player without stacks of the kind dereferences NULL.
    size_t nCount = pTokens->size();
    for (size_t i = 0; i < nCount; ++i)
    {
        STORAGE_UPDATE update;
        update.m_pPC = pPC;
        update.m_pPC2 = pPC;
        update.m_byOperation = TOKEN_UPDATE_OPERATION;
        update.m_bySrcSlot = (BYTE)pTokens->at(i).nSlot;
        update.m_adwParam[1] = pTokens->at(i).pItem->GetRefObjID();
        update.m_adwParam[2] = (WORD)nKind | ((DWORD)(WORD)pTokens->at(i).nCount << 16);
        update.m_adwParam[3] = 2;
        update.m_nItemSerial = pTokens->at(i).pItem->GetSerial();
        update.m_by08 = 8;

        GOBJPC_TOKEN& token = pTokens->at(i);
        if (nRemain < (__int64)(DWORD)token.nCount)
        {
            token.nCount -= (DWORD)nRemain;
            update.m_wCount = (WORD)token.nCount;
            pTokens->at(i).pItem->AddStockCount(-(int)(DWORD)nRemain);
            pTokens->at(i).pItem->ClearDirty(2);
            nRemain = 0;
        }
        else
        {
            nRemain -= (DWORD)token.nCount;
            token.nCount = 0;
            update.m_wCount = 0;
            pTokens->at(i).pItem = NULL;
            GStorage_RemoveItem(&pPC->m_Inventory, pTokens->at(i).nSlot);
        }
        pUpdate->m_vecSub.push_back(update);
        if (nRemain == 0)
            break;
    }
}
