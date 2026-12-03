#pragma once

#include <windows.h>

class CIEntity;

// SDecoView: the CIDeco slots CICharactor calls on its attached decorations (m_decoList elements are
// CIDeco descendants such as CIDecoSkill; CIDeco itself, RTTI .?AVCIDeco@@, ctor 0xA47C80, is
// unported). A CIDeco is a CIEntity (slots 0-13) plus the slots below; typed-vtable view idiom.
// Replace with the real CIDeco header once it is ported. The deletion goes through the real
// CIEntity virtual destructor.
struct SDecoView
{
    struct Vtbl
    {
        void* reserved_00_13[14];                                     // slots 0..13 (CIEntity)
        // slot 14 (+0x38): nonzero while the decoration is still running; 0 = finished, delete it.
        int  (__thiscall* IsRunning)(SDecoView* pDeco);
        // slot 15 (+0x3C): draw it (CICharactor::Render).
        void (__thiscall* Render)(SDecoView* pDeco);
        // slot 16 (+0x40): forward a model option (CICharactor::SetModelOption).
        void (__thiscall* SetModelOption)(SDecoView* pDeco, int nMode);
    };
    const Vtbl* vfptr;   // +0x00

    static SDecoView* From(CIEntity* pDeco) { return reinterpret_cast<SDecoView*>(pDeco); }
};
