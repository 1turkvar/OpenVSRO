#pragma once

// RefShopLookups.h: the global data manager (CGlobalDataManager, the single instance lives at
// 0xEEDF08) together with the record classes its finders return, for the users that resolve ids
// and code names through it (the shop ref-data family Data/CRef*.cpp, Data/CShopItemStock*.cpp and
// many entity / interface files). Every class here is the real ported one.

#include <windows.h>                // BYTE, WORD, DWORD

#include "BSLib/PoolStl.h"          // LWString

class CQuestData;                   // client/CQuestData.h
class CWorldMapGuideDataManager;    // client/CWorldMapGuideDataManager.h
struct STeleportBuildingRecord;     // Data/CTeleportBuilding.h
struct STypeID;                     // TypeID.h
struct SEventZoneRecord;            // SEventZoneRecord.h
struct SStructNameRecord;           // SStructNameRecord.h

#include "client/CGlobalDataManager.h"
#include "client/Data/SObjectDefinition.h"      // FindObjectRecordByCodeName / FindObjectRecordById results
#include "client/Data/CItemData.h"              // SItemRecord (GetItemData results)
#include "client/Data/CRefShopdata.h"           // FindShopByName
#include "client/Data/CRefPackageItemData.h"    // FindPackageByName
#include "client/Data/CRefShopGroupData.h"      // FindShopGroupByName / FindShopGroupByNpcId
#include "client/Data/CRefShopTabGroupData.h"   // FindShopTabGroupByName
#include "client/Data/CRefShopTabData.h"        // FindShopTabByName (SRefShopTabData)
