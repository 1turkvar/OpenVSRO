#include "CGWndBase.h"
#include <intrin.h>   // __debugbreak

// The owned child list at +0x78 is now a real pooled LList<CGWndBase*> member (see CGWndBase.h), so the
// original's intrusive-list allocate/link/erase/fault thunks are gone and every traversal below uses
// begin/end/erase/push_back/push_front. The remaining cross-batch callees are resolved to their real
// index names. The derived-window helpers (DispatchMessageBubbleToParent, HitTestPoint, GetRect, ...)
// are CGWnd methods whose bodies live in the CGWnd wave; VC8 forbids __thiscall on a free function, so
// each __thiscall callee is a function pointer of the exact __thiscall type (the ECX receiver is the
// first parameter, which Hex-Rays drops). They are unresolved externs in the FAST client_lib and
// resolve when CGWnd lands.

// Diagnostics + class metadata (free / data):
extern char  BSAssertDialog(int nLine, const char* pszFile, const char* pszExpr);  // 0x49E490; AL continue/stop
extern int   g_meta_110F630;        // 0x0110F630, metadata record whose address slot 0 returns
extern int   g_meta_110F63C;        // 0x0110F63C, metadata scalar slot 1 returns

// Process-global special-window registry: the pooled list a window with the special flag registers into,
// and that ~CGWndBase unlinks itself from. Modelled as the real pooled list (control 0x0110F618, its
// head pointer at 0x0110F61C); the registering code lives in another batch and shares this symbol.
extern LList<CGWndBase*>::Type g_specialWndRegistry;

// --- derived CGWnd methods reached by direct call on the window (real index names) ---
extern int  (__thiscall* DispatchMessageBubbleToParent)(void* self, int a1, int nTag, const void* pMessage, void* pFlag); // 0xB8F150
extern void (__thiscall* GetRect)(void* self, void* pRect4);     // 0xB8F420  fills 4 ints (working rect)
extern void (__thiscall* GetPosition)(void* self, void* pPair);  // 0xB8F460  fills 2 ints (own extent/point)
extern void (__thiscall* GetSize)(void* self, void* pPair);      // 0xB8F480  fills 2 ints (own size)
extern char (__thiscall* GetFlagByte97)(void* pChild, const void* pMessage); // 0xB8F530 special-child input hook; AL = handled
extern char HitTestPoint(int x, int y);                          // 0xB8F3D0  AL = point (x,y) inside this window
extern char (__thiscall* GetMaxChildPriority)(void* pParent);    // 0xB90B70  parent's reorder rank byte
extern int  (__thiscall* SendCommandMessage)(void* pWnd, int nTag, int nValue, int nZero); // 0xB9D8A0
extern void (__thiscall* WndReleaseCapture)(void* pWnd);         // 0xB9D9C0 CGWnd::ReleaseCapture (Win32 name clash -> Wnd prefix)

// Input-routing process globals (free):
extern int   g_inputConsumed_110F610;       // 0x0110F610  forces "handled" when set
extern int   g_inputResetFlag_110F614;      // 0x0110F614  one-shot "swallow" flag
extern void* s_pFocusWindow;                // 0x0110F5FC  current/focus window (routes input past a miss)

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
    // The CGWndBase vptr install at +0x00 is compiler-emitted; m_children self-constructs empty. Field
    // stores mirror the original; the gate bytes +0x60..+0x63, reorder rank +0x29 and anchor offsets
    // +0x72/+0x74 are deliberately left untouched (exact — some wider creation path supplies them).
    m_byReorderKind = 0;
    m_nActive = 1;
    m_pParent = 0;
    m_dw34 = 0;
    m_hgWnd = 0;
    m_bySpecialListFlag = 0;
    m_pExternalChildList = 0;
    m_dw68 = 0;
    m_wAnchorMode = 0;
    m_nPosX = 0;
    m_nPosY = 0;
    m_nExtentX = 0;
    m_nExtentY = 0;
    m_nListLockWrite = 0;
    m_nListLockRead = 0;

    int rectZero[4] = { 0, 0, 0, 0 };
    SetRectangleValue(rectZero);
}

// 0xB912C0
CGWndBase::~CGWndBase()   // ~CObjChild() runs after this body (base dtor, exact)
{
    // The CGWndBase vptr reinstall at entry is compiler-emitted.
    if ( m_bySpecialListFlag )
    {
        // Unlink this window from the process-global special-window registry (first match only).
        for ( LList<CGWndBase*>::Type::iterator it = g_specialWndRegistry.begin();
              it != g_specialWndRegistry.end(); ++it )
        {
            if ( *it == this )
            {
                g_specialWndRegistry.erase(it);
                break;
            }
        }
    }

    if ( m_hgWnd && !BSAssertDialog(75, ".\\gwndbase.cpp", "!m_hgWnd") )
        __debugbreak();

    // The owned child list frees its own nodes in the implicit m_children destructor that runs next; it
    // holds child pointers only, so the child windows themselves are not freed here (as in the original).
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
    m_children.push_back((CGWndBase*)pChild);
    return 0;   // original EAX was the list count-adjust residue (incidental, unused by callers)
}

// 0xB90AC0 (slot 8)
void* CGWndBase::PrependChildReference(void* pChild)
{
    m_children.push_front((CGWndBase*)pChild);
    return &m_children.front();   // original returned the new node's back-link (incidental residue)
}

