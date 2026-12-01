#include "CGWndBase.h"
#include <intrin.h>   // __debugbreak

// Deferred cross-batch callees. CGWndBase drives its owned list, its parent and the CGWnd notifier
// through helpers that live in other batches; VC8 forbids __thiscall on a free function, so each
// __thiscall callee is a function pointer of the exact __thiscall type (first parameter is the ECX
// receiver, which Hex-Rays drops). They are unresolved externs in the FAST client_lib and resolve
// when their owners land.

// Owned 12-byte circular child list (the control object is this+0x78):
extern void* sub_77E190();                                                       // allocate the self-linked list head; EAX = head
extern void* (__thiscall* sub_B8FBA0)(void* pListCtrl, void* pHead, void* pHeadLink, void* ppValue); // allocate+link a 12-byte node
extern int   (__thiscall* sub_B8FE20)(void* pListCtrl, int nDelta);              // adjust the list count/capacity
extern void* sub_402AE0(void* pBlock, unsigned int nBytes);                      // sized deallocate; EAX = residue
extern void  sub_46EC50();                                                       // circular-list iterator past-end failure
extern void* (__thiscall* sub_B91050)(void* pCtrl, void* pResult, void* pCtrl2, void* pNode); // erase an external-list node
extern void  sub_5403A0();                                                       // external-list iterator past-end failure

// Parent / notifier boundaries (owned by the CGWnd wave):
extern char  (__thiscall* sub_B90B70)(void* pParent);                            // query the parent's reorder rank byte
extern int   (__thiscall* sub_B9D8A0)(void* pWnd, int nTag, int nValue, int nZero); // window notification dispatch
extern void  (__thiscall* sub_B9D9C0)(void* pWnd);                               // CGWnd disable-side helper

// Diagnostic + metadata globals:
extern char  sub_49E490(int nLine, const char* pszFile, const char* pszExpr);    // BSAssertDialog; AL continue/stop
extern int   g_meta_110F630;        // 0x0110F630, metadata record whose address slot 0 returns
extern int   g_meta_110F63C;        // 0x0110F63C, metadata scalar slot 1 returns
extern int   g_wndRegListCtrl_110F618;   // 0x0110F618, external window-registration list control
extern void* g_wndRegListHead_110F61C;   // 0x0110F61C, stored head/sentinel pointer of that list

// 0xB8FCD0
CGWndBase::CGWndBase()   // : CObjChild() runs first (installs the base vptr, builds the base list)
{
    // The CGWndBase vptr install at +0x00 is compiler-emitted. Field stores mirror the original; the
    // gate bytes +0x60..+0x63, reorder rank +0x29, anchor offsets +0x72/+0x74 and the +0x78 control
    // word are deliberately left untouched (exact — some wider creation path supplies them).
    m_pListHead = sub_77E190();
    m_nListCount = 0;
    m_nListLockWrite = 0;
    m_nListLockRead = 0;
    m_byReorderKind = 0;
    m_nActive = 1;
    m_pParent = 0;
    m_dw34 = 0;
    m_hgWnd = 0;
    m_bySpecialListFlag = 0;
    m_pExternalNodeList = 0;
    m_dw68 = 0;
    m_wAnchorMode = 0;
    m_nPosX = 0;
    m_nPosY = 0;
    m_nExtentX = 0;
    m_nExtentY = 0;

    int rectZero[4] = { 0, 0, 0, 0 };
    SetRectangleValue(rectZero);
}

