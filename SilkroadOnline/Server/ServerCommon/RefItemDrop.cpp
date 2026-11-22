#include "ServerCommon/RefDataDrop.h"

#include <stdlib.h>

// RefItemDrop.cpp: the game server's part of ServerCommon\RefItemDrop.cpp of the original
// (0x71B880 .. 0x728480 of SR_GameServer): the draws from the drop class entries. The tables
// themselves are built in RefDataDrop.cpp.

// sub_72E140. The body sits in the ShardDB.obj range of the binary (a COMDAT copy of the
// header member; both callers, 0x724120 and 0x7242E0, are in this file). The checked
// iterator's throws (STL_tree_Xinvarg_196) cannot happen.
const RefDropItemAssign* RefDropClassEntry::PickItem() const
{
    if (!dwCount || mapProb.empty())
        return NULL;
    DWORD dwRand = (DWORD)rand() % dwCount;
    std::map<DWORD, RefDropItemAssign>::const_iterator it = mapProb.lower_bound(dwRand);
    if (it == mapProb.end())
    {
        if (mapProb.begin() == mapProb.end())
            return NULL;
        --it;
    }
    return &it->second;
}

// sub_7242E0. The index is tested as a signed int; at() cannot throw inside the size check.
const RefDropItemAssign* RefDropClassEntry::PickFromList(
    const std::vector<RefDropClassEntry>& vecEntry, int nClass)
{
    if (nClass < 0 || vecEntry.empty() || (unsigned int)nClass >= vecEntry.size())
        return NULL;
    const RefDropClassEntry& entry = vecEntry.at(nClass);
    if (entry.mapProb.empty())
        return NULL;
    return entry.PickItem();
}
