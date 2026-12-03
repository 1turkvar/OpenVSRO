#include "CDxSound.h"
#include <objbase.h>   // CoInitialize / CoUninitialize

// Assert / log / stub helpers (static-linked in the exe).
extern char BSAssertDialog(int nLine, const char* pszFile, const char* pszExpr, ...);  // 0x49E490
extern void SoundDebugPrint(const char* pszMsg);                                       // 0x49D620 nullsub_1 (no-op)
extern void sub_BF7D60(int hr);                                                        // 0xBF7D60 free: log a DirectSound error

static const char s_szDxSoundFile[] = "DxSound.cpp";

// 0xBF7AC0: the IDxSound base and the embedded listener/pose construct first; then the pose basis is
// seeded and the device pointer cleared. m_pose.vPos, m_fDistanceMin/Max and m_reserved are left
// uninitialised exactly as the original (operator new does not zero).
CDxSound::CDxSound()
{
    // Pose initializer (inlined 0xBF7A40).
    m_pose.vFront.x = 0.0f; m_pose.vFront.y = 0.0f; m_pose.vFront.z = 1.0f;
    m_pose.vUp.x    = 0.0f; m_pose.vUp.y    = 1.0f; m_pose.vUp.z    = 0.0f;
    m_pose.vRight.x = -1.0f; m_pose.vRight.y = 0.0f; m_pose.vRight.z = 0.0f;
    m_pDirectSound = NULL;
}

// 0xBF7C20.
CDxSound::~CDxSound()
{
    Release();
    CoUninitialize();   // quirk: unconditional, but CoInitialize only runs inside Create (unbalanced)
    // m_listener destroys itself (member); the base dtor restores the IDxSound vftable afterwards.
}

// 0xBF7840 (slot 2).
void CDxSound::Release()
{
    m_listener.Release();
    if (m_pDirectSound)
    {
        m_pDirectSound->Release();
        m_pDirectSound = NULL;
    }
}

// 0xBF81B0 (slot 1).
BOOL CDxSound::Create(HWND hWnd, DWORD dwCoopLevel, int nRateCode,
                      WORD wBitsPerSample, WORD wChannels, float fDistanceFactor)
{
    Release();
    CoInitialize(NULL);

    if (DirectSoundCreate8(NULL, &m_pDirectSound, NULL))
    {
        SoundDebugPrint("Couldn't create DirectSound8 Object!");
        return FALSE;
    }
    if (m_pDirectSound->SetCooperativeLevel(hWnd, dwCoopLevel))
    {
        Release();
        SoundDebugPrint("SetCooperativeLevel() Failed!");
        return FALSE;
    }
    if (dwCoopLevel != DSSCL_NORMAL)
        SetPrimaryBufferFormat(nRateCode, wBitsPerSample, wChannels);   // result ignored

    if (!m_listener.Create(this))
        return FALSE;   // quirk: DirectSound object left created (freed only by Release/dtor)

    HRESULT hr = DS_OK;
    if (m_listener.m_p3DListener)
        hr = m_listener.m_p3DListener->SetDistanceFactor(fDistanceFactor, DS3D_IMMEDIATE);
    return hr == DS_OK;
}

// 0xBF7FF0: create the primary buffer and set its PCM format (private).
BOOL CDxSound::SetPrimaryBufferFormat(int nRateCode, WORD wBitsPerSample, WORD wChannels)
{
    DSBUFFERDESC desc;
    ZeroMemory(&desc, sizeof(desc));
    desc.dwSize  = 36;   // DSBUFFERDESC1 (pre-DX8) layout
    desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRLVOLUME;   // 0x81

    IDirectSoundBuffer* pPrimary = NULL;
    if (m_pDirectSound->CreateSoundBuffer(&desc, &pPrimary, NULL))   // nonzero = fail
    {
        if (!BSAssertDialog(73, s_szDxSoundFile, "Failed to create DirectSound primary buffer"))
            __debugbreak();
        return FALSE;
    }

    DWORD dwRate = (nRateCode == 8)  ? 8000
                 : (nRateCode == 11) ? 11025
                 : (nRateCode == 44) ? 44100
                 :                     22050;

    WAVEFORMATEX wf;
    ZeroMemory(&wf, sizeof(wf));
    wf.wFormatTag      = WAVE_FORMAT_PCM;
    wf.nChannels       = wChannels;
    wf.nSamplesPerSec  = dwRate;
    wf.wBitsPerSample  = wBitsPerSample;
    wf.nBlockAlign     = (WORD)(wChannels * (wBitsPerSample >> 3));
    wf.nAvgBytesPerSec = dwRate * wf.nBlockAlign;
    wf.cbSize          = 0;

    HRESULT hr = pPrimary->SetFormat(&wf);
    if (hr < 0)
    {
        sub_BF7D60(hr);
        pPrimary->Release();
        return FALSE;
    }
    pPrimary->Release();
    return TRUE;
}

// 0xBF7890.
BOOL CDxSound::Get3DListenerInterface(IDirectSound3DListener8** ppListener)
{
    if (!ppListener)
        return FALSE;
    if (!m_pDirectSound)
        return FALSE;
    *ppListener = NULL;

    DSBUFFERDESC desc;
    ZeroMemory(&desc, sizeof(desc));
    desc.dwSize  = 36;
    // quirk: 0xC1 lacks DSBCAPS_CTRL3D, so the QueryInterface below normally fails and the 3D
    // listener stays NULL, yet the function still returns TRUE.
    desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN;   // 0xC1

    IDirectSoundBuffer* pPrimary = NULL;
    if (m_pDirectSound->CreateSoundBuffer(&desc, &pPrimary, NULL) < 0)
    {
        if (!BSAssertDialog(153, s_szDxSoundFile, "Get3DListenerInterface() -  Failed to create PrimaryBuffer"))
            __debugbreak();
        return FALSE;
    }
    pPrimary->QueryInterface(IID_IDirectSound3DListener8, (void**)ppListener);   // result ignored
    if (pPrimary)
        pPrimary->Release();
    return TRUE;
}

// 0xBF79F0 (slot 3).
void CDxSound::SetDistanceRange(float fMin, float fMax)
{
    m_fDistanceMin = fMin;
    m_fDistanceMax = fMax;
}

// 0xBF7B40 (slot 4).
void CDxSound::SetListenerTransform(const D3DXVECTOR3* pPos, D3DXVECTOR3* pFront, D3DXVECTOR3* pUp)
{
    m_listener.SetPosition(pPos, DS3D_DEFERRED);
    m_pose.vPos = *pPos;

    m_listener.SetOrientation(pFront, pUp, DS3D_DEFERRED);
    m_pose.vFront = *pFront;
    m_pose.vUp    = *pUp;

    // right = front x up
    m_pose.vRight.x = pFront->y * pUp->z - pFront->z * pUp->y;
    m_pose.vRight.y = pFront->z * pUp->x - pFront->x * pUp->z;
    m_pose.vRight.z = pFront->x * pUp->y - pFront->y * pUp->x;
    D3DXVec3Normalize(&m_pose.vRight, &m_pose.vRight);
    // quirk: the deferred settings are never committed here (no CommitDeferredSettings call).
}

// 0xBF7B30 (slot 5).
IDirectSound8* CDxSound::GetDirectSound()
{
    return m_pDirectSound;
}
