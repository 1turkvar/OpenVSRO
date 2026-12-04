#include "CObjRendererVS.h"
#include <stdio.h>
#include <string.h>              // strlen
#include <intrin.h>              // __debugbreak
#include "BSLib/BSDebug.h"       // BSAssertDialog (0x49E490)
#include "CGlobalObj.h"          // g_GlobalObj (0x01112FB0): the render context
#include "CRStateMgr.h"          // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "CFrustum.h"            // g_matrixPool64_1112F10 (the 64-byte matrix pool)
#include "CVertexShader.h"
#include "CShaderBlockManager.h"
#include "CCompoundObj.h"
#include "CRTGeometry.h"
#include "CRTSocket.h"
#include <strsafe.h>             // StringCchPrintfA (last: it deprecates the unsafe CRT names)

class IFileManager;

// Unported callees of the object passes (VC2005 has no free __thiscall declaration: the receiver is the
// first parameter).
extern void (__thiscall* CCompoundObj_ApplyFogState)(CCompoundObj* pModel, DWORD* pFogOverrideFlags);              // 0xC31450
extern void (__thiscall* CCompoundObj_RenderOverlays)(CCompoundObj* pModel);                                       // 0xC30FA0
extern void (__thiscall* CCompoundObj_RenderProjectedOverlays)(CCompoundObj* pModel);                              // 0xC30D50
extern void (__thiscall* CRTModDriver_ResetModifiers)(CRTModDriver* pDriver);                                      // 0xC44FF0
extern void (__thiscall* CRTModDriver_SetModifierRange)(CRTModDriver* pDriver, DWORD dwGeometryKey,
                                                        SCompoundMaterial* pMaterial, DWORD* pModifierFlags);      // 0xC45110
extern void (__thiscall* CRTModDriver_SetModifierValue)(CRTModDriver* pDriver, DWORD dwGeometryKey,
                                                        DWORD* pModifierFlags);                                    // 0xC452B0
extern void (__thiscall* CRTSocket_SetScale)(CRTSocket* pSocket, float fScale);                                    // 0xC4AAF0
extern void (__thiscall* Mixer_UpdateTransform)(CAniMixer* mixer, DWORD dt, int intermediate);                     // 0xC54200
extern void UpdateCompoundPhysiqueState_C526E0(CCompoundObj* self, BOOL predicate);                                // 0xC526E0
// The shader-block cache (CShaderBlockManager is ported; these two members are not).
extern CShaderBlock* (__thiscall* CShaderBlockManager_GetOrLoadShaderBlock)(CShaderBlockManager* pManager,
                                                                            IFileManager* pFileManager,
                                                                            const LString* pPath);       // 0xC59650
extern BOOL (__thiscall* CShaderBlockManager_ResolveDefines)(CShaderBlockManager* pManager, const LString* pDefines,
                                                             LString* pSource);                          // 0xC57B50

namespace
{
    const char s_szObjRendererVSFile[] = "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\ObjRendererVS.cpp";

    // SetPointLight: the point light's ambient colour is divided by this before it reaches the shader.
    const float POINT_LIGHT_COLOR_SCALE = 1.67f;

    // The shader sources (the data pack) and the #define names of the permutations.
    const char* const s_aszShaderFile[2] = { "shader\\vss0.c", "shader\\vss2.c" };
    const char* const s_aszTechnique[CObjRendererVS::TECHNIQUE_COUNT] = { "SKIN0", "SKIN2", "SKIN0" };
    const char* const s_aszLight[CObjRendererVS::LIGHT_COUNT] = { "DIRECT", "PLIGHT", "NOLIGHT" };
    const char* const s_aszTexCoord[CObjRendererVS::TEXCOORD_COUNT] =
        { "TEXTURE0", "SPEC", "MULTITEX", "TEXANI0", "TEXANI1", "TEXANI1R" };
    const char* const s_aszFog[CObjRendererVS::FOG_COUNT] =
        { "LINEAR", "LINEAR+HEIGHT", "EXP", "EXP+HEIGHT", "NO" };

