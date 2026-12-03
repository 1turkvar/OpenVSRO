#include "CIEntity.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree

// Metadata globals returned by the accessors (same unresolved record pattern as CObjChild's
// 0x0110F818/0x0110F824). Declared as externs so CIEntity asserts no false ownership.
extern BYTE  g_iEntityClassMeta;    // 0x0110F86C  class metadata record (slot 0 returns its address)
extern DWORD g_iEntityMetaValue;    // 0x0110F878  metadata scalar (slot 1 returns its value)

DWORD CIEntity::s_dwPendingCreatorId = 0;   // 0x0110F860
DWORD CIEntity::s_dwPendingEntityId  = 0;   // 0x0110F864

// 0xB93AF0
CIEntity::CIEntity()
{
    // CObjChild base ctor (0xB92C90), then the CIEntity vptr, then the CClassLink<CIEntity> member
    // ctor (0xB93930: vptr 0xE08E4C, unlinked, auto-links when the list's flag is set).
    m_dwEntityId  = s_dwPendingEntityId;
    m_dwCreatorId = s_dwPendingCreatorId;
    s_dwPendingEntityId  = 0;
    s_dwPendingCreatorId = 0;

    m_dwFrameStamp  = 0;
    m_dwElapsedTime = 0;
    m_bRemoved      = 0;
    m_nQueuedEvents = 0;
    m_pEventQueue   = NULL;
    m_dwState       = 1;
}

// 0xB94080
CIEntity::~CIEntity()
{
    // The vector object was raw operator new(0x10) (== malloc in this CRT); delete runs its
    // destructor (pooled element buffer freed, 0x402AE0) and frees the object (CRT free).
    if (m_pEventQueue)
    {
        delete m_pEventQueue;
        m_pEventQueue = NULL;
    }
    // m_link's destructor (vptr 0xE08E4C + Unlink 0xB938C0) and ~CObjChild (0xB92B80) follow.
}

// 0xB93C90
CIEntity* CIEntity::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIEntity));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIEntity();
}

// 0xB938A0
void CIEntity::DestroyObject(CIEntity* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block.
    if (pObject)
    {
        pObject->~CIEntity();
        MemCacheFree(pObject);
    }
}

// 0xB93B50 (slot 0)
void* CIEntity::GetClassMetadataAddress()
{
    return &g_iEntityClassMeta;
}

// 0xB93B60 (slot 1)
int CIEntity::GetClassMetadataValue()
{
    return (int)g_iEntityMetaValue;
}

// 0x52EA70 (slot 7)
void CIEntity::OnCreate(void* /*pCreateParam*/)
{
}

// 0x535540 (slot 8)
void CIEntity::OnDestroy()
{
}

// 0xB936A0 (slot 9)
void CIEntity::Update()
{
}

// 0xB936B0 (slot 10)
void CIEntity::Render()
{
}

// 0xB946A0 (slot 11)
void CIEntity::ProcessQueuedEvents()
{
    if (!m_pEventQueue)
        return;

    // at(): the original's bounds check throws std::out_of_range("invalid vector<T> subscript").
    for (int nIndex = 0; nIndex < m_nQueuedEvents; ++nIndex)
        HandleQueuedEvent(&m_pEventQueue->at(nIndex));
    m_nQueuedEvents = 0;
}

// 0x4DFDB0 (slot 12)
bool CIEntity::HandleQueuedEvent(SEntityEvent* /*pEvent*/)
{
    return true;
}

// 0x4DFDC0 (slot 13)
int CIEntity::OnEntityMessage(DWORD /*dwMessage*/, DWORD /*dwParam*/)
{
    return 0;
}

// 0xB949D0
SEntityEvent* CIEntity::QueueEvent(const SEntityEvent* pEvent)
{
    if (!m_pEventQueue)
        m_pEventQueue = new LVector<SEntityEvent>::Type;

    // Full: grow to count + 10 zero-filled entries (0xB94900 = vector::resize).
    if ((size_t)m_nQueuedEvents >= m_pEventQueue->size())
        m_pEventQueue->resize(m_nQueuedEvents + 10);

    SEntityEvent& slot = m_pEventQueue->at(m_nQueuedEvents++);
    slot = *pEvent;
    return &slot;
}

// 0xB940E0 (slot 2): scalar deleting destructor. Compiler-emitted from the virtual ~CIEntity; it
// calls ~CIEntity, frees this via MemCacheFree (0xB96130) when flags bit 0 is set, returns this.
