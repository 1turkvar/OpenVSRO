#pragma once

#include <stddef.h>

// The pointer lookups of SR_GameServer: the value stored under the key, NULL when the key is
// missing. One instance per container type in the original (the container's own find with the
// checked iterators, then the value):
//   std::map<DWORD, CGObjPC*>    of CGame + 0x2290       sub_403970
//   RefRegionDataMap             of the reference data   sub_404CC0
//   hash_map<DWORD, CLobbyEntry*> of CLobby + 8           sub_4024B0
template <class M>
typename M::mapped_type MapFindValue(M& m, const typename M::key_type& key)
{
    typename M::iterator it = m.find(key);
    if (it == m.end())
        return NULL;
    return it->second;
}

// The value under the key, erased from the container; NULL when the key is missing
// (sub_402510 for the lobby's hash_map).
template <class M>
typename M::mapped_type MapDetachValue(M& m, const typename M::key_type& key)
{
    typename M::mapped_type value = NULL;
    typename M::iterator it = m.find(key);
    if (it != m.end())
    {
        value = it->second;
        m.erase(it);
    }
    return value;
}
