#include "CModernAudioStream.h"
#include "COggStreamDecoder.h"
#include "SOggStream.h"
#include <objbase.h>
#include <math.h>
#include <string.h>

// Minimal WASAPI COM interface definitions for VC++ 2005 compatibility.
#ifndef AUDCLNT_STREAMFLAGS_EVENTCALLBACK
#define AUDCLNT_STREAMFLAGS_EVENTCALLBACK        0x00040000
#endif
#ifndef AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
#define AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM       0x80000000
#endif
#ifndef AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY
#define AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY  0x08000000
#endif
#ifndef AUDCLNT_BUFFERFLAGS_SILENT
#define AUDCLNT_BUFFERFLAGS_SILENT               0x00000002
#endif

typedef LONGLONG REFERENCE_TIME;

enum EDataFlow { eRender = 0, eCapture = 1, eAll = 2 };
enum ERole { eConsole = 0, eMultimedia = 1, eCommunications = 2 };
enum AUDCLNT_SHAREMODE { AUDCLNT_SHAREMODE_SHARED = 0, AUDCLNT_SHAREMODE_EXCLUSIVE = 1 };

struct IMMDevice : public IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE Activate(REFIID iid, DWORD dwClsCtx, PROPVARIANT* pActivationParams, void** ppInterface) = 0;
    virtual HRESULT STDMETHODCALLTYPE OpenPropertyStore(DWORD stgmAccess, void** ppProperties) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetId(LPWSTR* ppstrId) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetState(DWORD* pdwState) = 0;
};

struct IMMDeviceEnumerator : public IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE EnumAudioEndpoints(EDataFlow dataFlow, DWORD dwStateMask, void** ppDevices) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDefaultAudioEndpoint(EDataFlow dataFlow, ERole role, IMMDevice** ppEndpoint) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDevice(LPCWSTR pwstrId, IMMDevice** ppDevice) = 0;
    virtual HRESULT STDMETHODCALLTYPE RegisterEndpointNotificationCallback(void* pClient) = 0;
    virtual HRESULT STDMETHODCALLTYPE UnregisterEndpointNotificationCallback(void* pClient) = 0;
};

struct IAudioClient : public IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE Initialize(AUDCLNT_SHAREMODE ShareMode, DWORD StreamFlags, REFERENCE_TIME hnsBufferDuration, REFERENCE_TIME hnsPeriodicity, const WAVEFORMATEX* pFormat, LPCGUID AudioSessionGuid) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetBufferSize(UINT32* pNumBufferFrames) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStreamLatency(REFERENCE_TIME* phnsLatency) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCurrentPadding(UINT32* pNumPaddingFrames) = 0;
    virtual HRESULT STDMETHODCALLTYPE IsFormatSupported(AUDCLNT_SHAREMODE ShareMode, const WAVEFORMATEX* pFormat, WAVEFORMATEX** ppClosestMatch) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat(WAVEFORMATEX** ppDeviceFormat) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDevicePeriod(REFERENCE_TIME* phnsDefaultDevicePeriod, REFERENCE_TIME* phnsMinimumDevicePeriod) = 0;
    virtual HRESULT STDMETHODCALLTYPE Start() = 0;
    virtual HRESULT STDMETHODCALLTYPE Stop() = 0;
    virtual HRESULT STDMETHODCALLTYPE Reset() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEventHandle(HANDLE eventHandle) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetService(REFIID riid, void** ppv) = 0;
};

struct IAudioRenderClient : public IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE GetBuffer(UINT32 NumFramesRequested, BYTE** ppData) = 0;
    virtual HRESULT STDMETHODCALLTYPE ReleaseBuffer(UINT32 NumFramesWritten, DWORD dwFlags) = 0;
};

struct ISimpleAudioVolume : public IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE SetMasterVolume(float fLevel, LPCGUID EventContext) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMasterVolume(float* pfLevel) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetMute(BOOL bMute, LPCGUID EventContext) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMute(BOOL* pbMute) = 0;
};

