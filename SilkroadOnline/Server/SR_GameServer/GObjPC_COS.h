#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_COS.cpp: CGObjPC slots 329 / 330 (the COS summons) and the wrappers GObjPC_SummonNewCOS
// / GObjPC_SummonCOS (GItemCOSSummoner.h).

class CGItem;
class CGObjPC_COSManager;

// GS38: sub_4FBFD0 / sub_4FAA60 / sub_4FAAB0 are CGObjPC_COSManager::FindDataByCOSID /
// PostLoadJob / StoreCOS.
