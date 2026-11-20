#pragma once

#include <functional>
#include <hash_map>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "Launcher/PoolAllocator.h"

// Containers of the launcher's own classes. The original's containers allocate through the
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
