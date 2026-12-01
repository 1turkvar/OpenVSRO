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

// --- geometry / input / order helpers (all `free` or lib:stl in the coverage index) ---

// Owned 12-byte circular child-list node: next, prev, then the child window pointer at +8.
struct SGWndChildNode { SGWndChildNode* next; SGWndChildNode* prev; CGWndBase* child; };

// Window notification dispatch (free __thiscall). Builds a small descriptor and routes a tagged
// message; EAX is the routing result. The derived vtable receiver is reached by the dispatcher.
extern char (__thiscall* sub_B8F150)(void* self, int a1, int nTag, const void* pMessage, void* pFlag);
// Rectangle/point fillers (free __thiscall): fill the caller's local rect from this window's geometry.
extern void (__thiscall* sub_B8F420)(void* self, void* pRect4);  // fills 4 ints (working rect)
extern void (__thiscall* sub_B8F460)(void* self, void* pPair);   // fills 2 ints (own extent/point)
extern void (__thiscall* sub_B8F480)(void* self, void* pPair);   // fills 2 ints (own size)
// Child input hook (free __thiscall): route a message to a special child; AL handled/not.
extern char (__thiscall* sub_B8F530)(void* pChild, const void* pMessage);
// Hit test (free, 2 args): AL = point (x,y) inside this window.
extern char sub_B8F3D0(int x, int y);
// Input-routing process globals (free):
extern int   g_inputConsumed_110F610;       // 0x0110F610  forces "handled" when set
extern int   g_inputResetFlag_110F614;      // 0x0110F614  one-shot "swallow" flag
extern int   g_inputCaptureWnd_110F5FC;     // 0x0110F5FC  capture window pointer

// Dispatch through a vtable slot that exists only in the derived CGWnd table (slots 36/37 at
// +0x90/+0x94). The receiver's vptr is at +0; the derived class supplies the real target.
static int CallDerivedWndSlot(void* self, unsigned nByteOffset)
{
    void* pVtbl = *(void**)self;                       // the object's vptr (derived CGWnd table at runtime)
    typedef int (__thiscall* FnDerived)(void*);
    FnDerived pfn = *(FnDerived*)((char*)pVtbl + nByteOffset);
    return pfn(self);
}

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

// 0xB90C60
int CGWndBase::TranslateSubtree(int dx, int dy)
{
    m_nPosX += dx;
    m_nPosY += dy;
    LockChildList(1);
    SGWndChildNode* pSentinel = (SGWndChildNode*)m_pListHead;
    for ( SGWndChildNode* pNode = pSentinel->next; pNode != pSentinel; pNode = pNode->next )
    {
        CGWndBase* pChild = pNode->child;
        if ( pChild->m_nActive && !pChild->m_bySpecialListFlag )
            pChild->TranslateSubtree(dx, dy);
        if ( pNode == pSentinel )          // checked-iterator past-end guard, exact
            sub_46EC50();
    }
    UnlockChildList(1);
    sub_B9D8A0(this, 0x4006, 0, 0);
    return CallDerivedWndSlot(this, 0x94);
}

// 0xB90CF0
int CGWndBase::SetPosition(int newX, int newY)
{
    int dy = newY - m_nPosY;
    int dx = newX - m_nPosX;
    m_nPosY = newY;
    m_nPosX = newX;
    LockChildList(1);
    SGWndChildNode* pSentinel = (SGWndChildNode*)m_pListHead;
    for ( SGWndChildNode* pNode = pSentinel->next; pNode != pSentinel; pNode = pNode->next )
    {
        CGWndBase* pChild = pNode->child;
        if ( pChild->m_nActive && !pChild->m_bySpecialListFlag )
            pChild->TranslateSubtree(dx, dy);
        if ( pNode == pSentinel )          // checked-iterator past-end guard, exact
            sub_46EC50();
    }
    UnlockChildList(1);
    return CallDerivedWndSlot(this, 0x94);
}

