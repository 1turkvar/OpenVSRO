#include "client/CVertexShader.h"

#include <d3dx9.h>              // ID3DXBuffer (shader assembly blob)

#include "CBufRender.h"         // IGfxDevice* g_pGfxDevice_1112428 (the D3D9 device global, 0x1112428)
#include "BSLib/PoolStl.h"      // LString (c_str / size)
#include "BSLib/BSDebug.h"      // BSAssertDialog

// --- Device-state singleton and shader assembler (owners unported; typed externs) ---------------------
// The CDDJD3D device-state singleton lives at 0x1112428. Its first field is the live IDirect3DDevice9*
// (so g_pGfxDevice_1112428's VALUE is the device, exactly as CBufRender / the render helpers read it);
// field +0x404 is the cached FVF (module global 0x111282C); field +0xA30 is the cached vertex shader.

// 0xBEE910: CDDJD3D::SetVertexShader -- set the device vertex shader with a redundant-set cache
// (singleton+0xA30) and re-apply the cached FVF when clearing to null. Called with the singleton base,
// which is &g_pGfxDevice_1112428 (the device pointer is its first field), like the other Cached* helpers.
extern HRESULT (__thiscall* CachedVertexShaderSet)(void* pWrapper, IDirect3DVertexShader9* pShader);  // 0xBEE910

// The cached FVF slot (device-state singleton +0x404 == module global 0x111282C); Bind invalidates it.
extern DWORD g_dwCurFVF;        // 0x111282C

// 0xC81970: AssembleShader (Shader.cpp free fn) -- D3DXAssembleShader(src, len, 0, 0, 0, &blob, 0) plus
// an assert on failure. Returns the HRESULT.
extern HRESULT AssembleShader(const void* pSrcData, UINT srcLen, ID3DXBuffer** ppShader);  // 0xC81970

// The live D3D9 device: the device-state singleton's first field. Cast exactly as the repo's render
// helpers do (g_pGfxDevice_1112428's vtable IS the device vtable).
static IDirect3DDevice9* GfxDevice()
{
    return reinterpret_cast<IDirect3DDevice9*>(g_pGfxDevice_1112428);
}

static const char* const s_szVertexShaderFile =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\VertexShader.cpp";

// 0xC5A710
CVertexShader::CVertexShader()
    : m_pVertexShader(NULL), m_pVertexDeclaration(NULL)
{
}

// 0xC5A7B0: release the D3D objects (the CShader base destructor then reinstates its vptr, done by the
// compiler). operator new maps to CRT malloc here, so the scalar deleting thunk frees with CRT free.
CVertexShader::~CVertexShader()
{
    Release();
}

// 0xC5A8D0 (slot 1)
void CVertexShader::Bind()
{
    CachedVertexShaderSet(&g_pGfxDevice_1112428, m_pVertexShader);
    // quirk: invalidate the cached FVF after setting the shader, forcing the next FVF set to re-apply.
    g_dwCurFVF = 0xEFFFFFFF;
    GfxDevice()->SetVertexDeclaration(m_pVertexDeclaration);
}

// 0xC5A730 (slot 2)
void CVertexShader::Release()
{
    if (m_pVertexShader)
    {
        m_pVertexShader->Release();
        m_pVertexShader = NULL;
    }
    if (m_pVertexDeclaration)
    {
        m_pVertexDeclaration->Release();
        m_pVertexDeclaration = NULL;
    }
}

// 0xC5A930
void CVertexShader::Create(const LString& shaderSource, const D3DVERTEXELEMENT9* pDecl)
{
    // quirk: Release first, so a re-create is leak-free.
    Release();

    ID3DXBuffer* pShaderBlob = NULL;

    GfxDevice()->CreateVertexDeclaration(pDecl, &m_pVertexDeclaration);
    if (!m_pVertexDeclaration &&
        !BSAssertDialog(70, s_szVertexShaderFile, "m_pVertexDeclaration"))
    {
        __debugbreak();
    }

    AssembleShader(shaderSource.c_str(), static_cast<UINT>(shaderSource.size()), &pShaderBlob);

    if (GfxDevice()->CreateVertexShader(
            static_cast<const DWORD*>(pShaderBlob->GetBufferPointer()), &m_pVertexShader) &&
        !BSAssertDialog(76, s_szVertexShaderFile, "Failed to create vertex VertexShader"))
    {
        __debugbreak();
    }

    if (pShaderBlob)
    {
        pShaderBlob->Release();
    }
}
