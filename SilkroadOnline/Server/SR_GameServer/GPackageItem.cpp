#include "SR_GameServer/GPackageItem.h"

#include <string.h>

#include <string>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/GameTime.h"
#include "SR_GameServer/GameExtern.h"          // g_pManager_D6A9B4, GameReferenceData_FindObjByCodeName
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameReferenceData

#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/MainProcess.h"          // GetSingleton_CMainProcess
#include "SR_GameServer/TrijobMgr.h"            // Trade_GetCartValueLimit
#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefDataShop.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/GObjPoolT.h"
#include "SR_GameServer/OpenMarketAgent.h"
#include "SR_GameServer/PCClientConfig.h"        // g_PCDataStream

// sub_6149E0
void CManager_D6A9B0::WriteToPCDataStream()
{
    DWORD dwCount = 0;
    for (std::map<DWORD, void*>::iterator it = m_map.begin(); it != m_map.end(); ++it)
    {
        if (it->second)
            ++dwCount;
    }
    if (dwCount > 0xFF)
        BSAssertFail();
    g_PCDataStream.Write<BYTE>((BYTE)dwCount);
    for (std::map<DWORD, void*>::iterator it = m_map.begin(); it != m_map.end(); ++it)
    {
        if (it->second)
            g_PCDataStream.Write<DWORD>(it->first);
    }
}

// sub_6159E0
BOOL CManager_D6A9B4::HasRefObj(DWORD dwRefObjID)
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        if ((*it)->dwRefObjID == dwRefObjID)
            return TRUE;
    }
    return FALSE;
}

// sub_615A20
WORD CManager_D6A9B4::GetFixedDamage(DWORD dwRefObjID)
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        if ((*it)->dwRefObjID == dwRefObjID)
            return (*it)->wFixedDamage;
    }
    return 0;
}

// sub_615A60 (in ecx, RefObjID in esi; CGObjMob::vf398): the +0x20 value of the first entry of
// the RefObjID, 0 without one.
int CManager_D6A9B4::GetEntryValue20(DWORD dwRefObjID)
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        if ((*it)->dwRefObjID == dwRefObjID)
            return (int)(*it)->dw20;
    }
    return 0;
}

// sub_6156F0
CManager_D6A9B4::CManager_D6A9B4()
{
    if (g_pManager_D6A9B4)
        BSAssertFail();
    g_pManager_D6A9B4 = this;
}

// sub_615760
CManager_D6A9B4::~CManager_D6A9B4()
{
    Clear();
    // The vector frees its buffer.
    g_pManager_D6A9B4 = NULL;
}

// sub_615860
void CManager_D6A9B4::Clear()
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        operator delete(*it);
    }
    m_vecEntry.clear();
}

// sub_6159A0
BOOL CManager_D6A9B4::HasKey(DWORD dwKey)
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        if ((*it)->dw00 == dwKey)
            return TRUE;
    }
    return FALSE;
}

// sub_6158D0
BOOL CManager_D6A9B4::AddEntry(AI_SPAWN_ENTRY* pEntry)
{
    if (!pEntry)
    {
        BSAssertFail();
        return FALSE;
    }
    if (HasKey(pEntry->dw00) == TRUE)
        return FALSE;
    m_vecEntry.push_back(pEntry);
    return TRUE;
}

// sub_615B20
BOOL AISpawnEntry_InitSnowman(AI_SPAWN_ENTRY* pEntry, float fWeight)
{
    const BYTE* pRef;
    {
        std::string strCodeName("MOB_EV_WINTER_SNOWMAN");
        pRef = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                   strCodeName);
    }
    if (!pRef)
        return BSAssertFail();
    pEntry->fWeight = fWeight;
    pEntry->dwEnabled = 1;
    pEntry->dw00 = 20000;
    pEntry->dw08 = 1;
    *(DWORD*)&pEntry->wFixedDamage = 1;         // the WORDs +1C / +1E as one DWORD
    pEntry->dw20 = 1;
    pEntry->dwKind = 1;
    *(DWORD*)&pEntry->byKind = 0;               // +18 .. +1B
    pEntry->dwRefObjID = *(const DWORD*)(pRef + 8);
    return TRUE;
}

// sub_615910
BOOL CManager_D6A9B4::AddSnowmanEntry(float fWeight)
{
    AI_SPAWN_ENTRY* pEntry = (AI_SPAWN_ENTRY*)operator new(sizeof(AI_SPAWN_ENTRY));
    if (pEntry)
    {
        memset(pEntry, 0, sizeof(AI_SPAWN_ENTRY));
        AISpawnEntry_InitSnowman(pEntry, fWeight);
    }
    return AddEntry(pEntry);
}

// sub_6157E0
void CManager_D6A9B4::Initialize()
{
    m_vecEntry.clear();
    if (g_bWinterEvent2009 == 1 && !AddSnowmanEntry(50.0f))
    {
        LogPrintf(0x2000001, "Failed to InsertNewSpawnData(). Winter event 2009");
        BSAssertFail();
    }
}

// ---------------------------------------------------------------------------------------------
// CGPackageItem

// CGPackageItem::ctor
CGPackageItem::CGPackageItem()
{
}

