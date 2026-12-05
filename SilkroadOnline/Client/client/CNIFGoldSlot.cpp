#include "CNIFGoldSlot.h"
#include "CIFWnd.h"                             // FormatToStaticWString
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE9238: "CNIFGoldSlot", sizeof 0x348, base CNIFWnd (registered at 0xD699D0).
SGWndRuntimeClass g_CNIFGoldSlotRuntimeClass("CNIFGoldSlot", CNIFGoldSlot::CreateObject,
                                             CNIFGoldSlot::DestroyObject, &g_CNIFWndRuntimeClass,
                                             sizeof(CNIFGoldSlot), 0);

// 0xD979A8: the CNIFGoldSlot message map, walked by the unported dispatcher.
extern BYTE g_CNIFGoldSlotMessageMap_D979A8;

// --- unported callees ---
// CNIFQuestReward_GoldWnd (the row's parent): take pSlot as one of its rows.
extern void (__thiscall* CNIFQuestReward_GoldWnd_RegisterSlot)(CGWnd* pGoldWnd, CNIFGoldSlot* pSlot);   // 0x605510

// 0x602450
CNIFGoldSlot::CNIFGoldSlot()   // : CNIFWnd() (0x46C3D0)
{
}

// 0x602480: ~CNIFWnd (0x46C690).
CNIFGoldSlot::~CNIFGoldSlot()
{
}

// 0x602960
CNIFGoldSlot* CNIFGoldSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGoldSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGoldSlot();
}

// 0x602410
void CNIFGoldSlot::DestroyObject(CNIFGoldSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGoldSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x602470)
void* CNIFGoldSlot::GetClassMetadataAddress()
{
    return &g_CNIFGoldSlotRuntimeClass;
}

// slot 1 (0x602950): the dword at record+0x0C (0xEE9244).
int CNIFGoldSlot::GetClassMetadataValue()
{
    return (int)g_CNIFGoldSlotRuntimeClass.pParent;
}

// slot 3 (0x602440)
void* CNIFGoldSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFGoldSlotMessageMap_D979A8;
}

// 0x605620
int CNIFGoldSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    CNIFQuestReward_GoldWnd_RegisterSlot(GetParent(), this);
    return 0;
}

// 0x6024A0
void CNIFGoldSlot::ClearReward()
{
    static_cast<CNIFWnd*>(FindChildById(CONTROL_NAME))->SetText(L"");
    static_cast<CNIFWnd*>(FindChildById(CONTROL_AMOUNT))->SetText(L"");
}

// 0x603340
void CNIFGoldSlot::SetReward(LWString strName, __int64 nGold)
{
    static_cast<CNIFWnd*>(FindChildById(CONTROL_NAME))->SetText(FormatToStaticWString(L"%s", strName.c_str()));
    wchar_t szAmount[128];
    swprintf_s(szAmount, 128, L"%I64d", nGold);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_AMOUNT))->SetText(szAmount);
}
