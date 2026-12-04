#include "client/Data/CRefMappingShopGroup.h"

#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "client/Data/RefShopLookups.h"         // g_GlobalDataManager (the shop finders)
#include "client/Data/CRefShopGroupData.h"
#include "client/Data/CRefShopdata.h"

// 0x980730. BUG(CL-1603): an unknown group or shop code name is dereferenced.
WORD CRefMappingShopGroup::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    nService = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    wGroupID = g_GlobalDataManager.FindShopGroupByName(strToken)->GetData()->wGroupID;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    nShopID = g_GlobalDataManager.FindShopByName(strToken)->GetData()->nID;
    return wGroupID;
}
