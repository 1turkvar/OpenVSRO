#include "CObjChild.h"
#include <stddef.h>
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"        // g_dwFrameTime

// The timer table is a real pooled LList<STimerEntry> (see CObjChild.h), so the original's list
// insert (0x571A90) / size-check (0x5727C0) / sentinel free (0x402AE0) and the checked-iterator
// diagnostics (0x5722B0 / 0x572860, "invalid list<T> argument") are the inlined library operations
// of that member; the list manages its own nodes.

// Metadata globals returned by the accessors. Their real type/owner are unresolved (G31); declared as
// externs so CObjChild asserts no false ownership. 0x0110F824 sits 12 bytes after 0x0110F818, but the
// two are not proven to be a single record.
extern BYTE  g_objChildClassMeta;   // 0x0110F818  class metadata record (slot 0 returns its address)
extern DWORD g_objChildMetaValue;   // 0x0110F824  metadata scalar (slot 1 returns its value)
extern BYTE  g_unk_E08E2C;          // 0x00E08E2C

STimerListNode* CObjChild::s_pTimerObjects = NULL;   // 0x0110F7C0
STimerEntry*    CObjChild::s_pCurrentTimer = NULL;   // 0x0110F808

// 0xB92C90
CObjChild::CObjChild()
{
    // The CObj base ctor runs first (installs the CObj vptr); the compiler then installs the CObjChild
    // vptr, matching the original's single vftable store. m_timers self-constructs empty (allocate
    // sentinel + zero count). Only the node's owner is zeroed; its links stay uninitialized (exact).
    m_timerNode.pOwner = NULL;
}

// 0xB92B80
CObjChild::~CObjChild()
{
    // The compiler installs the CObjChild vptr at entry and the CObj vptr on the way out (base dtor).
    // A non-empty table means the object is in the timer-owner list: empty the table and unlink. The
    // second (unconditional) clear and the sentinel free are the implicit m_timers destructor.
    if (!m_timers.empty())
    {
        m_timers.clear();
        m_timerNode.Unlink();
    }
}

// 0x5D2890
CObjChild::CObjChild(const CObjChild& src)
    : m_timers(src.m_timers)   // 0x5D24C0: deep copy-construct the timer table
{
    // BUG-adjacent (preserved, not assigned an id): the timer node (+0x04..+0x10) is shallow-copied,
    // so the copy shares the source's list links/head cell without being linked itself. If the copy
    // is later unlinked, the source's neighbours are rewired. G31 cannot prove a reachable fault
    // without the copy-use contract, so no CL id is allocated; the aliasing is reproduced faithfully.
    m_timerNode = src.m_timerNode;
}

// 0xB92D00
CObjChild* CObjChild::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CObjChild));
    if (!pBlock)
        return NULL;
    return new (pBlock) CObjChild();
}

// 0xB92880
void CObjChild::DestroyObject(CObjChild* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block.
    if (pObject)
    {
        pObject->~CObjChild();
        MemCacheFree(pObject);
    }
}

// 0x5D2910 (slot 0)
void* CObjChild::GetClassMetadataAddress()
{
    return &g_objChildClassMeta;
}

// 0x5D2920 (slot 1)
int CObjChild::GetClassMetadataValue()
{
    return (int)g_objChildMetaValue;
}

// 0xB924F0 (slot 3)
void* CObjChild::GetSharedDispatchMetadata()
{
    return &g_unk_E08E2C;
}

// 0x46FDA0 (slot 4)
int CObjChild::ReturnMinusOneForArgument(void* /*arg*/)
{
    return -1;
}

// 0x46FD90 (slot 5)
void CObjChild::OnTimer(DWORD /*dwTimerId*/)
{
}

// 0x46FD80 (slot 6)
int CObjChild::ReturnZeroForArgument(void* /*arg*/)
{
    return 0;
}

// 0xB93320
DWORD CObjChild::AddTimer(DWORD dwTimerId, DWORD dwIntervalMs)
{
    if (!dwTimerId)
        return 0;
    if (!dwIntervalMs)
        dwIntervalMs = 1;
    if (HasTimer(dwTimerId))
        return 0;

    STimerEntry entry;
    entry.dwTimerId      = dwTimerId;
    entry.dwIntervalMs   = dwIntervalMs;
    entry.dwLastFireTime = g_dwFrameTime;
    entry.dwFireCount    = 0;
    entry.byFlags        = STimerEntry::TIMER_ALIVE | STimerEntry::TIMER_ENABLED;

    // First timer of the object: enter the timer-owner list.
    if (m_timers.empty())
        m_timerNode.LinkFront(this, &s_pTimerObjects);
    m_timers.push_back(entry);
    return dwTimerId;
}