// 0xB912C0
CGWndBase::~CGWndBase()   // ~CObjChild() runs after this body (base dtor, exact)
{
    // The CGWndBase vptr reinstall at entry is compiler-emitted.
    if ( m_bySpecialListFlag )
    {
        // Unlink this window from the external registration list, if present.
        void* pSentinel = g_wndRegListHead_110F61C;
        void* pNode = *(void**)pSentinel;
        while ( pNode != pSentinel )
        {
            if ( pNode == pSentinel )          // dead iterator guard, exact (never taken from here)
                sub_5403A0();
            if ( ((void**)pNode)[2] == this )
            {
                int eraseResult;
                sub_B91050(&g_wndRegListCtrl_110F618, &eraseResult, &g_wndRegListCtrl_110F618, pNode);
                break;
            }
            pNode = *(void**)pNode;
        }
    }

    if ( m_hgWnd && !sub_49E490(75, ".\\gwndbase.cpp", "!m_hgWnd") )
        __debugbreak();

    // Detach and free the owned child list, then free its head/sentinel.
    void* pFirst = *(void**)m_pListHead;
    *(void**)m_pListHead = m_pListHead;
    *(void**)((char*)m_pListHead + 4) = m_pListHead;
    m_nListCount = 0;
    if ( pFirst != m_pListHead )
    {
        do
        {
            void* pNext = *(void**)pFirst;
            sub_402AE0(pFirst, 12);
            pFirst = pNext;
        }
        while ( pFirst != m_pListHead );
    }
    sub_402AE0(m_pListHead, 12);
    m_pListHead = 0;
}

// 0xB8FD90 (slot 0)
void* CGWndBase::GetClassMetadataAddress()
{
    return &g_meta_110F630;
}

// 0xB8FDA0 (slot 1)
int CGWndBase::GetClassMetadataValue()
{
    return g_meta_110F63C;
}

// 0xB90A80 (slot 7)
int CGWndBase::AppendChildReference(void* pChild)
{
    void* pHead = m_pListHead;
    void* pListCtrl = (char*)this + 0x78;
    void* pNode = sub_B8FBA0(pListCtrl, pHead, *(void**)((char*)pHead + 4), &pChild);
    int residue = sub_B8FE20(pListCtrl, 1);
    *(void**)((char*)pHead + 4) = pNode;
    *(void**)(*(void**)((char*)pNode + 4)) = pNode;
    return residue;
}

// 0xB90AC0 (slot 8)
void* CGWndBase::PrependChildReference(void* pChild)
{
    void* pHead = m_pListHead;
    void* pListCtrl = (char*)this + 0x78;
    void* pFirst = *(void**)pHead;
    void* pNode = sub_B8FBA0(pListCtrl, pFirst, *(void**)((char*)pFirst + 4), &pChild);
    sub_B8FE20(pListCtrl, 1);
    *(void**)((char*)pFirst + 4) = pNode;
    void* pResult = *(void**)((char*)pNode + 4);
    *(void**)pResult = pNode;
    return pResult;
}

// 0xB913D0 (slot 9)
void CGWndBase::RemoveChildReference(void* pChild)
{
    LockChildList(2);
    void* pNode = m_pListHead;
    while ( 1 )
    {
        pNode = *(void**)pNode;
        if ( pNode == m_pListHead )
            break;
        if ( ((void**)pNode)[2] == pChild )
        {
            if ( pNode == m_pListHead )        // dead iterator guard, exact
                sub_46EC50();
            // Unlink: prev->next = next; next->prev = prev; free the 12-byte node.
            *(void**)(*(void**)((char*)pNode + 4)) = *(void**)pNode;
            *(void**)((char*)*(void**)pNode + 4) = *(void**)((char*)pNode + 4);
            sub_402AE0(pNode, 12);
            --m_nListCount;
            break;
        }
    }
    UnlockChildList(2);
}

// 0xB8F1F0 (slot 10)
char CGWndBase::AcceptCreateArgument(int /*arg*/)
{
    return 1;
}

// 0xB8F200 (slot 11)
char CGWndBase::AcceptInitialization()
{
    return 1;
}

