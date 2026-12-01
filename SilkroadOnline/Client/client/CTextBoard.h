#pragma once

#include <windows.h>
#include <stddef.h>

// CTextBoard (RTTI .?AVCTextBoard@@, type descriptor 0xEAE738, vftable 0xD9E88C with 17 slots).
// Root class, no base. It owns an embedded CGFontTexture at +0x0C and three pooled VC2005 0x1C
// strings (wide text, narrow auxiliary-texture name, narrow primary-texture name). The object is
// 0x100 bytes (a strong layout inference from the +0x00..+0xFC accesses plus 4-byte alignment and
// CIFWnd starting its next field at +0x184 = +0x84 + 0x100; not an allocation-size constant).
//
// WAVE 1: this port defines the self-contained leaf members only (the five empty virtual hooks, the
// alpha get/set, and the non-virtual flag helpers). Every other slot is declared in exact order to
// keep the 17-slot vtable layout exact, with its body deferred to a later wave (destructor, the x87
// fade update/Render, the layout-value setters whose EAX is an incidental virtual-call residue, and
// the texture setters that cross the embedded CGFontTexture, the texture-cache manager and by-value
// 0x1C string arguments). The constructor and the x87 fade helpers are likewise deferred.
class CTextBoard
{
public:
    // --- vtable, 17 slots in exact order (0xD9E88C) ---
    // slot 0: 0x655C80 scalar deleting destructor, generated from this destructor. DEFERRED body
    // (teardown crosses the embedded CGFontTexture 0x8B3CD0 and the three pooled strings).
    virtual ~CTextBoard();
    // slot 1: 0x655470 UpdateFade. DEFERRED (x87 compare/rounding chain + virtual OnFadeComplete).
    virtual void UpdateFade(float deltaSeconds);
    // slot 2: 0x655D50 Render. DEFERRED (render-state/device + state-leak bug CL to be filed when defined).
    virtual void Render();
    // slot 3: 0x4F4CC0 OnLayoutChanged. Empty hook (raw body is a bare `ret`); preserves EAX.
    virtual void OnLayoutChanged();
    // slot 4: 0x4F4CD0 DrawText. Empty hook.
    virtual void DrawText();
    // slot 5: 0x4F4CE0 SetLayoutValue1. DEFERRED (stores +0x04 then tail-calls slot 3; its EAX is the
    // incidental residue of that virtual call, not a stable value — needs an asm-exact body).
    virtual int SetLayoutValue1(int value);
    // slot 6: 0x4F4D00 SetLayoutValue2. DEFERRED (stores +0x08, same slot-3 call).
    virtual int SetLayoutValue2(int value);
    // slot 7: 0x655AD0 OnFadeComplete. Empty hook.
    virtual void OnFadeComplete();
    // slot 8: 0x655AE0 GetAlpha. Returns the current-alpha byte at +0xA9.
    virtual unsigned char GetAlpha();
    // slot 9: 0x655460 SetAlpha. Stores the current-alpha byte at +0xA9, returns it.
    virtual unsigned char SetAlpha(unsigned char alpha);
    // slot 10: 0x4F4D20 OnTextBoardEvent. Empty hook (event semantics unresolved).
    virtual void OnTextBoardEvent();
    // slot 11: 0x655AF0 DrawPrimaryTexture. Empty hook.
    virtual void DrawPrimaryTexture();
    // slot 12: 0x655590 SetPrimaryTexturePath. DEFERRED (C-string adapter to slot 13).
    virtual void SetPrimaryTexturePath(const char* path);
    // slot 13: 0x655680 SetPrimaryTextureName. DEFERRED (by-value 0x1C string + two unused args; writes +0xB4).
    virtual void SetPrimaryTextureName(void* nameByValue, int unusedA, int unusedB);
    // slot 14: 0x655820 ReplacePrimaryTextureName. DEFERRED (by-value 0x1C string + two unused args).
    virtual void ReplacePrimaryTextureName(void* nameByValue, int unusedA, int unusedB);
    // slot 15: 0x655510 SetPrimaryTexturePointer. DEFERRED (raw texture-pointer setter).
    virtual void SetPrimaryTexturePointer(void* texture);
    // slot 16: 0x655570 ForgetPrimaryTexture. DEFERRED (releases the current primary texture).
    virtual void ForgetPrimaryTexture();

    // --- non-virtual helpers (flag leaves, fully self-contained) ---
    // 0x6553D0: OR mask into the +0xF8 flags and return the updated DWORD.
    int AddFlags(int mask);
    // 0x655410: zero the +0xF8 flags and return 0. Dead under the supplied caller/vtable evidence,
    // but a real CTextBoard member (not library/foreign), so it is ported.
    int ClearFlags();
    // 0x655420: return whether any requested flag bit is set in +0xF8 (AL-only in the original).
    bool HasAnyFlags(int mask);

public:
    // Layout. Opaque spans are kept as exact-width raw storage so no field is invented; see the G34
    // field table. Offsets are asserted below.
    // +0x00 vptr (implicit)
    int           m_layoutValue1;              // +0x04 first layout/control value (ctor writes 1)
    int           m_layoutValue2;              // +0x08 second layout/control value (ctor writes 1)
    unsigned char m_fontTexture[0x68];         // +0x0C embedded CGFontTexture (own class, later wave)
    unsigned char m_textString[0x1C];          // +0x74 pooled wide text string (VC2005 0x1C layout)
    DWORD         m_dw90;                       // +0x90 control/color (ctor 0xFFFFFFFF)
    DWORD         m_dw94;                       // +0x94 unspecified (ctor 0)
    DWORD         m_fontContextHandle;          // +0x98 font/context handle
    DWORD         m_textureFactorColor;         // +0x9C texture-factor RGB/control value (ctor 0)
    unsigned char m_unknownA0[8];              // +0xA0 unknown storage (no seed access)
    unsigned char m_fadeStartAlpha;            // +0xA8 fade starting alpha (uninitialized by ctor)
    unsigned char m_currentAlpha;              // +0xA9 current alpha (ctor 255)
    unsigned char m_fadeEndAlpha;              // +0xAA fade ending alpha (uninitialized by ctor)
    unsigned char m_padAB;                     // +0xAB alignment byte (no access)
    float         m_fadeDuration;              // +0xAC fade duration (ctor 0)
    float         m_fadeElapsed;               // +0xB0 fade elapsed (ctor 0)
    void*         m_savedPrimaryTexture;       // +0xB4 saved/associated primary texture pointer
    void*         m_auxCachedTexture;          // +0xB8 auxiliary cached texture pointer
    unsigned char m_auxTextureName[0x1C];      // +0xBC pooled narrow auxiliary texture name
    void*         m_currentPrimaryTexture;     // +0xD8 current primary texture pointer
    unsigned char m_primaryTextureName[0x1C];  // +0xDC pooled narrow primary texture name
    DWORD         m_flags;                      // +0xF8 flags (mask 0x1 suppresses primary cleanup)
    unsigned char m_primaryDrawEnabled;        // +0xFC primary-texture draw-enabled byte
    unsigned char m_padFD[3];                  // +0xFD inferred trailing alignment (part of 0x100)
};

C_ASSERT(offsetof(CTextBoard, m_layoutValue1)        == 0x04);
C_ASSERT(offsetof(CTextBoard, m_layoutValue2)        == 0x08);
C_ASSERT(offsetof(CTextBoard, m_fontTexture)         == 0x0C);
C_ASSERT(offsetof(CTextBoard, m_textString)          == 0x74);
C_ASSERT(offsetof(CTextBoard, m_dw90)                == 0x90);
C_ASSERT(offsetof(CTextBoard, m_fontContextHandle)   == 0x98);
C_ASSERT(offsetof(CTextBoard, m_textureFactorColor)  == 0x9C);
C_ASSERT(offsetof(CTextBoard, m_fadeStartAlpha)      == 0xA8);
C_ASSERT(offsetof(CTextBoard, m_currentAlpha)        == 0xA9);
C_ASSERT(offsetof(CTextBoard, m_fadeEndAlpha)        == 0xAA);
C_ASSERT(offsetof(CTextBoard, m_fadeDuration)        == 0xAC);
C_ASSERT(offsetof(CTextBoard, m_fadeElapsed)         == 0xB0);
C_ASSERT(offsetof(CTextBoard, m_savedPrimaryTexture) == 0xB4);
C_ASSERT(offsetof(CTextBoard, m_auxCachedTexture)    == 0xB8);
C_ASSERT(offsetof(CTextBoard, m_auxTextureName)      == 0xBC);
C_ASSERT(offsetof(CTextBoard, m_currentPrimaryTexture) == 0xD8);
C_ASSERT(offsetof(CTextBoard, m_primaryTextureName)  == 0xDC);
C_ASSERT(offsetof(CTextBoard, m_flags)               == 0xF8);
C_ASSERT(offsetof(CTextBoard, m_primaryDrawEnabled)  == 0xFC);
C_ASSERT(sizeof(CTextBoard) == 0x100);