// 0xB90E30
void CGWndBase::ApplyAnchoring()
{
    unsigned short wMode = m_wAnchorMode;
    if ( wMode && m_pParent )
    {
        int rcWork[4];     // parent working rect
        int ptA[2];        // own extent/point
        int ptB[2];        // own size
        sub_B8F420(this, rcWork);
        sub_B8F460(this, ptA);
        sub_B8F480(this, ptB);

        int newX;
        switch ( (unsigned char)(wMode >> 8) )
        {
          case 1: newX = rcWork[0] + m_nAnchorOffsetX; break;
          case 2: newX = m_nAnchorOffsetX + (rcWork[0] + rcWork[2]) / 2 - (ptB[0] + ptA[0]) / 2; break;
          case 3: newX = m_nAnchorOffsetX + (rcWork[2] + rcWork[0]) / 2; break;
          case 4: newX = m_nAnchorOffsetX + (rcWork[2] + rcWork[0]) / 2 - ptB[0] - ptA[0]; break;
          case 5: newX = rcWork[0] + rcWork[2] + m_nAnchorOffsetX - ptB[0]; break;
          default: newX = ptA[0]; break;
        }
        int newY;
        switch ( wMode & 0xF )
        {
          case 1: newY = rcWork[1] + m_nAnchorOffsetY; break;
          case 2: newY = m_nAnchorOffsetY + (rcWork[1] + rcWork[3]) / 2 - (ptA[1] + ptB[1]) / 2; break;
          case 3: newY = m_nAnchorOffsetY + (rcWork[3] + rcWork[1]) / 2; break;
          case 4: newY = m_nAnchorOffsetY + (rcWork[3] + rcWork[1]) / 2 - ptA[1] - ptB[1]; break;
          case 5: newY = rcWork[1] + rcWork[3] + m_nAnchorOffsetY - ptA[1]; break;
          default: newY = ptA[1]; break;
        }
        if ( newX != ptA[0] || newY != ptA[1] )
            SetPosition(newX, newY);
    }
}

// 0xB91A40 (slot 22)
int CGWndBase::SetExtent(int cx, int cy)
{
    if ( m_nExtentX == cx && m_nExtentY == cy )
        return cx;
    m_nExtentX = cx;
    m_nExtentY = cy;
    SGWndChildNode* pSentinel = (SGWndChildNode*)m_pListHead;
    for ( SGWndChildNode* pNode = pSentinel->next; pNode != pSentinel; pNode = pNode->next )
    {
        CGWndBase* pChild = pNode->child;
        if ( pChild->m_nActive && !pChild->m_bySpecialListFlag && pChild->m_wAnchorMode )
            pChild->ApplyAnchoring();
        if ( pNode == pSentinel )          // checked-iterator past-end guard, exact
            sub_46EC50();
    }
    // Resize notification (tag 0x0005 << 16): the descriptor carries the packed new extent.
    struct SExtentNotify { int reserved0; int reserved4; int zero; int packedExtent; } msg;
    msg.zero = 0;
    msg.packedExtent = m_nExtentX | (m_nExtentY << 16);
    int flag = 1;
    sub_B8F150(this, 0, 0x50000, &msg, &flag);
    return CallDerivedWndSlot(this, 0x94);
}

// 0xB91B00 (slot 21): tail-forward to SetExtent (the compiler's argument-shuffle is a no-op).
int CGWndBase::SetExtentAlias(int cx, int cy)
{
    return SetExtent(cx, cy);
}

// 0xB91B20
void CGWndBase::SetAnchoring(unsigned char byModeHi, short nOffsetX, unsigned char byModeLo, short nOffsetY)
{
    m_nAnchorOffsetX = nOffsetX;
    m_wAnchorMode = (unsigned short)((byModeHi << 8) | byModeLo);
    m_nAnchorOffsetY = nOffsetY;
    ApplyAnchoring();
}

// 0xB91440 (slot 17): route an input message. First to reverse-ordered external-registration windows,
// then to special children (0xB8F530), then to normal children (recursive), finally handle it here via
// the hit test (0xB8F3D0) and the derived message slots (+0x90 / slot 17 / +0x44). Dispatch helpers for
// the +0x90 slot and the hit test preserve the exact call shape.
static int CallDerivedWndSlot36(void* self, int a1, int wParam, int x, int y)
{
    void* pVtbl = *(void**)self;                       // derived CGWnd vtable at runtime
    typedef int (__thiscall* Fn)(void*, int, int, int, int);
    return (*(Fn*)((char*)pVtbl + 0x90))(self, a1, wParam, x, y);
}