// 0xB93170
int CObjChild::KillTimer(DWORD dwTimerId)
{
    for (LList<STimerEntry>::Type::iterator it = m_timers.begin(); it != m_timers.end(); ++it)
    {
        if (it->dwTimerId != dwTimerId)
            continue;
        it->byFlags   = 0;               // dead: purged by the next UpdateTimers
        it->dwTimerId = 0;
        return 1;
    }
    return 0;
}

// 0xB931C0
void CObjChild::ClearAllTimers()
{
    for (LList<STimerEntry>::Type::iterator it = m_timers.begin(); it != m_timers.end(); ++it)
    {
        if (it->byFlags)
        {
            it->byFlags   = 0;
            it->dwTimerId = 0;
        }
    }
}

// 0xB93200
int CObjChild::HasTimer(DWORD dwTimerId)
{
    for (LList<STimerEntry>::Type::iterator it = m_timers.begin(); it != m_timers.end(); ++it)
    {
        if (it->dwTimerId == dwTimerId)
            return 1;
    }
    return 0;
}

// 0xB93240
int CObjChild::EnableTimer(DWORD dwTimerId)
{
    if (!dwTimerId)
        return 0;
    for (LList<STimerEntry>::Type::iterator it = m_timers.begin(); it != m_timers.end(); ++it)
    {
        if (it->dwTimerId != dwTimerId)
            continue;
        it->byFlags |= STimerEntry::TIMER_ENABLED;
        return 1;
    }
    return 0;
}

// 0xB93290
int CObjChild::DisableTimer(DWORD dwTimerId)
{
    if (!dwTimerId)
        return 0;

    // BUG(CL-0980): the original's checked-iterator fault path (a non-advancing diagnostic that could
    // spin on a malformed list) is subsumed by std::list iteration and no longer reachable.
    for (LList<STimerEntry>::Type::iterator it = m_timers.begin(); it != m_timers.end(); ++it)
    {
        if (it->dwTimerId != dwTimerId)
            continue;
        it->byFlags &= (BYTE)~STimerEntry::TIMER_ENABLED;
        return 1;
    }
    return 0;
}

// 0xB933D0
void CObjChild::UpdateTimers()
{
    const BYTE byLive = STimerEntry::TIMER_ALIVE | STimerEntry::TIMER_ENABLED;

    // Fire pass. OnTimer may add (push_back) or kill timers of this object; both keep the walk valid.
    for (LList<STimerEntry>::Type::iterator it = m_timers.begin(); it != m_timers.end(); ++it)
    {
        if ((it->byFlags & byLive) == byLive && g_dwFrameTime - it->dwLastFireTime >= it->dwIntervalMs)
        {
            ++it->dwFireCount;
            s_pCurrentTimer = &*it;
            OnTimer(it->dwTimerId);
            it->dwLastFireTime = g_dwFrameTime;
        }
    }
    s_pCurrentTimer = NULL;

    // Purge pass: drop every killed timer (flags 0).
    for (LList<STimerEntry>::Type::iterator it = m_timers.begin(); it != m_timers.end(); )
    {
        if (it->byFlags)
            ++it;
        else
            it = m_timers.erase(it);
    }

    if (m_timers.empty())
        m_timerNode.Unlink();
}

// 0xB934D0
void CObjChild::UpdateAllObjectTimers()
{
    // The cursor is advanced before the owner runs, and STimerListNode::Unlink advances it again when
    // an owner unlinks the node it stands on, so owners may leave the list during the walk.
    for (STimerListNode::s_pCursor = s_pTimerObjects; STimerListNode::s_pCursor; )
    {
        STimerListNode* pNode = STimerListNode::s_pCursor;
        STimerListNode::s_pCursor = pNode->pNext;
        pNode->pOwner->UpdateTimers();
    }
}

// 0x5D2930 (slot 2): scalar deleting destructor. The compiler emits this thunk from the virtual
// ~CObjChild; it is documented here for the address map. It calls ~CObjChild, frees this via
// MemCacheFree (0xB96130) when flags bit 0 is set, and returns the original this.
