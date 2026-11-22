#include "SR_GameServer/GItemContainer.h"

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RecordT.h"
#include "SR_GameServer/GItemCOSSummoner.h"
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/GObjPoolT.h"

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

int CGItemContainer::CheckUnequip(WORD* pwError)
{
    *pwError = 3;
    return 0;
}

int CGItemContainer::CheckEquip(WORD* pwError)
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

void CGItemCOSSummoner::FreeToPool(CGObj** ppObj)
{
    GObjPool_Delete(s_Pool, ppObj, "CGItemCOSSummoner");
}

void CGItemCOSSummoner::Release()
{
    if (!m_CharData.IsEmpty())
        m_CharData.Release();
    CGItemContainer::Release();
}

BYTE CGItemCOSSummoner::GetSummonState(BYTE byState)
{
    if (!(byState & 1))
        return 4;
    if (byState & 2)
        return 2;
    return 3;
}

// sub_492B70 (the factory's TypeID 3-2-1): a COS summoner from the pool, reset and in use.
CGObj* GObjPool_New3_2_1()
{
    return GObjPool_New(CGItemCOSSummoner::s_Pool);
}