char CGWndBase::DispatchInputTree(void* pMessage)
{
    if ( !m_byEnabled || !m_byInputGate )
        return 0;

    // 1) Reverse-route to the registered external windows, if any. A handled result ends dispatch.
    const int* pMsg = (const int*)pMessage;
    SGWndChildNode* pExternal = (SGWndChildNode*)m_pExternalNodeList;
    if ( pExternal )
    {
        for ( SGWndChildNode* pNode = pExternal->prev; pNode != pExternal; pNode = pNode->prev )
        {
            if ( pNode == pExternal )                  // external-list past-end guard, exact
                sub_5403A0();
            if ( ((CGWndBase*)pNode->child)->DispatchInputTree(pMessage) )
                return 1;
        }
    }

    // 2) Special children get first refusal through the special-child input hook.
    char bSpecialHandled = 0;
    LockChildList(1);
    SGWndChildNode* pSentinel = (SGWndChildNode*)m_pListHead;
    for ( SGWndChildNode* pNode = pSentinel->next; pNode != pSentinel; pNode = pNode->next )
    {
        CGWndBase* pChild = pNode->child;
        if ( pChild->m_nActive && pChild->m_bySpecialListFlag )
        {
            if ( sub_B8F530(pChild, pMessage) )
                bSpecialHandled = 1;
        }
        if ( pNode == pSentinel )
            sub_46EC50();
    }
    UnlockChildList(1);
    if ( bSpecialHandled )
        return sub_B8F3D0(pMsg[5], pMsg[6]) != 0;      // a2+20 / a2+24

    // 3) Normal children, in order, recurse; routing-state globals can force or swallow the result.
    LockChildList(1);
    for ( SGWndChildNode* pNode = pSentinel->next; pNode != pSentinel; pNode = pNode->next )
    {
        CGWndBase* pChild = pNode->child;
        if ( pChild->m_nActive && !pChild->m_bySpecialListFlag )
        {
            char bHandled = pChild->DispatchInputTree(pMessage);
            if ( g_inputConsumed_110F610 )
                bHandled = 1;
            if ( g_inputResetFlag_110F614 )
                g_inputResetFlag_110F614 = 0;
            else if ( bHandled )
            {
                UnlockChildList(1);
                return 1;
            }
        }
        if ( pNode == pSentinel )
            sub_46EC50();
    }
    UnlockChildList(1);

    // 4) Handle it here. Mouse-move/button messages post a tagged notification; everything else
    // hit-tests, then routes to the captured window's char slot (+0x90) or the default handler (+0x44).
    int nType = pMsg[1];                               // a2+4
    char result;
    switch ( nType )
    {
      case 256: case 257: case 258:
      {
        int flag = 1;
        result = sub_B8F150(this, 0, nType << 16, pMsg, &flag);
        break;
      }
      case 260:
      {
        int flag = 1;
        result = sub_B8F150(this, 0, 0x1000000, pMsg, &flag);
        break;
      }
      case 261:
      {
        int flag = 1;
        result = sub_B8F150(this, 0, 0x1010000, pMsg, &flag);
        break;
      }
      default:
        result = sub_B8F3D0(pMsg[5], pMsg[6]);
        if ( result || this == (CGWndBase*)(void*)g_inputCaptureWnd_110F5FC )
        {
            if ( nType == 522 )
            {
                result = CallDerivedWndSlot36(this, 0, *(unsigned short*)((const char*)pMessage + 10),
                                              pMsg[5], pMsg[6]) != 0;
            }
            else
            {
                if ( g_inputConsumed_110F610 )
                    return 1;
                // default handler lives at vtable +0x44 (slot 17) of the derived window
                void* pVtbl = *(void**)this;
                typedef int (__stdcall* FnDefault)(const void*);
                result = (char)(*(FnDefault*)((char*)pVtbl + 0x44))(pMessage);
            }
        }
        break;
    }
    return result;
}