    // The vertex declarations of the techniques.
    const D3DVERTEXELEMENT9 s_aStaticDecl[] =
    {
        { 0,  0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL,   0 },
        { 0, 24, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        D3DDECL_END()
    };
    const D3DVERTEXELEMENT9 s_aSkinnedDecl[] =
    {
        { 0,  0, D3DDECLTYPE_FLOAT3,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION,     0 },
        { 0, 12, D3DDECLTYPE_FLOAT1,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDWEIGHT,  0 },
        { 0, 16, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
        { 0, 20, D3DDECLTYPE_FLOAT3,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL,       0 },
        { 0, 32, D3DDECLTYPE_FLOAT2,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD,     0 },
        D3DDECL_END()
    };
    const D3DVERTEXELEMENT9 s_aLightmapDecl[] =
    {
        { 0,  0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL,   0 },
        { 0, 24, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        D3DDECL_END()
    };
    const D3DVERTEXELEMENT9* const s_apTechniqueDecl[CObjRendererVS::TECHNIQUE_COUNT] =
        { s_aStaticDecl, s_aSkinnedDecl, s_aLightmapDecl };

    void SetShaderConstant(UINT nRegister, const float* pfData, UINT nCount)
    {
        g_RStateMgr.m_pDevice->SetVertexShaderConstantF(nRegister, pfData, nCount);
    }

    // 0x410C30 (Vector3::TransformCoord): the point times the matrix, no perspective divide.
    D3DXVECTOR4 TransformPoint(const D3DXVECTOR3& v, const D3DXMATRIX& m)
    {
        return D3DXVECTOR4(v.x * m._11 + v.y * m._21 + v.z * m._31 + m._41,
                           v.x * m._12 + v.y * m._22 + v.z * m._32 + m._42,
                           v.x * m._13 + v.y * m._23 + v.z * m._33 + m._43,
                           0.0f);   // quirk: the original uploads an unset stack word as w
    }

    // Append "#define ..." built from a format to the defines of a permutation.
    void AppendDefine(LString& strDefines, const char* pszFormat, const char* pszFirst, const char* pszSecond)
    {
        char szLine[512];
        StringCchPrintfA(szLine, sizeof(szLine), pszFormat, pszFirst, pszSecond);
        strDefines.append(szLine, strlen(szLine));
    }

    // The geometries of a model (CCompoundObj slot 68, &m_geometry).
    typedef LMap<DWORD, CRTGeometry*>::Type GeometryMap;
    GeometryMap& GetGeometries(CCompoundObj* pModel)
    {
        return *static_cast<GeometryMap*>(pModel->GetGeometryStorage());
    }

    // A CRTBranch's sockets are its SRTSocket prefix views of the runtime sockets.
    CRTSocket* AsSocket(SRTSocket* pSocket)
    {
        return reinterpret_cast<CRTSocket*>(pSocket);
    }
}

// ---- construction --------------------------------------------------------------------------------

// 0xBF7640
CObjRendererVS::CObjRendererVS()
{
    m_pEnvironmentMatrix = NULL;
    m_pLastBoneSet = NULL;
    m_dwFogOverrideFlags = 0;
    m_n10 = 0;
    m_nCurrentShaderKey = NO_SHADER;
}

// 0xBF7710 (scalar deleting destructor 0xBF77F0): the shader map is destroyed afterwards.
CObjRendererVS::~CObjRendererVS()
{
    CObjRendererVS::Release();
}

// slot 1 (0xBF77D0)
BOOL CObjRendererVS::Create()
{
    if (!CObjRenderer::Create())
        return FALSE;
    CreateVertexShaders();
    return TRUE;
}

// slot 2 (0xBF6560)
void CObjRendererVS::Release()
{
    CObjRenderer::Release();
    if (m_pObjectWorldMatrix)
    {
        g_matrixPool64_1112F10.Free(m_pObjectWorldMatrix);   // 0xBC0970
        m_pObjectWorldMatrix = NULL;
    }
    for (VertexShaderMap::iterator it = m_mapVertexShaders.begin(); it != m_mapVertexShaders.end(); ++it)
    {
        CVertexShader* pShader = it->second;
        pShader->Release();
        delete pShader;
    }
    m_mapVertexShaders.clear();
    if (m_pEnvironmentMatrix)
    {
        g_matrixPool64_1112F10.Free(m_pEnvironmentMatrix);
        m_pEnvironmentMatrix = NULL;
    }
    if (m_pMatrixE4)
    {
        g_matrixPool64_1112F10.Free(m_pMatrixE4);
        m_pMatrixE4 = NULL;
    }
}

// 0xBF67C0
void CObjRendererVS::CreateVertexShaders()
{
    if (!g_GlobalObj.GetFileManager(0))
        return;
    // (a log stub, nullsub_1, takes "Create Shader Start" here and "Create Shader End" at the end)

    CShaderBlockManager blockManager;
    LString astrShaderFile[2];
    for (int i = 0; i < 2; ++i)
    {
        astrShaderFile[i] = s_aszShaderFile[i];
        CShaderBlockManager_GetOrLoadShaderBlock(&blockManager, g_GlobalObj.GetFileManager(0), &astrShaderFile[i]);
    }

    const BOOL bSoftware = g_GlobalObj.IsSoftwareSkinning();
    LString strSource;
    LString strDefines;
    for (int nTechnique = 0; nTechnique < TECHNIQUE_COUNT; ++nTechnique)
    {
        const int nTexCoordCount = (nTechnique == TECHNIQUE_LIGHTMAP) ? 1 : TEXCOORD_COUNT;
        const char* pszTechnique = s_aszTechnique[nTechnique];
        for (int nLight = 0; nLight < LIGHT_COUNT; ++nLight)
        {
            for (int nTexCoord = 0; nTexCoord < nTexCoordCount; ++nTexCoord)
            {
                for (int nFog = 0; nFog < FOG_COUNT; ++nFog)
                {
                    strSource.clear();
                    strDefines = g_GlobalObj.IsSoftwareSkinning() ? "#define VS_VER_2_SW\r\n" : "#define VS_VER_1_1\r\n";
                    strDefines.append("#define VS_CONSTANT\r\n");
                    AppendDefine(strDefines, "#define VS_DCL_%s\r\n", pszTechnique, NULL);
                    if (nTechnique == TECHNIQUE_SKINNED && bSoftware)
                        AppendDefine(strDefines, "#define VS_POS_NORMAL_%s_V2.0\r\n", s_aszTechnique[TECHNIQUE_SKINNED], NULL);
                    else
                        AppendDefine(strDefines, "#define VS_POS_NORMAL_%s\r\n", pszTechnique, NULL);
                    AppendDefine(strDefines, "#define VS_LIGHT_%s_%s\r\n", pszTechnique, s_aszLight[nLight]);
                    if (nTechnique == TECHNIQUE_LIGHTMAP)
                        AppendDefine(strDefines, "#define VS_UV_%s_LIGHTMAP\r\n", s_aszTechnique[TECHNIQUE_LIGHTMAP], NULL);
                    else
                        AppendDefine(strDefines, "#define VS_UV_%s_%s\r\n", pszTechnique, s_aszTexCoord[nTexCoord]);
                    AppendDefine(strDefines, "#define VS_FOG_%s_%s\r\n", pszTechnique, s_aszFog[nFog]);

                    if (!CShaderBlockManager_ResolveDefines(&blockManager, &strDefines, &strSource))
                    {
                        // quirk: the original skips the dialog while a reused stack word (the previous
                        // permutation's key) equals 1.
                        char szTechnique[512];
                        StringCchPrintfA(szTechnique, sizeof(szTechnique), "Techniq : %d, %d, %d, %d",
                                         nTechnique, nLight, nTexCoord, nFog);
                        if (!BSAssertDialog(1149, s_szObjRendererVSFile, "Shader Error.\r\n%s", szTechnique))
                            __debugbreak();
                    }

                    CVertexShader* pShader = new CVertexShader;
                    pShader->Create(strSource, s_apTechniqueDecl[nTechnique]);
                    const int nKey = 1000 * nTechnique + 100 * nLight + 10 * nTexCoord + nFog;
                    if (m_mapVertexShaders.find(nKey) != m_mapVertexShaders.end()
                        && !BSAssertDialog(1157, s_szObjRendererVSFile, "m_VShaders.find(dwShaderID) == m_VShaders.end()"))
                        __debugbreak();
                    m_mapVertexShaders.insert(VertexShaderMap::value_type(nKey, pShader));
                }
            }
        }
    }

    if (!m_pEnvironmentMatrix)
    {
        m_pEnvironmentMatrix = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());
        *m_pEnvironmentMatrix = D3DXMATRIX(0.8f, 0.0f, 0.0f, 0.0f,
                                           0.0f, 0.8f, 0.0f, 0.0f,
                                           0.0f, 0.0f, 1.0f, 0.0f,
                                           0.0f, 0.0f, 0.0f, 1.0f);
    }
    if (!m_pMatrixE4)
        m_pMatrixE4 = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());
    ResetShaderConstants();
}

// ---- shaders and constants -----------------------------------------------------------------------

// 0xBF05E0
void CObjRendererVS::SelectVertexShader(int nTechnique, int nLight, int nTexCoord)
{
    int nFog = FOG_NONE;
    if (nLight != LIGHT_NONE)
        nFog = (GetRenderOption() ? FOG_EXP : FOG_LINEAR) + (GetRenderMode() ? 1 : 0);
    if (m_bPointLightDisabled && nLight == LIGHT_POINT)
        nLight = LIGHT_DIRECTIONAL;

    const int nKey = nFog + 10 * (nTexCoord + 10 * (nLight + 10 * nTechnique));
    if (m_nCurrentShaderKey == nKey)
        return;
    VertexShaderMap::iterator it = m_mapVertexShaders.find(nKey);
    if (it == m_mapVertexShaders.end()
        && !BSAssertDialog(705, s_szObjRendererVSFile, "Vertex Shader Not Find. - 0x%08x", nKey))
        __debugbreak();
    // quirk: a missing permutation dereferences end().
    it->second->Bind();
    m_nCurrentShaderKey = nKey;
}

// 0xBF0310
void CObjRendererVS::UploadBoneMatrices(const LVector<SRTSocket*>::Type* pBones, const LVector<WORD>::Type* pBoneIndices)
{
    if (pBoneIndices == m_pLastBoneSet)
        return;
    m_pLastBoneSet = pBoneIndices;

    UINT nRegister = VSC_BONE_MATRICES;
    for (LVector<WORD>::Type::const_iterator it = pBoneIndices->begin(); it != pBoneIndices->end(); ++it, nRegister += 3)
    {
        const CRTSocket* pBone = AsSocket((*pBones)[*it]);
        // A bone with its own world matrix (flag 2) uses it, the others the third matrix of the pose.
        const D3DXMATRIX* pMatrix = (pBone->m_flags & 2) ? pBone->m_pWorldMatrix : &pBone->m_pPose[2];
        D3DXMATRIX transposed;
        D3DXMatrixTranspose(&transposed, pMatrix);
        SetShaderConstant(nRegister, transposed, 3);
    }
}

// slot 36 (0xBEEAA0)
void CObjRendererVS::ResetShaderConstants()
{
    D3DXMATRIX* pScratch = static_cast<D3DXMATRIX*>(g_GlobalObj.m_pBlock192);
    D3DXMatrixIdentity(pScratch);
    SetShaderConstant(VSC_SCRATCH_MATRIX, *pScratch, 3);
    const D3DXVECTOR4 vAttenuation(0.0f, 0.0f, 0.001f, 0.0f);
    SetShaderConstant(VSC_POINT_LIGHT_ATTENUATION, vAttenuation, 1);
    SetFog(0.0f, 50.0f, 0.001f);
    SetHeightFog(0.0f, 999999.0f, 1.0f, 0.0f);
}

// slot 14 (0xBEEB80)
void CObjRendererVS::SetFog(float fStart, float fEnd, float fDensity)
{
    const float fRangeScale = (fStart >= fEnd) ? 0.1f : 1.0f / (fEnd - fStart);
    const D3DXVECTOR4 vFog(fStart, fEnd, fRangeScale, fDensity);
    SetShaderConstant(VSC_FOG, vFog, 1);
}

// slot 15 (0xBEEC30)
void CObjRendererVS::SetHeightFog(float fBottom, float fTop, float fScale, float fStrength)
{
    if (fStrength > 0.0f)
    {
        m_nRenderMode = 1;
        if (fScale == 0.0f)
            fScale = 1.0f;
        const D3DXVECTOR4 vHeightFog(fBottom, fTop, 1.0f / fScale, fStrength);
        SetShaderConstant(VSC_HEIGHT_FOG, vHeightFog, 1);
    }
    else
    {
        m_nRenderMode = 0;
    }
}

// ---- lights --------------------------------------------------------------------------------------

// slot 17 (0xBEE030): a point or a directional light; other types are ignored.
void CObjRendererVS::SetLight(const D3DLIGHT9* pLight)
{
    if (pLight->Type == D3DLIGHT_POINT)
        SetPointLight(pLight);
    else if (pLight->Type == D3DLIGHT_DIRECTIONAL)
        SetDirectionalLight(pLight);
}

// slot 25 (0xBEECC0): light 0 on, light 1 (the point light) off.
void CObjRendererVS::SetDirectionalLight(const D3DLIGHT9* pLight)
{
    if (!pLight && !BSAssertDialog(144, s_szObjRendererVSFile, "pLight"))
        __debugbreak();
    g_RStateMgr.m_pDevice->SetLight(0, pLight);
    g_RStateMgr.LightEnable(0, TRUE);
    g_RStateMgr.LightEnable(1, FALSE);
    m_bPointLight = FALSE;
    g_RStateMgr.m_light0Diffuse = pLight->Diffuse;
    g_RStateMgr.m_light0Ambient = pLight->Ambient;
    m_vNegatedLightDirection = -D3DXVECTOR3(pLight->Direction.x, pLight->Direction.y, pLight->Direction.z);
}

// slot 26 (0xBEEDE0): light 1; NULL turns it off.
void CObjRendererVS::SetPointLight(const D3DLIGHT9* pLight)
{
    if (!pLight)
    {
        g_RStateMgr.LightEnable(1, FALSE);
        m_bPointLight = FALSE;
        return;
    }
    g_RStateMgr.LightEnable(1, TRUE);
    g_RStateMgr.m_pDevice->SetLight(1, pLight);
    m_bPointLight = TRUE;
    m_vPointLightPosition = D3DXVECTOR3(pLight->Position.x, pLight->Position.y, pLight->Position.z);
    const D3DXVECTOR4 vAttenuation(pLight->Attenuation0, pLight->Attenuation1, pLight->Attenuation2, 0.0f);
    const D3DXVECTOR4 vColor(pLight->Ambient.r / POINT_LIGHT_COLOR_SCALE, pLight->Ambient.g / POINT_LIGHT_COLOR_SCALE,
                             pLight->Ambient.b / POINT_LIGHT_COLOR_SCALE, pLight->Ambient.a / POINT_LIGHT_COLOR_SCALE);
    SetShaderConstant(VSC_POINT_LIGHT_ATTENUATION, vAttenuation, 1);
    SetShaderConstant(VSC_POINT_LIGHT_COLOR, vColor, 1);
    g_RStateMgr.m_light1Diffuse = pLight->Diffuse;
}

// ---- render states -------------------------------------------------------------------------------

// 0xBEEF60
void CObjRendererVS::SetSoftwareVertexProcessing(BOOL bSoftware)
{
    DWORD& dwCached = g_RStateMgr.m_adwRenderState[CRStateMgr::kSoftwareVertexProcessingState];
    if (bSoftware && g_GlobalObj.IsSoftwareSkinning())
    {
        if (dwCached != TRUE)
        {
            dwCached = TRUE;
            g_RStateMgr.m_pDevice->SetSoftwareVertexProcessing(TRUE);
        }
    }
    else if (dwCached)
    {
        dwCached = FALSE;
        g_RStateMgr.m_pDevice->SetSoftwareVertexProcessing(FALSE);
    }
}

// slot 20 (0xBEEFD0)
void CObjRendererVS::ClearTexture()
{
    g_RStateMgr.SetTexture(0, NULL);
}

// slot 33 (0xBF3660): the overlay texture on stage 1 over the model's texture, blended with the
// texture factor, no lighting / fog / depth, two-sided.
void CObjRendererVS::BeginOverlayPass(IDirect3DBaseTexture9* pTexture)
{
    g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
    g_RStateMgr.SetFVF(D3DFVF_XYZ | D3DFVF_TEX2);
    g_RStateMgr.SetTexture(1, pTexture);
}

// slot 34 (0xBF38E0): the object pass states back.
void CObjRendererVS::EndOverlayPass()
{
    g_RStateMgr.SetFVF(OBJECT_VB_FVF);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTexture(1, NULL);
}

// slot 35 (0xBEE080)
void CObjRendererVS::RenderObjectEffects(ICompoundObj* pModel)
{
    CCompoundObj_RenderProjectedOverlays(static_cast<CCompoundObj*>(pModel));
}

// ---- the per-object passes -----------------------------------------------------------------------

// The point light and the light direction in object space (the scratch block holds the inverse world).
void CObjRendererVS::SetObjectLightConstants(const D3DXMATRIX* pWorld)
{
    D3DXMATRIX* pInverse = static_cast<D3DXMATRIX*>(g_GlobalObj.m_pBlock192);
    D3DXMatrixInverse(pInverse, NULL, pWorld);
    if (m_bPointLight == TRUE)
    {
        const D3DXVECTOR4 vPosition = TransformPoint(m_vPointLightPosition, *pInverse);
        SetShaderConstant(VSC_POINT_LIGHT_POSITION, vPosition, 1);
    }
    pInverse->_41 = 0.0f;
    pInverse->_42 = 0.0f;
    pInverse->_43 = 0.0f;
    const D3DXVECTOR4 vDirection = TransformPoint(m_vNegatedLightDirection, *pInverse);
    SetShaderConstant(VSC_LIGHT_DIRECTION, vDirection, 1);
}

// The world translation, transpose(world * view) and transpose(world * view * projection).
void CObjRendererVS::SetObjectTransformConstants(const D3DXMATRIX* pWorld)
{
    SetShaderConstant(VSC_WORLD_POSITION, &pWorld->_41, 1);
    D3DXMATRIX product;
    D3DXMATRIX transposed;
    D3DXMatrixMultiply(&product, pWorld, g_GlobalObj.m_pView);
    SetShaderConstant(VSC_WORLD_VIEW, *D3DXMatrixTranspose(&transposed, &product), 4);
    D3DXMatrixMultiply(&product, pWorld, g_GlobalObj.m_pViewProjection);
    SetShaderConstant(VSC_WORLD_VIEW_PROJECTION, *D3DXMatrixTranspose(&transposed, &product), 4);
}

void CObjRendererVS::EndObjectPass()
{
    m_nCurrentShaderKey = NO_SHADER;
    g_RStateMgr.SetVertexShader(NULL);
    SetSoftwareVertexProcessing(FALSE);
}

IIndexBuffer<unsigned short>* CObjRendererVS::SelectIndexBuffer(CRTGeometry* pGeometry)
{
    int nVariant = pGeometry->GetIndexBufferVariant();   // 0xC337C0
    SCRTGeometryResourceElem* pResource = pGeometry->m_resource;
    if (!pResource->apIndexBuffer[nVariant])
        nVariant = 0;
    return pResource->apIndexBuffer[nVariant];
}

// slot 23 (0xBF5370): the model alone, two-sided, white, through the skinned and lightmap passes.
void CObjRendererVS::RenderObject(ICompoundObj* pModel)
{
    m_pItemWorldMatrix = NULL;
    m_bPointLightDisabled = FALSE;
    if (!pModel->GetBehaviorByte())
        return;
    SetSoftwareVertexProcessing(TRUE);
    m_pCurrentObject = pModel;
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    const D3DXMATRIX* pWorld = static_cast<const D3DXMATRIX*>(pModel->GetTransform());
    g_RStateMgr.m_pTransformCache->matWorld = *pWorld;
    g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, pWorld);
    const D3DXVECTOR4 vWhite(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderConstant(VSC_MATERIAL_COLOR, vWhite, 1);
    SetShaderConstant(VSC_MATERIAL_COLOR2, vWhite, 1);
    SetObjectLightConstants(pWorld);
    SetObjectTransformConstants(pWorld);

    m_nCurrentShaderKey = NO_SHADER;
    GeometryMap& geometries = GetGeometries(static_cast<CCompoundObj*>(pModel));
    for (GeometryMap::iterator it = geometries.begin(); it != geometries.end(); ++it)
    {
        m_dwGeometryKey = it->first;
        m_pCurrentGeometry = it->second;
        m_pCurrentGeometryResource = m_pCurrentGeometry->m_resource;
        if (m_pCurrentGeometry->m_hasGeometryData)
            RenderDynamicMeshPass(TRUE);
        // The index buffer is set without BindIndexBuffer's check.
        m_pBoundIndexBuffer = SelectIndexBuffer(m_pCurrentGeometry);
        if (m_pBoundIndexBuffer)
            g_RStateMgr.m_pDevice->SetIndices(m_pBoundIndexBuffer->m_pIB);
        if (m_pCurrentGeometry->m_resource->dwRenderPasses & SCRTGeometryResourceElem::PASS_SKINNED)
            RenderSkinnedPass(pWorld, TRUE);
        if (m_pCurrentGeometry->m_resource->dwRenderPasses & SCRTGeometryResourceElem::PASS_LIGHTMAP)
            RenderLightmapPass(pWorld, TRUE);
    }
    EndObjectPass();
}

// slot 21 (0xBF4FB0): as RenderObject, at the origin (the world translation dropped; the shadow map).
void CObjRendererVS::RenderObjectWithoutTranslation(ICompoundObj* pModel)
{
    if (!pModel->GetBehaviorByte())
        return;
    m_pCurrentObject = pModel;
    m_pModDriver = static_cast<CCompoundObj*>(pModel)->GetModDriver();
    m_pItemWorldMatrix = NULL;
    m_bPointLightDisabled = FALSE;
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    SetSoftwareVertexProcessing(TRUE);
    D3DXMATRIX* pWorld = m_pObjectWorldMatrix;
    *pWorld = *static_cast<const D3DXMATRIX*>(pModel->GetTransform());
    pWorld->_41 = 0.0f;
    pWorld->_42 = 0.0f;
    pWorld->_43 = 0.0f;
    g_RStateMgr.m_pTransformCache->matWorld = *pWorld;
    g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, pWorld);
    const D3DXVECTOR4 vWhite(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderConstant(VSC_MATERIAL_COLOR, vWhite, 1);
    SetShaderConstant(VSC_MATERIAL_COLOR2, vWhite, 1);
    SetObjectLightConstants(pWorld);
    SetObjectTransformConstants(pWorld);

    m_nCurrentShaderKey = NO_SHADER;
    GeometryMap& geometries = GetGeometries(static_cast<CCompoundObj*>(pModel));
    for (GeometryMap::iterator it = geometries.begin(); it != geometries.end(); ++it)
    {
        m_dwGeometryKey = it->first;
        m_pCurrentGeometry = it->second;
        m_pCurrentGeometryResource = m_pCurrentGeometry->m_resource;
        if (m_pCurrentGeometry->m_hasGeometryData)
            RenderDynamicMeshPass(TRUE);
        BindIndexBuffer(SelectIndexBuffer(m_pCurrentGeometry));
        if (m_pCurrentGeometry->m_resource->dwRenderPasses & SCRTGeometryResourceElem::PASS_SKINNED)
            RenderSkinnedPass(m_pObjectWorldMatrix, TRUE);
        if (m_pCurrentGeometry->m_resource->dwRenderPasses & SCRTGeometryResourceElem::PASS_LIGHTMAP)
            RenderLightmapPass(m_pObjectWorldMatrix, TRUE);
    }
    EndObjectPass();
}

// slot 22 (0xBF4B00): the model scaled by fScale (its skeleton's sockets, or its transform without
// one), drawn in depth-pass geometry blended with dwBlendColor; the scale is restored afterwards.
void CObjRendererVS::RenderScaledObject(ICompoundObj* pModel, float fScale, D3DCOLOR dwBlendColor)
{
    if (!pModel || !pModel->GetBehaviorByte())
        return;
    m_pCurrentObject = pModel;
    CCompoundObj* pObject = static_cast<CCompoundObj*>(pModel);
    CRTSkeleton* pSkeleton = pObject->m_pSkeleton;
    CAniMixer* pMixer = pObject->m_pMixer;
    const BOOL bSkeleton = pSkeleton && pMixer;

    float afSavedScale[MAX_SCALED_SOCKETS];
    D3DXMATRIX* pTransform = NULL;
    if (bSkeleton)
    {
        int nSocket = 0;
        for (CRTSkeleton::BranchMap::iterator itBranch = pSkeleton->m_branches.begin();
             itBranch != pSkeleton->m_branches.end(); ++itBranch)
        {
            LVector<SRTSocket*>::Type& sockets = itBranch->second->m_sockets;
            for (LVector<SRTSocket*>::Type::iterator it = sockets.begin(); it != sockets.end(); ++it, ++nSocket)
            {
                CRTSocket* pSocket = AsSocket(*it);
                afSavedScale[nSocket] = pSocket->m_scale;   // BUG(CL-1080): no bound on the socket count
                CRTSocket_SetScale(pSocket, pSocket->m_scale * fScale);
            }
        }
        Mixer_UpdateTransform(pMixer, 0, 0);
        if (g_GlobalObj.IsDynamicBatchEnabled())
        {
            CCompoundObj* pCurrent = static_cast<CCompoundObj*>(m_pCurrentObject);
            UpdateCompoundPhysiqueState_C526E0(pCurrent, pCurrent->m_lodIndex < g_GlobalObj.GetBlendLodThreshold());
        }
    }
    else
    {
        pTransform = static_cast<D3DXMATRIX*>(pModel->GetTransform());
        afSavedScale[0] = pTransform->_11;
        afSavedScale[1] = pTransform->_22;
        afSavedScale[2] = pTransform->_33;
        pTransform->_11 *= fScale;
        pTransform->_22 *= fScale;
        pTransform->_33 *= fScale;
    }

    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwBlendColor);
    RenderObjectDepthPass();
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);

    if (bSkeleton)
    {
        int nSocket = 0;
        for (CRTSkeleton::BranchMap::iterator itBranch = pSkeleton->m_branches.begin();
             itBranch != pSkeleton->m_branches.end(); ++itBranch)
        {
            LVector<SRTSocket*>::Type& sockets = itBranch->second->m_sockets;
            for (LVector<SRTSocket*>::Type::iterator it = sockets.begin(); it != sockets.end(); ++it, ++nSocket)
                CRTSocket_SetScale(AsSocket(*it), afSavedScale[nSocket]);
        }
        Mixer_UpdateTransform(pMixer, 0, 0);
        if (g_GlobalObj.IsDynamicBatchEnabled())
        {
            CCompoundObj* pCurrent = static_cast<CCompoundObj*>(m_pCurrentObject);
            UpdateCompoundPhysiqueState_C526E0(pCurrent, pCurrent->m_lodIndex < g_GlobalObj.GetBlendLodThreshold());
        }
    }
    else
    {
        pTransform = static_cast<D3DXMATRIX*>(m_pCurrentObject->GetTransform());
        pTransform->_11 = afSavedScale[0];
        pTransform->_22 = afSavedScale[1];
        pTransform->_33 = afSavedScale[2];
    }
}

