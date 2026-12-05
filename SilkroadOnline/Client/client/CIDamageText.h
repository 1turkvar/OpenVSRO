#pragma once

#include <windows.h>
#include <stddef.h>       // offsetof
#include "BSNet/CClassLink.h"   // CClassLink<T>
#include "CIOBillboard.h"
#include "SInterp.h"

// CIDamageText (RTTI .?AVCIDamageText@@, primary vftable 0xDE54EC, 19 slots; secondary vftable 0xDE54DC for
// the CAnimationCallback base; runtime-class record 0x0110A730, registered at 0xD77050 under CIOBillboard's
// record): the floating damage number of a hit: a CIOBillboard of digit quads that rises, grows and fades for
// 3 seconds, then removes itself. sizeof 0x1E8 (the factory CreateObject 0xA46B70 allocates 488 bytes): the
// CIOBillboard base, the CClassLink<CIDamageText> list entry (own list, statics 0xEC5C3C..; CGWeatherManager
// updates and renders the list) and three float blends: the vertical offset, the scale and the alpha.
//
// vftable (declaration order is slot order; slots 3-8, 11-18 are CIObject's / CIOBillboard's):
//   0 GetClassMetadataAddress 0xA46930 (override)    9 Update  0xA465A0 (override)
//   1 GetClassMetadataValue   0xA46940 (override)   10 Render  0xA46350 (override: RenderBillboard)
//   2 ~CIDamageText / scalar  0xA46BE0 (override)
class CIDamageText : public CIOBillboard
{
public:
    // 0xA46930 (slot 0): the CIDamageText runtime-class record 0x0110A730.
    virtual void* GetClassMetadataAddress();
    // 0xA46940 (slot 1): the record's +0x0C dword, its base-class link.
    virtual int GetClassMetadataValue();
    // 0xA46950; scalar deleting thunk 0xA46BE0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CIDamageText();

    // 0xA465A0 (slot 9): within 3000 ms of age: step the three blends by the frame time, put the vertical
    // blend into the origin (up or down by m_byDirection), the scale blend (and the screen size / 1600 x 1200)
    // into the scale and the alpha blend into the colour's alpha byte, refresh the elements. After that the
    // text is removed.
    virtual void Update();
    // 0xA46350 (slot 10, a jump thunk): draw the quads (RenderBillboard 0xA62860).
    virtual void Render();

public:
    // 0xA468F0: CIOBillboard base, both vptrs, the CClassLink<CIDamageText> member constructor (0xA46700);
    // m_dwUnknown1E0, m_byUnknown1E4 and m_byDirection are 0. The three blends stay untouched (exact).
    CIDamageText();

    // 0xA46B70: factory create entry of the runtime-class record: MemCacheAlloc(0x1E8) + ctor; NULL when the
    // allocation fails.
    static CIDamageText* CreateObject();
    // 0xA46320: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIDamageText* pObject);

    // 0xA46980 (callers 0x9CEEF9, 0x9D91B9): move the vertical blend by fOffset (both its current value and
    // its target; the blend then restarts towards the moved target).
    void OffsetVerticalAnimation(float fOffset);

    // 0xA46590: the current vertical offset of the blend.
    float GetVerticalOffset() const { return m_vertical.vCurrent; }
    // 0xA46340: the byte at +0x1E4 (never set after the constructor).
    BYTE GetByte1E4() const { return m_byUnknown1E4; }

public:
    CClassLink<CIDamageText>  m_link;           // +0x170 entry in the CIDamageText object list (statics 0xEC5C3C..)
    SInterpFloat              m_vertical;       // +0x180 the vertical offset (in 1600 x 1200 screen units)
    SInterpFloat              m_scale;          // +0x1A0 the size factor
    SInterpFloat              m_alpha;          // +0x1C0 the opacity 0 .. 1
    DWORD                     m_dwUnknown1E0;   // +0x1E0 0 after the constructor
    BYTE                      m_byUnknown1E4;   // +0x1E4 0 after the constructor (GetByte1E4)
    BYTE                      m_byDirection;    // +0x1E5 1: the text rises, else it sinks
    BYTE                      m_abyPadding1E6[2]; // +0x1E6

private:
    CIDamageText(const CIDamageText&);              // not defined; no copy reached in the original
    CIDamageText& operator=(const CIDamageText&);   // not defined
};

C_ASSERT(sizeof(CIDamageText) == 0x1E8);
C_ASSERT(offsetof(CIDamageText, m_link)          == 0x170);
C_ASSERT(offsetof(CIDamageText, m_vertical)      == 0x180);
C_ASSERT(offsetof(CIDamageText, m_scale)         == 0x1A0);
C_ASSERT(offsetof(CIDamageText, m_alpha)         == 0x1C0);
C_ASSERT(offsetof(CIDamageText, m_dwUnknown1E0)  == 0x1E0);
C_ASSERT(offsetof(CIDamageText, m_byUnknown1E4)  == 0x1E4);
C_ASSERT(offsetof(CIDamageText, m_byDirection)   == 0x1E5);

// 0x0110A730: the CIDamageText runtime-class record (defined in CIDamageText.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIDamageTextRuntimeClass;
