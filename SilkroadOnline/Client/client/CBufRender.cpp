#include "CBufRender.h"
#include "BSLib/BSDebug.h"   // BSAssertDialog
#include "CRStateMgr.h"      // g_RStateMgr: the D3D9 device

// Source file name used by the two assertions (BufRender.cpp lines 49 and 50).
static const char s_szBufRenderFile[] = "BufRender.cpp";

// 0x9ED940
CBufRender::CBufRender()
{
    // Install the vftable, then zero the nine data DWORDs. Original write order: +8, +4, +0C, +14,
    // +10, +18, +1C, +20, +24 (all zero).
    m_pSurface      = 0;
    m_pTexture      = 0;
    m_pDepthSurface = 0;
    m_field14       = 0;
    m_field10       = 0;
    m_blRendering   = 0;
    m_blOldRendring = 0;
    m_pSavedTarget  = 0;
    m_pSavedDepth   = 0;
}

// 0x9EDAD0
CBufRender::~CBufRender()
{
    // The vftable is reinstalled by the compiler, then cleanup is delegated to ReleaseResources
    // (original: a tail-jump to 0x9ED970 with ECX preserved).
    ReleaseResources();
}

// 0x9EDB60
int CBufRender::BeginRendering(int oldSceneState)
{
    if (!m_pTexture || !m_pDepthSurface)
        return 0;

    if (m_blRendering)
        if (!BSAssertDialog(49, s_szBufRenderFile, "m_blRendering == false"))
            __debugbreak();
    if (m_blOldRendring)
        if (!BSAssertDialog(50, s_szBufRenderFile, "m_blOldRendring == false"))
            __debugbreak();

    // If asked to take over an already-running scene, end it first; any nonzero result aborts.
    if (oldSceneState != 0)
        if (g_RStateMgr.m_pDevice->EndScene() != 0)
            return 0;

    m_blOldRendring = oldSceneState;
    m_blRendering   = 1;

    // Acquire the texture's level-0 surface and save the device's current target + depth.
    m_pTexture->GetSurfaceLevel(0, &m_pSurface);
    g_RStateMgr.m_pDevice->GetRenderTarget(0, &m_pSavedTarget);
    g_RStateMgr.m_pDevice->GetDepthStencilSurface(&m_pSavedDepth);

    // Bind our own targets.
    g_RStateMgr.m_pDevice->SetRenderTarget(0, m_pSurface);
    g_RStateMgr.m_pDevice->SetDepthStencilSurface(m_pDepthSurface);

    // Begin the scene; clear only on signed-success.
    if ((int)g_RStateMgr.m_pDevice->BeginScene() >= 0)
        g_RStateMgr.m_pDevice->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xFF000000, 1.0f, 0);

    return 1;
}

// 0x9EDC90
int CBufRender::EndRendering()
{
    if (!m_blRendering)
        return 0;

    // A nonzero EndScene result exits before any restore/release (object stays active; preserved).
    if (g_RStateMgr.m_pDevice->EndScene() != 0)
        return 0;

    // Restore the saved device target and depth.
    g_RStateMgr.m_pDevice->SetRenderTarget(0, m_pSavedTarget);
    g_RStateMgr.m_pDevice->SetDepthStencilSurface(m_pSavedDepth);

    // Release the three temporary references in order +20, +24, +8, each only when non-null.
    if (m_pSavedTarget) { m_pSavedTarget->Release(); m_pSavedTarget = 0; }
    if (m_pSavedDepth)  { m_pSavedDepth->Release();   m_pSavedDepth  = 0; }
    if (m_pSurface)     { m_pSurface->Release();         m_pSurface     = 0; }

    // Optionally resume the previously-running scene (result ignored).
    if (m_blOldRendring)
        g_RStateMgr.m_pDevice->BeginScene();

    m_blRendering   = 0;
    m_blOldRendring = 0;
    return 1;
}
