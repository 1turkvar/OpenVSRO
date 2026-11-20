#pragma once

#include <functional>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// Containers of the launcher's own classes. The original's containers allocate through a
// pooled node allocator (0x4031f0 / 0x406020); every launcher container is declared through
// these names so that the allocator can be swapped here in one place. For now they use the
// default allocator; the pooled allocator is not ported (it does not change behaviour).

template <class T>
struct LVector
{
    typedef std::vector<T, std::allocator<T> > Type;
};

template <class T>
struct LList
{
    typedef std::list<T, std::allocator<T> > Type;
};

template <class K, class V, class Pr = std::less<K> >
struct LMap
{
    typedef std::map<K, V, Pr, std::allocator<std::pair<const K, V> > > Type;
};

typedef std::basic_string<char, std::char_traits<char>, std::allocator<char> > LString;
