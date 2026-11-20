#include "GameServer/GItemContainer.h"

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RecordT.h"
#include "GameServer/GObjFactory.h"

// ---------------------------------------------------------------------------------------------
// CGItemContainer

CGItemContainer::CGItemContainer()
{
}

CGItemContainer::~CGItemContainer()
{
}

void CGItemContainer::Reset()
{
    CGItem::Reset();
}

BOOL CGItemContainer::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                                 DWORD dwArg4, DWORD dwArg5)
{
    return CGItem::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5) != 0;
}

void CGItemContainer::Release()
{
    CGItem::Release();
}

CGObj* CGItemContainer::CloneItem(const DWORD* pdwPlace)
{
    CGObj* pClone = CGObj::CloneItem(pdwPlace);
    if (pClone)
    {
        CInstanceItem* pRecord = static_cast<CInstanceItem*>(pClone->m_pRecord);
        DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->Data, 0, 2);
        pRecord->m_qwDirty = 0;
    }
    return pClone;
}

int CGItemContainer::vf301(WORD* pwError)
{
    *pwError = 3;
    return 0;
}

int CGItemContainer::vf302(WORD* pwError)
{
    *pwError = 3;
    return 0;
}

void CGItemContainer::SetOwner(CGObj* pOwner)
{
    CGItem::SetOwner(pOwner);
}

// ---------------------------------------------------------------------------------------------
// CGItemCOSSummoner

CGItemCOSSummoner::CGItemCOSSummoner()
{
}

CGItemCOSSummoner::~CGItemCOSSummoner()
{
}

void CGItemCOSSummoner::vf213(CGObj** ppObj)
{
    CGObj* pObj = *ppObj;
    if (!pObj)
        return;
    if (pObj->m_by140)
    {
        pObj->m_by140 = 0;
        pObj->Release();
        g_COSSummonerPool.Free(static_cast<CGItemCOSSummoner*>(pObj));
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "CGItemCOSSummoner");
        BSAssertFail();
    }
    *ppObj = NULL;
}

void CGItemCOSSummoner::Release()
{
    if (!m_CharData.IsEmpty())
        m_CharData.Release();
    CGItemContainer::Release();
}

BYTE CGItemCOSSummoner::vf328(BYTE byFlags)
{
    if (!(byFlags & 1))
        return 4;
    if (byFlags & 2)
        return 2;
    return 3;
}

// sub_492B70 (the factory's TypeID 3-2-1): a COS summoner from the pool, reset and in use.
CGObj* GObjPool_New3_2_1()
{
    CGItemCOSSummoner* pItem = g_COSSummonerPool.Alloc();
    pItem->Reset();
    pItem->m_by140 = 1;
    return pItem;
}