#pragma warning(push)
#pragma warning(disable: 4700 4701)   // the closed-gate path returns EAX untouched (original)
// 0xB8F210 (slot 13)
int CGWndBase::DispatchEnabledPhases()
{
    if ( m_byEnabled && m_byPhaseGate )
    {
        this->DispatchEnabledPhases();     // slot 13 via [vptr+0x34]: self-recurses on a bare base
        this->OnPhaseMiddle();             // slot 14 via [vptr+0x38]
        return this->OnPhaseLast();        // slot 15 via [vptr+0x3C], tail
    }
    int residue;
    return residue;
}
#pragma warning(pop)

// 0xB8F240 (slot 14), raw body C3 — no-op, EAX untouched.
__declspec(naked) int CGWndBase::OnPhaseMiddle()
{
    __asm { ret }
}

// 0xB8F250 (slot 15), raw body C3 — no-op, EAX untouched.
__declspec(naked) int CGWndBase::OnPhaseLast()
{
    __asm { ret }
}

// 0xB8F260 (slot 16): tail jump to the base DispatchEnabledPhases body (static, not a virtual call).
int CGWndBase::DispatchEnabledPhasesAlias()
{
    return CGWndBase::DispatchEnabledPhases();
}

// 0xB8F380 (slot 18)
char CGWndBase::RejectMessageArgument(int /*arg*/)
{
    return 0;
}

// 0xB8F3C0 (slot 19), raw body C2 04 00 — no-op with one argument, EAX untouched.
__declspec(naked) void CGWndBase::IgnoreNotificationArgument(int /*arg*/)
{
    __asm { ret 4 }
}

// 0xB90C00 (slot 20): byte-identical to RequestTailReorderAlternate (0xB90BD0).
char CGWndBase::RequestTailReorder()
{
    char rank = sub_B90B70(m_pParent);
    if ( !m_byReorderKind || rank != (char)m_byReorderRank )
        m_byReorderRank = ++rank;
    m_byReorderKind = 1;
    return rank;
}

// 0xB8F500 (slot 23)
int CGWndBase::SetEnabled(unsigned char bEnabled)
{
    m_byEnabled = bEnabled;
    if ( !bEnabled )
        sub_B9D9C0(this);
    return sub_B9D8A0(this, 0x4004, bEnabled, 0);
}

// 0xB8F270
void CGWndBase::LockChildList(char byMask)
{
    if ( (byMask & 1) != 0 )
    {
        if ( m_nListLockWrite && !sub_49E490(276, ".\\gwndbase.cpp", "m_lnListLockWrite == 0") )
            __debugbreak();
        ++m_nListLockRead;
    }
    if ( (byMask & 2) != 0 )
    {
        if ( m_nListLockWrite && !sub_49E490(283, ".\\gwndbase.cpp", "m_lnListLockWrite == 0") )
            __debugbreak();
        if ( m_nListLockRead && !sub_49E490(284, ".\\gwndbase.cpp", "m_lnListLockRead == 0") )
            __debugbreak();
        ++m_nListLockWrite;
    }
}

// 0xB8F300
void CGWndBase::UnlockChildList(char byMask)
{
    if ( (byMask & 1) != 0 )
    {
        if ( !m_nListLockRead && !sub_49E490(294, ".\\gwndbase.cpp", "m_lnListLockRead") )
            __debugbreak();
        --m_nListLockRead;
    }
    if ( (byMask & 2) != 0 )
    {
        if ( !m_nListLockWrite && !sub_49E490(301, ".\\gwndbase.cpp", "m_lnListLockWrite") )
            __debugbreak();
        --m_nListLockWrite;
    }
}

// 0xB8F440
int CGWndBase::SetRectangleValue(const int* pRect)
{
    m_rect[0] = pRect[0];
    m_rect[1] = pRect[1];
    m_rect[2] = pRect[2];
    int result = pRect[3];
    m_rect[3] = result;
    return result;
}

// 0xB90BD0
char CGWndBase::RequestTailReorderAlternate()
{
    char rank = sub_B90B70(m_pParent);
    if ( !m_byReorderKind || rank != (char)m_byReorderRank )
        m_byReorderRank = ++rank;
    m_byReorderKind = 1;
    return rank;
}
