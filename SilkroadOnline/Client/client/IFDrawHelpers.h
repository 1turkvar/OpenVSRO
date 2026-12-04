#pragma once

#include <d3d9.h>          // IDirect3DDevice9, IDirect3DBaseTexture9, D3DFVF_*, D3DPT_TRIANGLEFAN
#include "CBufRender.h"    // g_pGfxDevice_1112428 (the D3D9 device / render-state wrapper)
#include "ISNGDynVB.h"     // the dynamic vertex-buffer ring g_pFontDynVB_EECD74
#include "SIFVertex.h"

// The interface windows' quad drawing, inlined into every CIF* draw of the original (CIFWnd's
// DrawPrimaryTexture / DrawFlatBuffered, CIFFrame's corner and edge tiles): the cached FVF and stage-0
// texture binds, the cached texture-stage states, and the append-to-ring + triangle-fan draw of four
// pre-transformed SIFVertex vertices.

// --- render-state caches (shared with CTextBoard / CNGFontCharManager / CEFRenderSystem) ---
extern int  (__thiscall* FlushRenderStates)(void* pWrapper);    // 0x4700A0
extern "C" void RestoreTextureCoordinateModes(void);            // 0x6554C0 (alpha op / arg1 back to 2)
extern IDirect3DBaseTexture9* g_pCurTexStage0;        // 0x1112830
extern int                    g_bTexBindCacheEnabled; // 0x1112E48
extern DWORD                  g_dwCurFVF;             // 0x111282C
extern int                    g_bFvfLocked;           // 0x1112E58
extern int   g_nTrianglesDrawn;       // 0x1112E50
extern int   g_nDrawCalls;            // 0x1112E54

namespace IFDraw
{
    const DWORD IF_FVF = D3DFVF_XYZRHW | D3DFVF_TEX1;   // 0x104

    inline IDirect3DDevice9* Device()
    {
        // g_pGfxDevice_1112428 is the D3D9 device (its vtable is the device vtable).
        return reinterpret_cast<IDirect3DDevice9*>(g_pGfxDevice_1112428);
    }

    // The cached SetFVF of the interface draws.
    inline void BindInterfaceFvf()
    {
        if ( g_dwCurFVF != IF_FVF )
        {
            g_dwCurFVF = IF_FVF;
            if ( !g_bFvfLocked )
                Device()->SetFVF(IF_FVF);
        }
    }

    // The cached SetTexture(0, pTexture) (skipped while the bind cache is disabled).
    inline void BindStage0Texture(IDirect3DBaseTexture9* pTexture)
    {
        if ( g_pCurTexStage0 != pTexture && g_bTexBindCacheEnabled )
        {
            g_pCurTexStage0 = pTexture;
            Device()->SetTexture(0, pTexture);
        }
    }

    // The cached SetTextureStageState(0, type, value) through one of the stage-0 caches.
    inline void SetStage0State(DWORD& dwCache, D3DTEXTURESTAGESTATETYPE type, DWORD dwValue)
    {
        if ( dwCache != dwValue )
        {
            dwCache = dwValue;
            Device()->SetTextureStageState(0, type, dwValue);
        }
    }

    // Append four vertices to the dynamic ring and draw them as a triangle fan of two triangles.
    inline void DrawQuadFan(const SIFVertex* pVertices)
    {
        int nBaseVertex;
        if ( g_pFontDynVB_EECD74->vtbl->AppendVertices(g_pFontDynVB_EECD74, pVertices, 4 * sizeof(SIFVertex),
                                                     &nBaseVertex) )
        {
            IDirect3DVertexBuffer9* pBuffer = g_pFontDynVB_EECD74->vtbl->GetVertexBuffer(g_pFontDynVB_EECD74);
            Device()->SetStreamSource(0, pBuffer, 0, sizeof(SIFVertex));
            FlushRenderStates(&g_pGfxDevice_1112428);
            g_nTrianglesDrawn += 2;
            ++g_nDrawCalls;
            Device()->DrawPrimitive(D3DPT_TRIANGLEFAN, nBaseVertex, 2);
        }
    }
}
