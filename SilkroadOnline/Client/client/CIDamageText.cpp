#include "CIDamageText.h"
#include "SGWndRuntimeClass.h"
#include "CGame.h"                              // GetCurrentDisplayConfig (0x4F9CD0)
#include "SDisplayConfig.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime

// The CIDamageText list auto-links its members (flag 0x00EC5C3C is 1 in .data).
template <> BOOL CClassLink<CIDamageText>::ms_bAutoLink = TRUE;

// 0x0110A730 (registered at 0xD77050): "CIDamageText", sizeof 0x1E8, base CIOBillboard.
SGWndRuntimeClass g_CIDamageTextRuntimeClass("CIDamageText", CIDamageText::CreateObject,
                                             CIDamageText::DestroyObject, &g_CIOBillboardRuntimeClass,
                                             sizeof(CIDamageText), 0);

namespace
{
    // The text lives this long (ms).
    const DWORD kLifetimeMs = 3000;
    // The layout the offsets and sizes are given for; the text is scaled to the real screen.
    const double kLayoutWidth  = 1600.0;
    const double kLayoutHeight = 1200.0;
    // The alpha blend is 0 .. 1; the colour byte is 0 .. 255.
    const double kAlphaByteScale = 255.0;
    const int    kAlphaShift     = 24;
    // m_byDirection value of a rising text.
    const BYTE   kDirectionUp = 1;
}

// 0xA468F0
CIDamageText::CIDamageText()
{
    // The CIOBillboard base ctor (0xA62E90) runs first, then both vptrs and the CClassLink<CIDamageText>
    // member ctor (0xA46700). The three blends are left untouched (exact).
    m_dwUnknown1E0 = 0;
    m_byUnknown1E4 = 0;
    m_byDirection  = 0;
}

// 0xA46950
CIDamageText::~CIDamageText()
{
    // Both vptrs are set to CIDamageText's tables, the link member is destroyed (0xA46400 unlinks it), then
    // ~CIOBillboard (0xA62500) runs.
}

// 0xA46B70
CIDamageText* CIDamageText::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIDamageText));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIDamageText();
}

// 0xA46320
void CIDamageText::DestroyObject(CIDamageText* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction, then
    // MemCacheFree of the block (0xA46BE0).
    if (pObject)
    {
        pObject->~CIDamageText();
        MemCacheFree(pObject);
    }
}

// 0xA46930 (slot 0)
void* CIDamageText::GetClassMetadataAddress()
{
    return &g_CIDamageTextRuntimeClass;
}

// 0xA46940 (slot 1)
int CIDamageText::GetClassMetadataValue()
{
    return (int)g_CIDamageTextRuntimeClass.pParent;
}

// 0xA465A0 (slot 9)
void CIDamageText::Update()
{
    if (m_dwElapsedTime > kLifetimeMs)
    {
        RequestRemoval();
        return;
    }

    float fScaleX = (float)((double)GetCurrentDisplayConfig()->nScreenWidth / kLayoutWidth);
    float fScaleY = (float)((double)GetCurrentDisplayConfig()->nScreenHeight / kLayoutHeight);
    m_vertical.Step(g_fElapsedTime);
    m_scale.Step(g_fElapsedTime);
    m_alpha.Step(g_fElapsedTime);

    BYTE byAlpha;
    float fAlpha = m_alpha.vCurrent;
    if (fAlpha > 1.0)
        byAlpha = 0xFF;
    else
        byAlpha = (BYTE)(int)(fAlpha * kAlphaByteScale);

    float fScale = m_scale.vCurrent;
    m_vScale.x = fScale * fScaleX;
    m_vScale.y = fScale * fScaleY;
    if (m_byDirection == kDirectionUp)
        m_vOrigin.y = (float)(fScaleY * m_vertical.vCurrent);
    else
        m_vOrigin.y = (float)(fScaleY * -m_vertical.vCurrent);
    m_dwColor &= 0x00FFFFFF;
    m_dwColor |= (DWORD)byAlpha << kAlphaShift;
    UpdateBillboardElements();
}

// 0xA46350 (slot 10)
void CIDamageText::Render()
{
    RenderBillboard();
}

// 0xA46980
void CIDamageText::OffsetVerticalAnimation(float fOffset)
{
    float fNewCurrent = fOffset + m_vertical.vCurrent;
    float fNewTarget  = (float)((double)fOffset + m_vertical.vTarget);
    m_vertical.Reset(fNewCurrent);
    m_vertical.SetTarget(fNewTarget);
}
