#include "CNIFSilkRecieveListSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC768 (registered at 0xD73440): "CNIFSilkRecieveListSlot", sizeof 0x4E4, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFSilkRecieveListSlotRuntimeClass("CNIFSilkRecieveListSlot",
                                                        CNIFSilkRecieveListSlot::CreateObject,
                                                        CNIFSilkRecieveListSlot::DestroyObject,
                                                        &g_CNIFBarWndRuntimeClass,
                                                        sizeof(CNIFSilkRecieveListSlot), 0);

// 0xDCD4CC: the CNIFSilkRecieveListSlot message map, walked by the unported dispatcher.
extern BYTE g_CNIFSilkRecieveListSlotMessageMap_DCD4CC;

// --- foreign (unported): the two silk lists, the row's parents ---
extern SGWndRuntimeClass g_CNIFSilkBuyListRuntimeClass;        // 0x00EEC728
extern SGWndRuntimeClass g_CNIFSilkRecieveListRuntimeClass;    // 0x00EEC748
class CNIFSilkBuyList;
class CNIFSilkRecieveList;
// Take pSlot as one of the list's rows.
extern void (__thiscall* CNIFSilkBuyList_RegisterSlot)(CNIFSilkBuyList* pList,
                                                       CNIFSilkRecieveListSlot* pSlot);          // 0x7ED0D0
extern void (__thiscall* CNIFSilkRecieveList_RegisterSlot)(CNIFSilkRecieveList* pList,
                                                           CNIFSilkRecieveListSlot* pSlot);      // 0x7ED3D0

// 0x7E9C30
CNIFSilkRecieveListSlot::CNIFSilkRecieveListSlot()   // : CNIFBarWnd() (0x472480)
{
}

// 0x7E9C60: nothing of its own; then ~CNIFBarWnd.
CNIFSilkRecieveListSlot::~CNIFSilkRecieveListSlot()
{
}

// 0x7EA1D0
CNIFSilkRecieveListSlot* CNIFSilkRecieveListSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSilkRecieveListSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSilkRecieveListSlot();
}

// 0x7E9B50
void CNIFSilkRecieveListSlot::DestroyObject(CNIFSilkRecieveListSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSilkRecieveListSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7E9C50)
void* CNIFSilkRecieveListSlot::GetClassMetadataAddress()
{
    return &g_CNIFSilkRecieveListSlotRuntimeClass;
}

// slot 1 (0x7EA1C0): the dword at record+0x0C (0xEEC774).
int CNIFSilkRecieveListSlot::GetClassMetadataValue()
{
    return (int)g_CNIFSilkRecieveListSlotRuntimeClass.pParent;
}

// slot 3 (0x7E9C20)
void* CNIFSilkRecieveListSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFSilkRecieveListSlotMessageMap_DCD4CC;
}

// 0x7ED4E0
int CNIFSilkRecieveListSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( GetParent()->IsKindOf(&g_CNIFSilkBuyListRuntimeClass) )
        CNIFSilkBuyList_RegisterSlot(reinterpret_cast<CNIFSilkBuyList*>(GetParent()), this);
    else if ( GetParent()->IsKindOf(&g_CNIFSilkRecieveListRuntimeClass) )
        CNIFSilkRecieveList_RegisterSlot(reinterpret_cast<CNIFSilkRecieveList*>(GetParent()), this);
    return 0;
}

// 0x7E9C80
void CNIFSilkRecieveListSlot::ClearColumns()
{
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COLUMN_1))->SetText(L"");
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COLUMN_2))->SetText(L"");
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COLUMN_3))->SetText(L"");
}
