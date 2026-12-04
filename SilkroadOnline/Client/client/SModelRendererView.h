#pragma once

#include <windows.h>
#include <d3d9.h>       // D3DLIGHT9

class ICompoundObj;

// SModelRendererView: a minimal typed view of the renderer object held at +0x20 of the engine render
// context (CGlobalObj::m_pRenderer; the accessor 0xBC1030, reached through the inlined thunk 0xBBDA90):
// a CObjRendererVS (0x140 bytes, constructor 0xBF7640; IObjRenderer-derived). The class is not ported. Only the slots CIObject::Render calls are modelled; slot 10 takes the model, the other
// three are argument-free passes whose individual roles are not recovered, so they keep their slot
// numbers.
struct SModelRendererView
{
    struct Vtbl
    {
        // slot 0 (+0x00): the scalar deleting destructor (CGlobalObj deletes the renderer with flags 1).
        void (__thiscall* DeletingDestructor)(SModelRendererView* pRenderer, unsigned int nFlags);
        // slot 1 (+0x04): create the device objects of a new renderer (CGlobalObj::CreateObjectRenderer).
        BOOL (__thiscall* Create)(SModelRendererView* pRenderer);
        // slot 2 (+0x08): release them (CGlobalObj::ReleaseRendererResources).
        void (__thiscall* Release)(SModelRendererView* pRenderer);
        void (__thiscall* RenderPass3)(SModelRendererView* pRenderer);              // slot 3  (+0x0C)
        void* reserved_04;                                                           // slot 4
        void (__thiscall* RenderPass5)(SModelRendererView* pRenderer);              // slot 5  (+0x14)
        void (__thiscall* RenderPass6)(SModelRendererView* pRenderer);              // slot 6  (+0x18)
        // slots 7 / 8 (+0x1C / +0x20): the device is lost / was reset (CGame's render-event handler,
        // messages 0x801 / 0x802).
        void (__thiscall* InvalidateDeviceObjects)(SModelRendererView* pRenderer);  // slot 7
        void (__thiscall* RestoreDeviceObjects)(SModelRendererView* pRenderer);     // slot 8
        void* reserved_09;                                                           // slot 9

        // slot 10 (+0x28): queue the model for rendering (second argument 0 at every CIObject call).
        void (__thiscall* SubmitModel)(SModelRendererView* pRenderer, ICompoundObj* pModel, int nZero);
        void* reserved_11_13[3];                                                     // slots 11..13
        // slot 14 (+0x38; CObjRendererVS::SetFog 0xBEEB80): the fog range of the vertex shaders (the
        // world passes its fog start / end and 0, or 10000 / 10000 with the fog off).
        void (__thiscall* SetFog)(SModelRendererView* pRenderer, float fStart, float fEnd, float fDensity);
        void* reserved_15_18[4];                                                     // slots 15..18
        // slot 19 (+0x4C): advance the renderer by dwElapsed ms (CGame's PrepareOverlayRenderState
        // passes g_dwElapsedTime before the 2D pass).
        void (__thiscall* AdvanceTime)(SModelRendererView* pRenderer, DWORD dwElapsed);
        // slot 20 (+0x50; CObjRendererVS::ClearTexture 0xBEEFD0): before a model is drawn on its own
        // (SWorld::RenderObjectShadowTargets, into the shadow map).
        void (__thiscall* ClearTexture)(SModelRendererView* pRenderer);
        // slot 21 (+0x54; CObjRendererVS::RenderObjectWithoutTranslation 0xBF4FB0): draw the model at once,
        // without its world translation (SWorld::RenderObjectShadowTargets: around the shadow camera).
        void (__thiscall* RenderObjectWithoutTranslation)(SModelRendererView* pRenderer, ICompoundObj* pModel);
        void* reserved_22_24[3];                                                     // slots 22..24
        // slot 25 (+0x64; CObjRendererVS::SetDirectionalLight 0xBEECC0): the directional light (a
        // D3DLIGHT9 of type D3DLIGHT_DIRECTIONAL; SWorld::ApplyWorldLight passes its light 0).
        void (__thiscall* SetDirectionalLight)(SModelRendererView* pRenderer, const D3DLIGHT9* pLight);
        // slot 26 (+0x68): set the dynamic point light (CICharactor::OnAnimationEvent kind 5 passes
        // its D3DLIGHT9; kind 6 passes NULL to remove it).
        void (__thiscall* SetDynamicLight)(SModelRendererView* pRenderer, const void* pLight);
    };
    const Vtbl* vfptr;   // +0x00
};