// slot 24 (0xBF1D90): the model in its colour times the light 0 ambient, the static meshes only (the
// world's detail objects).
void CObjRendererVS::RenderUnlitObject(ICompoundObj* pModel)
{
    CCompoundObj* pObject = static_cast<CCompoundObj*>(pModel);
    m_pCurrentObject = pModel;
    m_pItemWorldMatrix = NULL;
    m_bPointLightDisabled = FALSE;
    m_pModDriver = pObject->GetModDriver();
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    SetSoftwareVertexProcessing(TRUE);
    const SCompoundVec4& color = pObject->m_material.rgba[1];
    const D3DXVECTOR4 vColor(color.x * g_RStateMgr.m_light0Ambient.r, color.y * g_RStateMgr.m_light0Ambient.g,
                             color.z * g_RStateMgr.m_light0Ambient.b, 1.0f);
    const D3DXMATRIX* pWorld = static_cast<const D3DXMATRIX*>(pModel->GetTransform());
    SetObjectLightConstants(pWorld);
    SetShaderConstant(VSC_MATERIAL_COLOR, vColor, 1);
    SetObjectTransformConstants(pWorld);

    m_nCurrentShaderKey = NO_SHADER;
    GeometryMap& geometries = GetGeometries(pObject);
    for (GeometryMap::iterator it = geometries.begin(); it != geometries.end(); ++it)
    {
        m_dwGeometryKey = it->first;
        m_pCurrentGeometry = it->second;
        m_pCurrentGeometryResource = m_pCurrentGeometry->m_resource;
        m_dwModifierFlags = 4096;
        BindIndexBuffer(SelectIndexBuffer(m_pCurrentGeometry));
        if (m_pCurrentGeometry->m_resource->dwRenderPasses & SCRTGeometryResourceElem::PASS_SKINNED)
            RenderStaticMeshes();
    }
    EndObjectPass();
}

