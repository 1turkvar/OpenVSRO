#include "GameServer/GObj.h"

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