// CGPackageItem::dtor
CGPackageItem::~CGPackageItem()
{
}

// CGPackageItem::vf01
int CGPackageItem::Initialize(void* pOwner, const RefPackageItem* pRef)
{
    CPackageItem::Initialize(pOwner, pRef);
    CreateItems();
    return 1;
}

// CGPackageItem::vf03. With the shard flag +0x42404 of the main process set
// (m_ShardInfo.bTeenage) and a package of one scrap item: an item that is no trade good gives
// 2 when its slot 263 is set; a trade good needs the buyer's cart (2 without), the cart's
// inventory value plus one item must stay within Trade_GetCartValueLimit (0x1893 otherwise),
// and a count that does not fit is cut to what fits (at most 0x7FFF; *pwCount, *pnPrice; 1).
// Everything else goes to the base. The item vector is copied first (the binary's local copy).
WORD CGPackageItem::CalcPrice(__int64* pnPrice, WORD* pwCount, void* pBuyer)
{
    CGObjPC* pPC = (CGObjPC*)pBuyer;
    if (!GetSingleton_CMainProcess()->m_ShardInfo.bTeenage)
        return CPackageItem::CalcPrice(pnPrice, pwCount, pBuyer);
    std::vector<CGItem*> vecItems(m_vecItems);
    if (m_pRef->m_vecAssignedScrapOfPackageItems.size() != 1)
        return CPackageItem::CalcPrice(pnPrice, pwCount, pBuyer);
    CGItem* pItem = vecItems.at(0);
    if (!pItem->IsSpecialty())
    {
        if (pItem->IsJobSuitType2())
            return 2;
        return CPackageItem::CalcPrice(pnPrice, pwCount, pBuyer);
    }
    if (!pPC || !pPC->m_COSManager.GetCart())
        return 2;
    __int64 nPrice = pItem->GetRefPrice();
    __int64 nValue = pPC->m_COSManager.GetCart()->GetInventoryValue();
    __int64 nLimit = Trade_GetCartValueLimit(pPC);
    if (nValue + nPrice > nLimit)
        return 0x1893;
    if (nValue + *pnPrice <= nLimit)
        return CPackageItem::CalcPrice(pnPrice, pwCount, pBuyer);
    // BUG(GS-2531): a trade good whose reference price is 0 divides by zero here.
    __int64 nCount = (nLimit - nValue) / nPrice;
    if (nCount < 0)
        return 0x1893;
    if (nCount >= 0x7FFF)
        nCount = 0x7FFF;
    else if (!nCount)
        return 0x1893;
    *pwCount = (WORD)nCount;
    *pnPrice = nCount * nPrice;
    return 1;
}

// sub_6161C0
BOOL CGPackageItem::CreateItems()
{
    IGObj* pOwnerObj = GetOwnerObject(m_pOwner);
    CDBRecordList::iterator it = m_listRecord.begin();
    while (it != m_listRecord.end())
    {
        DWORD dwPlace = 0x00010001;
        if (pOwnerObj)
        {
            GOBJ_POSITION pos;
            dwPlace = *(const DWORD*)pOwnerObj->GetWorldID(&pos);
        }
        CGItem* pItem = (CGItem*)CGObjFactory::CreateNPC(dwPlace, *it, NULL, NULL, 1);
        if (!pItem)
            return FALSE;
        if (!pItem->IsGold())
        {
            if (!pItem->m_pRecord->m_pRefObj)
                BSAssertFail();
            int nMaxStack = ((const RefObjItem*)pItem->m_pRecord->m_pRefObj)->MaxStack;
            if (pItem->GetStockCount() > nMaxStack)
            {
                LogPrintf(0x2000000,
                          "Stoackable Item count is exceeded maximum count! [PackageItemID: %s, "
                          "ItemCodeName: %s]",
                          m_pRef->CodeName128.c_str(), pItem->GetCodeName());
                if (!pItem->m_pRecord->m_pRefObj)
                    BSAssertFail();
                pItem->SetStockCount(((const RefObjItem*)pItem->m_pRecord->m_pRefObj)->MaxStack);
                BSAssertFail();
            }
        }
        m_vecItems.push_back(pItem);
        it = m_listRecord.erase(it);
    }
    return TRUE;
}

// sub_616FE0. The owner is a shop object (CShopApp family, chunk 77, not declared yet): +04 is
// asserted, its +30 is the object.
IGObj* CGPackageItem::GetOwnerObject(void* pOwner)
{
    void* p04 = *(void**)((BYTE*)pOwner + 0x04);
    if (!p04)
        BSAssertFail();
    return *(IGObj**)((BYTE*)p04 + 0x30);
}

// 0x616E50
CGItem* CGPackageItem::GetFirstItem() const
{
    if (m_vecItems.empty())
        return NULL;
    return m_vecItems.at(0);
}

// ---------------------------------------------------------------------------------------------
// CGShop

// CGShop::vf00
CPackageItem* CGShop::CreatePackageItem()
{
    return new CGPackageItem;
}

// CGShop::vf02
int CGShop::Initialize(void* p04, void* p08)
{
    CShopApp::Initialize(p04, p08);
    return 1;
}

// CGShop::vf03
int CGShop::Clear()
{
    CShopApp::Clear();
    return 1;
}