static const GUID kCLSID_MMDeviceEnumerator = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } };
static const GUID kIID_IMMDeviceEnumerator  = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } };
static const GUID kIID_IAudioClient         = { 0x1CB9AD4C, 0xDBFA, 0x4C32, { 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2 } };
static const GUID kIID_IAudioRenderClient   = { 0xF294ACFC, 0x3146, 0x4483, { 0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2 } };
static const GUID kIID_ISimpleAudioVolume   = { 0x87CE5498, 0x68D6, 0x44E5, { 0x92, 0x15, 0x6D, 0xA4, 0x7E, 0xF8, 0x83, 0xD8 } };

CModernAudioStream::CModernAudioStream()
    : m_pEnumerator(NULL)
    , m_pDevice(NULL)
    , m_pAudioClient(NULL)
    , m_pRenderClient(NULL)
    , m_pSimpleVolume(NULL)
    , m_hAudioEvent(NULL)
    , m_uBufferFrames(0)
    , m_wBlockAlign(0)
    , m_bStarted(FALSE)
    , m_bEofReached(FALSE)
    , m_bComInit(FALSE)
{
}

CModernAudioStream::~CModernAudioStream()
{
    Close();
}

BOOL CModernAudioStream::Open(const WAVEFORMATEX* pFormat)
{
    Close();
    if (!pFormat || pFormat->nBlockAlign == 0)
        return FALSE;

    if (!m_bComInit)
    {
        HRESULT hrCom = CoInitializeEx(NULL, COINIT_MULTITHREADED);
        if (hrCom == RPC_E_CHANGED_MODE)
            hrCom = CoInitialize(NULL);
        if (SUCCEEDED(hrCom))
            m_bComInit = TRUE;
    }

    HRESULT hr = CoCreateInstance(kCLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
                                  kIID_IMMDeviceEnumerator, reinterpret_cast<void**>(&m_pEnumerator));
    if (FAILED(hr) || !m_pEnumerator)
    {
        Close();
        return FALSE;
    }

    hr = m_pEnumerator->GetDefaultAudioEndpoint(eRender, eConsole, &m_pDevice);
    if (FAILED(hr) || !m_pDevice)
    {
        Close();
        return FALSE;
    }

    hr = m_pDevice->Activate(kIID_IAudioClient, CLSCTX_ALL, NULL, reinterpret_cast<void**>(&m_pAudioClient));
    if (FAILED(hr) || !m_pAudioClient)
    {
        Close();
        return FALSE;
    }

    // 200 ms shared-mode buffer with automatic PCM resampling (Win7 SP1 / Win10 / Win11).
    const REFERENCE_TIME hnsBufferDuration = 2000000;
    DWORD dwFlags = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;
    hr = m_pAudioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, dwFlags, hnsBufferDuration, 0, pFormat, NULL);
    if (FAILED(hr))
    {
        // Retry without AUTOCONVERTPCM in case the format matches the mix format directly.
        hr = m_pAudioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
                                        hnsBufferDuration, 0, pFormat, NULL);
        if (FAILED(hr))
        {
            Close();
            return FALSE;
        }
    }

    m_hAudioEvent = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (!m_hAudioEvent)
    {
        Close();
        return FALSE;
    }

    hr = m_pAudioClient->SetEventHandle(m_hAudioEvent);
    if (FAILED(hr))
    {
        Close();
        return FALSE;
    }

    hr = m_pAudioClient->GetBufferSize(&m_uBufferFrames);
    if (FAILED(hr) || m_uBufferFrames == 0)
    {
        Close();
        return FALSE;
    }

    hr = m_pAudioClient->GetService(kIID_IAudioRenderClient, reinterpret_cast<void**>(&m_pRenderClient));
    if (FAILED(hr) || !m_pRenderClient)
    {
        Close();
        return FALSE;
    }

    // Optional per-stream volume interface.
    m_pAudioClient->GetService(kIID_ISimpleAudioVolume, reinterpret_cast<void**>(&m_pSimpleVolume));

    m_wBlockAlign = pFormat->nBlockAlign;
    m_bEofReached = FALSE;
    return TRUE;
}

