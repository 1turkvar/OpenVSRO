#include "SR_GameServer/GObjCOS_SilkPet.h"

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/InstanceCOS.h"
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/GObjPoolT.h"
#include "SR_GameServer/LogBuilder.h"

BS_IMPLEMENT_RUNTIME_CLASS(CGObjCOS_SilkPet, NULL, NULL, &CGObjCOS_Pet::classCGObjCOS_Pet)

// The pool of the silk pets (the dynamic initializer sub_4D72F0, exit function sub_4D73C0;
// PopFree sub_4D77C0, AllocItemBlock 0x4D7E10 in GS33's dump, Free sub_4D7480).
CChunkAllocatorST<CGObjCOS_SilkPet> CGObjCOS_SilkPet::s_Pool(NULL, 0, 500, "CGObjCOS_SilkPet");

// sub_4D6DD0 (GObjFactory_NewObject, TypeID 1-2-3, the silk pet)
CGObj* GObjPool_New1_2_3_4()
{
    return GObjPool_New(CGObjCOS_SilkPet::s_Pool);
}

// ---------------------------------------------------------------------------------------------
// CGObjCOS_SilkPet

CGObjCOS_SilkPet::CGObjCOS_SilkPet()
{
}

CGObjCOS_SilkPet::~CGObjCOS_SilkPet()
{
}

void CGObjCOS_SilkPet::Reset()
{
    CGObjCOS_Pet::Reset();
}

void CGObjCOS_SilkPet::Update(float fElapsed)
{
    CGObjCOS::Update(fElapsed);
}

BOOL CGObjCOS_SilkPet::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                                  DWORD dwArg4, DWORD dwArg5)
{
    return CGObjCOS_Pet::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5) != 0;
}

void CGObjCOS_SilkPet::FreeToPool(CGObj** ppObj)
{
    GObjPool_Delete(s_Pool, ppObj, "CGObjCOS_SilkPet");
}

void CGObjCOS_SilkPet::Release()
{
    CGObjCOS_Pet::Release();
}

int CGObjCOS_SilkPet::CreateInventory(DWORD dwArg1)
{
    CharData* pData = (CharData*)dwArg1;
    const RefObjChar* pRef = (const RefObjChar*)m_pRecord->m_pRefObj;
    if (!m_Inventory.Init(28, pRef->InventorySize, 2, this, &pData->m_listItem,
                          &pData->m_listBindingOption, &pData->m_listRentItemInfo,
                          (PCDATA_ITEM_ENTRY*)&pData->m_vecInventorySlot))
    {
        LogPrintf(0x2000001, "Create Pet Inventory Failed!! COSID[%d]", (int)GetID64());
        return 0;
    }
    return 1;
}

void CGObjCOS_SilkPet::OnTick30s()
{
    CDateTime now = CDateTime::GetCurrent();
    const TIMESTAMP_STRUCT& end = ((CInstanceCOS*)m_pRecord)->RentEndTime;
    CDateTime timeEnd(end.year, end.month, end.day, end.hour, end.minute, end.second);
    if ((timeEnd - now).m_lSpan > 0)
        return;
    GetSingleton_CLogBuilder()->LogChar(NULL, (CGObjPC*)m_pOwner, 0xD5, 0, 0);
    Despawn();
}
