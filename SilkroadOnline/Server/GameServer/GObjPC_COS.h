#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_COS.cpp: CGObjPC slots 329 / 330 (the COS summons) and the wrappers GObjPC_SummonNewCOS
// / GObjPC_SummonCOS (GItemCOSSummoner.h).

class CGItem;
class CGObjPC_COSManager;

// ---------------------------------------------------------------------------------------------
// Provided by GS38 (CGObjPC_COSManager::PostLoadJob / StoreCOS there): what GObjPC_COS.cpp
// calls. COSManager_FindEntry (sub_4FBFD0) is declared in GObjPC.h.

// sub_4FAA60 (__stdcall manager, COS ID, item): the load job of a stored COS.
void __stdcall COSManager_PostLoadJob(CGObjPC_COSManager* pMgr, DWORD dwCOSID, CGItem* pItem);
// sub_4FAAB0 (manager in ecx, entry in edx): the COS of the entry is stored; 0 on failure.
int COSManager_StoreCOS(CGObjPC_COSManager* pMgr, void* pEntry);