// slot 37 (0xBEE060)
void CObjRendererVS::RenderQueuedObjects()
{
    RenderObjects(m_nQueuedCount, &m_queue);
}

// slot 38 (0xBF5830): the first nCount items of a queue: per model its light, colour and transform
// constants, then every geometry through RenderMesh / RenderMeshTwoSided with the model's modifiers, then
// its trail overlays.
void CObjRendererVS::RenderObjects(int nCount, const LVector<SRenderItem>::Type* pItems)
{
    if (!nCount)
        return;
    g_RStateMgr.GetRenderState(D3DRS_FOGENABLE, &m_dwSavedFogEnable);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    m_dwFogOverrideFlags = 0;
    for (unsigned int nItem = 0; nItem < (unsigned int)nCount; ++nItem)
    {
        const SRenderItem& item = (*pItems)[nItem];
        m_pCurrentObject = item.pModel;
        if (!m_pCurrentObject)
            continue;
        m_pItemWorldMatrix = item.pWorldMatrix;
        CCompoundObj* pObject = static_cast<CCompoundObj*>(m_pCurrentObject);
        if (pObject->m_emptyType)
        {
            // A fog-override model only sets the fog of the models after it.
            CCompoundObj_ApplyFogState(pObject, &m_dwFogOverrideFlags);
            continue;
        }

        m_bPointLightDisabled = pObject->m_movementEnabled;
        m_pModDriver = pObject->GetModDriver();
        const int nCallbackFlags = pObject->InvokeAttachedCallback(5);
        if (pObject->GetBehaviorByte() && pObject->m_packedColor)
        {
            const D3DXMATRIX* pWorld = m_pItemWorldMatrix ? m_pItemWorldMatrix
                                                          : static_cast<const D3DXMATRIX*>(pObject->GetTransform());
            if (pObject->m_flags & 4)
                g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
            else if (!(nCallbackFlags & 1) && pObject->m_auxiliaryValue)
                SetLight(reinterpret_cast<const D3DLIGHT9*>(pObject->m_auxiliaryValue));   // the model's own light
            if (m_pModDriver)
                ResetRenderPassCounter();

            const SCompoundVec4& color = pObject->m_material.rgba[1];
            D3DXVECTOR4 vColor(color.x, color.y, color.z, 1.0f);
            if (!(m_dwFogOverrideFlags & 1))
            {
                vColor.x *= g_RStateMgr.m_light0Ambient.r;
                vColor.y *= g_RStateMgr.m_light0Ambient.g;
                vColor.z *= g_RStateMgr.m_light0Ambient.b;
            }
            SetObjectLightConstants(pWorld);

            D3DXMATRIX worldView;
            D3DXMATRIX worldViewProjectionT;
            D3DXMATRIX transposed;
            D3DXMatrixMultiply(&worldView, pWorld, g_GlobalObj.m_pView);
            D3DXMatrixMultiplyTranspose(&worldViewProjectionT, pWorld, g_GlobalObj.m_pViewProjection);
            // The environment texture coordinates: transpose(world * view * scale), no translation.
            D3DXMatrixMultiplyTranspose(m_pMatrixE4, &worldView, m_pEnvironmentMatrix);
            m_pMatrixE4->_14 = 0.0f;
            m_pMatrixE4->_24 = 0.0f;
            m_pMatrixE4->_34 = 0.0f;
            SetShaderConstant(VSC_MATERIAL_COLOR, vColor, 1);
            SetShaderConstant(VSC_WORLD_POSITION, &pWorld->_41, 1);
            SetShaderConstant(VSC_WORLD_VIEW_PROJECTION, worldViewProjectionT, 4);
            SetShaderConstant(VSC_WORLD_VIEW, *D3DXMatrixTranspose(&transposed, &worldView), 4);
            SetShaderConstant(VSC_ENVIRONMENT_MATRIX, *m_pMatrixE4, 4);
            g_RStateMgr.m_pTransformCache->matWorld = *pWorld;
            g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, pWorld);
            SetSoftwareVertexProcessing(TRUE);

            m_nCurrentShaderKey = NO_SHADER;
            GeometryMap& geometries = GetGeometries(pObject);
            for (GeometryMap::iterator it = geometries.begin(); it != geometries.end(); ++it)
            {
                m_dwGeometryKey = it->first;
                m_pCurrentGeometry = it->second;
                m_pCurrentGeometryResource = m_pCurrentGeometry->m_resource;
                if (!m_pCurrentGeometry->m_field98)
                    continue;
                m_dwModifierFlags = 4096;
                if (m_pModDriver)
                    CRTModDriver_SetModifierRange(m_pModDriver, m_dwGeometryKey, &pObject->m_material, &m_dwModifierFlags);
                BindIndexBuffer(SelectIndexBuffer(m_pCurrentGeometry));
                if (m_pCurrentGeometryResource->dwFlags & SCRTGeometryResourceElem::FLAG_TWO_SIDED)
                    RenderMeshTwoSided();
                else
                    RenderMesh();
                if (m_pModDriver)
                    CRTModDriver_SetModifierValue(m_pModDriver, m_dwGeometryKey, &m_dwModifierFlags);
            }
            BindIndexBuffer(NULL);
            EndObjectPass();

            if (m_pModDriver)
                CRTModDriver_ResetModifiers(m_pModDriver);
            pObject->ProcessAttachedCallbacks();
            pObject->ResetActivePaletteModifiers();
            g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, m_dwSavedFogEnable);
            if (pObject->HasAnyTrailSource())
            {
                const D3DXMATRIX* pTransform = static_cast<const D3DXMATRIX*>(pObject->GetTransform());
                g_RStateMgr.m_pTransformCache->matWorld = *pTransform;
                g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, pTransform);
                CCompoundObj_RenderOverlays(pObject);
            }
            if (pObject->m_flags & 2)
                g_RStateMgr.SetRenderState(D3DRS_NORMALIZENORMALS, FALSE);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
            if (pObject->m_flags & 4)
                g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
        }
        pObject->InvokeAttachedCallback(6);
    }
}