void CModernAudioStream::Close()
{
    Stop();
    if (m_pSimpleVolume)
    {
        m_pSimpleVolume->Release();
        m_pSimpleVolume = NULL;
    }
    if (m_pRenderClient)
    {
        m_pRenderClient->Release();
        m_pRenderClient = NULL;
    }
    if (m_pAudioClient)
    {
        m_pAudioClient->Release();
        m_pAudioClient = NULL;
    }
    if (m_pDevice)
    {
        m_pDevice->Release();
        m_pDevice = NULL;
    }
    if (m_pEnumerator)
    {
        m_pEnumerator->Release();
        m_pEnumerator = NULL;
    }
    if (m_hAudioEvent)
    {
        CloseHandle(m_hAudioEvent);
        m_hAudioEvent = NULL;
    }
    m_uBufferFrames = 0;
    m_wBlockAlign = 0;
    m_bEofReached = FALSE;
    if (m_bComInit)
    {
        CoUninitialize();
        m_bComInit = FALSE;
    }
}

BOOL CModernAudioStream::Start()
{
    if (!m_pAudioClient)
        return FALSE;
    if (!m_bStarted)
    {
        if (FAILED(m_pAudioClient->Start()))
            return FALSE;
        m_bStarted = TRUE;
    }
    return TRUE;
}

void CModernAudioStream::Stop()
{
    if (m_pAudioClient && m_bStarted)
    {
        m_pAudioClient->Stop();
        m_pAudioClient->Reset();
        m_bStarted = FALSE;
    }
}

BOOL CModernAudioStream::SetAttenuation(LONG lVolume)
{
    if (!m_pSimpleVolume)
        return FALSE;
    float fLinear = 1.0f;
    if (lVolume <= -10000)
        fLinear = 0.0f;
    else if (lVolume < 0)
        fLinear = (float)pow(10.0, (double)lVolume / 2000.0);
    if (fLinear < 0.0f) fLinear = 0.0f;
    if (fLinear > 1.0f) fLinear = 1.0f;
    return SUCCEEDED(m_pSimpleVolume->SetMasterVolume(fLinear, NULL));
}

BOOL CModernAudioStream::PumpAudio(COggStreamDecoder* /*pDecoder*/, SOggStream* pStream,
                                   DWORD* pdwDecodedBytes, DWORD /*dwTotalBytes*/)
{
    if (!m_pAudioClient || !m_pRenderClient || !pStream || m_wBlockAlign == 0)
        return FALSE;

    UINT32 uPadding = 0;
    if (FAILED(m_pAudioClient->GetCurrentPadding(&uPadding)))
        return FALSE;

    if (m_bEofReached)
        return uPadding > 0;

    UINT32 uAvailFrames = (m_uBufferFrames > uPadding) ? (m_uBufferFrames - uPadding) : 0;
    if (uAvailFrames == 0)
        return TRUE;

    BYTE* pData = NULL;
    if (FAILED(m_pRenderClient->GetBuffer(uAvailFrames, &pData)) || !pData)
        return TRUE;

    DWORD dwBytesNeeded = uAvailFrames * m_wBlockAlign;
    DWORD dwDone = 0;
    while (dwDone < dwBytesNeeded)
    {
        long nRead = ov_read(&pStream->vf, reinterpret_cast<char*>(pData + dwDone),
                             (int)(dwBytesNeeded - dwDone), 0,
                             pStream->wfx.wBitsPerSample >> 3, 1, &pStream->nCurrentSection);
        if (nRead <= 0)
        {
            m_bEofReached = TRUE;
            break;
        }
        dwDone += (DWORD)nRead;
    }

    if (pdwDecodedBytes)
        *pdwDecodedBytes += dwDone;

    UINT32 uFramesWritten = dwDone / m_wBlockAlign;
    DWORD dwRemainder = dwDone % m_wBlockAlign;
    if (dwRemainder > 0)
    {
        memset(pData + dwDone, 0, m_wBlockAlign - dwRemainder);
        ++uFramesWritten;
    }

    if (uFramesWritten == 0)
    {
        m_pRenderClient->ReleaseBuffer(uAvailFrames, AUDCLNT_BUFFERFLAGS_SILENT);
        return uPadding > 0;
    }

    m_pRenderClient->ReleaseBuffer(uFramesWritten, 0);
    return TRUE;
}