// 0xB913D0 (slot 9)
void CGWndBase::RemoveChildReference(void* pChild)
{
    LockChildList(2);
    for ( LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it )
    {
        if ( *it == (CGWndBase*)pChild )
        {
            m_children.erase(it);     // removes the first match only; the size drops with it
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
    char rank = GetMaxChildPriority(m_pParent);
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
        WndReleaseCapture(this);
    return SendCommandMessage(this, 0x4004, bEnabled, 0);
}

// 0xB8F270
void CGWndBase::LockChildList(char byMask)
{
    if ( (byMask & 1) != 0 )
    {
        if ( m_nListLockWrite && !BSAssertDialog(276, ".\\gwndbase.cpp", "m_lnListLockWrite == 0") )
            __debugbreak();
        ++m_nListLockRead;
    }
    if ( (byMask & 2) != 0 )
    {
        if ( m_nListLockWrite && !BSAssertDialog(283, ".\\gwndbase.cpp", "m_lnListLockWrite == 0") )
            __debugbreak();
        if ( m_nListLockRead && !BSAssertDialog(284, ".\\gwndbase.cpp", "m_lnListLockRead == 0") )
            __debugbreak();
        ++m_nListLockWrite;
    }
}

// 0xB8F300
void CGWndBase::UnlockChildList(char byMask)
{
    if ( (byMask & 1) != 0 )
    {
        if ( !m_nListLockRead && !BSAssertDialog(294, ".\\gwndbase.cpp", "m_lnListLockRead") )
            __debugbreak();
        --m_nListLockRead;
    }
    if ( (byMask & 2) != 0 )
    {
        if ( !m_nListLockWrite && !BSAssertDialog(301, ".\\gwndbase.cpp", "m_lnListLockWrite") )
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
    char rank = GetMaxChildPriority(m_pParent);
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
    for ( LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it )
    {
        CGWndBase* pChild = *it;
        if ( pChild->m_nActive && !pChild->m_bySpecialListFlag )
            pChild->TranslateSubtree(dx, dy);
    }
    UnlockChildList(1);
    SendCommandMessage(this, 0x4006, 0, 0);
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
    for ( LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it )
    {
        CGWndBase* pChild = *it;
        if ( pChild->m_nActive && !pChild->m_bySpecialListFlag )
            pChild->TranslateSubtree(dx, dy);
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
        GetRect(this, rcWork);
        GetPosition(this, ptA);
        GetSize(this, ptB);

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
    for ( LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it )
    {
        CGWndBase* pChild = *it;
        if ( pChild->m_nActive && !pChild->m_bySpecialListFlag && pChild->m_wAnchorMode )
            pChild->ApplyAnchoring();
    }
    // Resize notification (tag 0x0005 << 16): the descriptor carries the packed new extent.
    struct SExtentNotify { int reserved0; int reserved4; int zero; int packedExtent; } msg;
    msg.zero = 0;
    msg.packedExtent = m_nExtentX | (m_nExtentY << 16);
    int flag = 1;
    DispatchMessageBubbleToParent(this, 0, 0x50000, &msg, &flag);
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
// then to special children (GetFlagByte97), then to normal children (recursive), finally handle it here
// via the hit test (HitTestPoint) and the derived message slots (+0x90 / slot 17 / +0x44). The +0x90
// dispatch helper preserves the exact call shape.
static int CallDerivedWndSlot36(void* self, int nParam, int wParam, int x, int y)
{
    void* pVtbl = *(void**)self;                       // derived CGWnd vtable at runtime
    typedef int (__thiscall* Fn)(void*, int, int, int, int);
    return (*(Fn*)((char*)pVtbl + 0x90))(self, nParam, wParam, x, y);
}

char CGWndBase::DispatchInputTree(void* pMessage)
{
    if ( !m_byEnabled || !m_byInputGate )
        return 0;

    // 1) Reverse-route to the registered external windows, if any. A handled result ends dispatch.
    const int* pMsg = (const int*)pMessage;
    if ( m_pExternalChildList )
    {
        LList<CGWndBase*>::Type& external = *m_pExternalChildList;
        for ( LList<CGWndBase*>::Type::reverse_iterator it = external.rbegin(); it != external.rend(); ++it )
        {
            if ( (*it)->DispatchInputTree(pMessage) )
                return 1;
        }
    }

    // 2) Special children get first refusal through the special-child input hook.
    char bSpecialHandled = 0;
    LockChildList(1);
    for ( LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it )
    {
        CGWndBase* pChild = *it;
        if ( pChild->m_nActive && pChild->m_bySpecialListFlag )
        {
            if ( GetFlagByte97(pChild, pMessage) )
                bSpecialHandled = 1;
        }
    }
    UnlockChildList(1);
    if ( bSpecialHandled )
        return HitTestPoint(pMsg[5], pMsg[6]) != 0;      // a2+20 / a2+24

    // 3) Normal children, in order, recurse; routing-state globals can force or swallow the result.
    LockChildList(1);
    for ( LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it )
    {
        CGWndBase* pChild = *it;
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
    }
    UnlockChildList(1);

    // 4) Handle it here. Mouse-move/button messages post a tagged notification; everything else
    // hit-tests, then routes to the focus window's char slot (+0x90) or the default handler (+0x44).
    int nType = pMsg[1];                               // a2+4
    char result;
    switch ( nType )
    {
      case 256: case 257: case 258:
      {
        int flag = 1;
        result = (char)DispatchMessageBubbleToParent(this, 0, nType << 16, pMsg, &flag);
        break;
      }
      case 260:
      {
        int flag = 1;
        result = (char)DispatchMessageBubbleToParent(this, 0, 0x1000000, pMsg, &flag);
        break;
      }
      case 261:
      {
        int flag = 1;
        result = (char)DispatchMessageBubbleToParent(this, 0, 0x1010000, pMsg, &flag);
        break;
      }
      default:
        result = HitTestPoint(pMsg[5], pMsg[6]);
        if ( result || this == (CGWndBase*)s_pFocusWindow )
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
