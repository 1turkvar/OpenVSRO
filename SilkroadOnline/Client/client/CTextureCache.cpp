#include "CTextureCache.h"
#include "CGame.h"   // the owner's member-function pointers are called here

// 0x848AB0
CTextureCache::CTextureCache()
    : m_pOwner(NULL)
    , m_pfnLoad(NULL)
    , m_pfnRelease(NULL)
    , m_dwMaxEntries(256)
{
}

// 0x848B50
CTextureCache::~CTextureCache()
{
}

// 0x841100. The original asserts (debug iterator checks) when a parked key is not in the map.
void CTextureCache::DrainParked()
{
    while ( !m_lru.empty() )
    {
        LMap<LString, STextureCacheEntry>::Type::iterator it = m_map.find(*m_lru.front());
        (m_pOwner->*m_pfnRelease)(it->second.pTexture);
        m_map.erase(it);
        m_lru.pop_front();
    }
}
