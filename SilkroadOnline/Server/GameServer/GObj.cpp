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
