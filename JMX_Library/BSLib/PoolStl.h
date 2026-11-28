#pragma once

#include <functional>
#include <hash_map>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "BSLib/PoolAllocator.h"

// Containers of the launcher's and the game client's own classes (moved here from the launcher
// folder, LauncherStl.h, so that both share it). The original's containers allocate through the
// pooled allocator (0x4031f0 / 0x406020) while plain new / delete use the CRT, so the pool is
// a container allocator rather than a replaced operator new.

template <class T>
struct LVector
{
    typedef std::vector<T, CPoolAllocator<T> > Type;
};

template <class T>
struct LList
{
    typedef std::list<T, CPoolAllocator<T> > Type;
};

template <class K, class V, class Pr = std::less<K> >
struct LMap
{
    typedef std::map<K, V, Pr, CPoolAllocator<std::pair<const K, V> > > Type;
};

template <class K, class V>
struct LHashMap
{
    typedef stdext::hash_map<K, V, stdext::hash_compare<K, std::less<K> >,
                             CPoolAllocator<std::pair<const K, V> > > Type;
};

typedef std::basic_string<char, std::char_traits<char>, CPoolAllocator<char> > LString;
// Wide strings of the game client (sro_client keeps the launcher's container types).
typedef std::basic_string<wchar_t, std::char_traits<wchar_t>, CPoolAllocator<wchar_t> > LWString;
