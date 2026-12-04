#include "CPrimSound.h"
#include <math.h>     // sqrt
#include <stdlib.h>   // malloc, free, rand, abs
#include <string.h>   // memset, memcpy

// Foreign callees resolved through the sro_client coverage index (house style: named typed externs at
// their original address; the real symbols resolve at the final client link). This TU compiles into the
// client lib only. The CPrim base getter (0xBC4A10) and the sound-engine accessors live in other objs.

// -- resource / sound engine -----------------------------------------------------------------------------
extern char  g_resourceRegistry;                 // 0x01112FB0 resource/file-system registry
extern int   g_soundRangeLow;                    // 0x01113180 lowest 3D channel-range value
extern int   g_soundRangeHigh;                   // 0x01113184 highest 3D channel-range value
extern void* sub_BC10A0(void* pRegistry);        // 0xBC10A0 free: fetch the sound-engine object from the registry
extern void  sub_BBDD10(void* pConfig);          // 0xBBDD10 free: construct the embedded 3D config sub-object
extern void  sub_BF7D60(int hr);                 // 0xBF7D60 free: log a wave/sound error
extern double sub_45C590(float* pVec);           // 0x45C590 free: angle of a 2D/3D vector (radians)
extern int   sub_C66770(int pSource, int nReserved, int bInMemory); // 0xC66770 CWaveFile load-to-memory (LoadWaveFileToMemory)
extern int   sub_C66050(int pWaveFile);          // 0xC66050 free: CWaveFile ResetFile

// -- globals referenced by address (never raw g_dword_XXXX in code) --------------------------------------
extern BYTE  g_iidDirectSound3DBuffer;           // 0x00E10910 IID_IDirectSound3DBuffer
extern int   g_defaultSound3DParams;             // 0x00E12930 default DS3DBUFFER parameter block

// IDirectSoundBuffer / IDirectSound / IUnknown vtable slot thunks (DirectSound 8). The slot numbers match
// the COM vtables the original calls by offset.
namespace {

typedef ULONG (__stdcall* FnRelease)(void*);                                   // IUnknown::Release  (slot 2, +0x08)
typedef HRESULT (__stdcall* FnQueryInterface)(void*, const void*, void**);     // IUnknown::QueryInterface (slot 0)
typedef HRESULT (__stdcall* FnBufGetStatus)(void*, DWORD*);                     // slot 9  (+0x24)
typedef HRESULT (__stdcall* FnBufPlay)(void*, DWORD, DWORD, DWORD);            // slot 12 (+0x30)
typedef HRESULT (__stdcall* FnBufStop)(void*);                                 // slot 18 (+0x48)
typedef HRESULT (__stdcall* FnBufSetCurrentPosition)(void*, DWORD);            // slot 13 (+0x34)
typedef HRESULT (__stdcall* FnBufSetVolume)(void*, LONG);                       // slot 15 (+0x3C)
typedef HRESULT (__stdcall* FnBufSetFrequency)(void*, DWORD);                   // slot 16 (+0x40)
typedef HRESULT (__stdcall* FnBufLock)(void*, DWORD, DWORD, void**, DWORD*, void**, DWORD*, DWORD); // slot 11 (+0x2C)
typedef HRESULT (__stdcall* FnBufUnlock)(void*, void*, DWORD, void*, DWORD);   // slot 19 (+0x4C)
typedef HRESULT (__stdcall* FnBufRestore)(void*);                              // slot 20 (+0x50)
typedef HRESULT (__stdcall* FnBufGetCaps)(void*, void*);                        // slot 5  (+0x14)

typedef HRESULT (__stdcall* FnDsCreateSoundBuffer)(void*, void*, void**, void*);      // slot 3 (+0x0C)
typedef HRESULT (__stdcall* FnDsDuplicate)(void*, void*, void**);                     // slot 5 (+0x14)
typedef void*   (__thiscall* FnEngineGetDevice)(void*);                               // engine vtable +0x14 (slot 5)
typedef int     (__thiscall* FnEngineReady)(void*);                                   // engine vtable +0x14 (slot 5)

typedef HRESULT (__stdcall* Fn3DGetAllParams)(void*, void*);                          // IDirectSound3DBuffer slot 3  (+0x0C)
typedef HRESULT (__stdcall* Fn3DSetAllParams)(void*, void*, DWORD);                   // slot 12 (+0x30)
typedef HRESULT (__stdcall* Fn3DSetComponent)(void*, DWORD, DWORD);                   // 3D setter (value, DS3D_IMMEDIATE)

inline void** VtblOf(void* p) { return *(void***)p; }

// CWaveFile reader image (DXUT-style, emitted into Dx3DSoundBuffer.obj). Only the fields the C66xxx helpers
// touch are named; the mmio-info region and the memory-source cursor are the standard DXUT members.
struct CWaveFile
{
    WAVEFORMATEX* pwfx;          // +0x00
    HMMIO         hmmio;         // +0x04
    MMCKINFO      ck;            // +0x08  (data chunk; ck.cksize carries the file-mode remaining count)
    MMCKINFO      ckRiff;        // +0x1C
    DWORD         dwSize;        // +0x30  total data size
    BYTE          mmioInfo[0x48];// +0x34  MMIOINFO used by Close (mmioSetInfo)
    DWORD         mode;          // +0x7C  1 = write/record mode
    DWORD         inMemory;      // +0x80  non-zero when the source is an in-memory image
    BYTE*         memBase;       // +0x84  memory source base
    BYTE*         memCursor;     // +0x88  memory source read cursor
    DWORD         memSize;       // +0x8C  memory source size
    void*         allocBuffer;   // +0x90  owned allocation (freed on destroy)
};
C_ASSERT(offsetof(CWaveFile, hmmio)   == 0x04);
C_ASSERT(offsetof(CWaveFile, ck)      == 0x08);
C_ASSERT(offsetof(CWaveFile, ckRiff)  == 0x1C);
C_ASSERT(offsetof(CWaveFile, dwSize)  == 0x30);
C_ASSERT(offsetof(CWaveFile, mode)    == 0x7C);
C_ASSERT(offsetof(CWaveFile, memBase) == 0x84);
C_ASSERT(offsetof(CWaveFile, allocBuffer) == 0x90);

} // namespace

// IPrimSound secondary base: vptr-only. Body only reinstalls the vptr in the original (0xC1E190); the
// compiler emits it from this declaration.
IPrimSound::~IPrimSound()
{
}

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC1E1E0
CPrimSound::CPrimSound()
{
    // CPrim::CPrim and both base vptrs are installed by the compiler. Construct the embedded config object,
    // then default the arrays and scalars.
    sub_BBDD10(&m_flags);
    m_soundBuffers    = 0;
    m_sound3DBuffers  = 0;
    m_durationMs      = 0;
    m_bufferBytes     = 0;
    m_volumeDistScale = 1.0f;
    m_volume          = 1.0f;
    m_formatType      = 5;   // sound format selector
}

// 0xC1E2A0 (scalar-deleting thunk 0xC1E820 / secondary adjustor thunk 0xC1E290, compiler re-emitted)
CPrimSound::~CPrimSound()
{
    // Release every sound buffer; CPrim::~CPrim then frees m_elements / m_name. The IPrimSound base vptr
    // reinstall is the compiler-emitted base-dtor sequence.
    ClearElements();
}

// 0xC1D980 (primary vtable slot 2)
void CPrimSound::ClearElements()
{
    Stop();   // the original dispatches IPrimSound slot 8 on the secondary subobject

    if (m_sound3DBuffers)
    {
        for (unsigned i = 0; i < (unsigned)m_bufferCount; ++i)
        {
            if (m_sound3DBuffers[i])
            {
                ((FnRelease)VtblOf(m_sound3DBuffers[i])[2])(m_sound3DBuffers[i]);
                m_sound3DBuffers[i] = 0;
            }
        }
        free(m_sound3DBuffers);
        m_sound3DBuffers = 0;
    }
    if (m_soundBuffers)
    {
        for (unsigned i = 0; i < (unsigned)m_bufferCount; ++i)
        {
            if (m_soundBuffers[i])
            {
                ((FnRelease)VtblOf(m_soundBuffers[i])[2])(m_soundBuffers[i]);
                m_soundBuffers[i] = 0;
            }
        }
        free(m_soundBuffers);
        m_soundBuffers = 0;
    }
}

// ------------------------------------------------------------------------------------------------
// IPrimSound overrides
// ------------------------------------------------------------------------------------------------

// 0xC1EE40 (secondary vtable slot 1; thunk 0xC1EF00)
int CPrimSound::OnCreateFromArchive(const LString* pName, const void* pDesc)
{
    if (!sub_BC10A0(&g_resourceRegistry))
    {
        // Dev builds pop an "init sound first" message (nullsub); suppressed in retail.
        return 0;
    }

    // Store the base prim name, then copy the 0x30 serialized 3D descriptor and force the flag byte to 0xC0.
    if (!CPrim::OnQueryName((void*)pName, (int)pDesc))
        return 0;
    ClearElements();                       // release any previous buffers (primary slot 2)
    memcpy(&m_flags, pDesc, 0x30);
    m_flags = 192;                         // 0xC0

    if (!CreateSoundBuffer((int)pName, 0))
        return 0;

    // Rewind every channel to its start.
    for (unsigned i = 0; i < (unsigned)m_bufferCount; ++i)
    {
        void* buf = m_soundBuffers[i];
        if (buf)
            ((FnBufSetCurrentPosition)VtblOf(buf)[13])(buf, 0);
    }

    // Build the 3D buffers when the 3D flag bit is set.
    if ((m_flags & 0x10) == 0)
        return 1;
    return CreateSound3DBuffers();
}

// 0xC1ED50 (secondary vtable slot 2)
int CPrimSound::Update3D(int channel, float* pListener)
{
    if (channel < 0 || (unsigned)channel >= (unsigned)m_bufferCount || !pListener)
        return 0;

    int rangeHigh = g_soundRangeHigh;
    int rangeLow  = g_soundRangeLow;
    int outPan = 0;
    DWORD pan = 0;

    // Map the current registry value into [low, high] as a 0..1 scalar applied to the pan range.
    float scale = (float)(GetRegistryValue(&g_resourceRegistry) - rangeLow) / (float)(rangeHigh - rangeLow);
    Compute3DPan((float*)this, pListener, &outPan, &pan);

    int freq = (int)((double)(outPan - g_soundRangeLow) * scale * m_volume);
    int finalFreq = g_soundRangeLow + freq;
    if (finalFreq <= g_soundRangeLow)
        return 0;

    SetChannelFrequency(channel, (int)pan);
    SetChannelVolume(channel, finalFreq);
    return 1;
}

// 0xC1E670 (secondary vtable slot 3)
int CPrimSound::Play(int nPriority, int bRestart, int nFlags, const float* pPosition)
{
    if (!m_soundBuffers)
        return -1;
    if (GetRegistryValue(&g_resourceRegistry) <= g_soundRangeLow)
        return -1;

    int channel = PickChannel();
    if (channel < 0)
        return -1;

    void* buf = m_soundBuffers[channel];
    if (!buf)
        return -1;

    DWORD status = 0;
    char state;
    if (((FnBufGetStatus)VtblOf(buf)[9])(buf, &status))
    {
        state  = 0;
        status = 0;
    }
    else
    {
        state = (char)status;
    }

    if (state & 4)       // DSBSTATUS_BUFFERLOST path forced closed
        return -1;

    if (state & 2)       // buffer lost: restore it and refill from the wave file
    {
        if (RestoreBuffer((int)buf) < 0)
            return -1;

        WORD* wave[37];
        WaveFile_Init(wave);
        if (!OpenWaveFormat(wave, (int)&m_name, (char)m_flags))
        {
            WaveFile_Destroy((int)wave);
            return -1;
        }
        if (FillBufferWithSound(this, (int)wave, (int)buf, 0) < 0)
        {
            WaveFile_Destroy((int)wave);
            return -1;
        }
        ResetChannel(channel);
        WaveFile_Destroy((int)wave);
    }
    else if (bRestart)
    {
        ((FnBufStop)VtblOf(buf)[18])(buf);
        ((FnBufSetCurrentPosition)VtblOf(buf)[13])(buf, 0);
    }

    if (!pPosition || Update3D(channel, const_cast<float*>(pPosition)))
        ((FnBufPlay)VtblOf(buf)[12])(buf, 0, nPriority, nFlags);
    return channel;
}

// 0xC1E270 (secondary vtable slot 4)
void CPrimSound::SetVolumeDistanceScale(float scale)
{
    m_volumeDistScale = scale;
}

// 0xC1DDA0 (secondary vtable slot 5)
int CPrimSound::IsPlaying()
{
    if (!m_soundBuffers)
        return 0;
    int result = 0;
    for (unsigned i = 0; i < (unsigned)m_bufferCount; ++i)
        result |= IsChannelPlaying((int)i);
    return result;
}

// 0xC1E280 (secondary vtable slot 6; the compiler emits the this-adjustor to the CPrim base)
const LString* CPrimSound::GetName()
{
    return &m_name;   // 0xBC4A10
}

// 0xC1DE50 (secondary vtable slot 7)
void CPrimSound::SetAttenuation(LONG lVolume)
{
    if (!m_soundBuffers)
        return;
    if ((m_flags & 0x80) == 0)   // apply only when the volume-control flag bit is set (char < 0)
        return;
    m_frequency = lVolume;
    for (unsigned i = 0; i < (unsigned)m_bufferCount; ++i)
    {
        void* buf = m_soundBuffers[i];
        if (buf)
            ((FnBufSetVolume)VtblOf(buf)[15])(buf, lVolume);   // vtable +60 = SetVolume
    }
}

// 0xC1DC30 (secondary vtable slot 8)
int CPrimSound::Stop()
{
    int result = (int)sub_BC10A0(&g_resourceRegistry);
    if (!result)
        return result;

    void* engine = sub_BC10A0(&g_resourceRegistry);
    result = ((FnEngineReady)VtblOf(engine)[5])(engine);
    if (!result)
        return result;

    if (m_soundBuffers)
    {
        for (unsigned i = 0; i < (unsigned)m_bufferCount; ++i)
        {
            void* buf = m_soundBuffers[i];
            if (buf)
                result = (int)((FnBufStop)VtblOf(buf)[18])(buf);   // vtable +72 = Stop
        }
    }
    return result;
}

// 0xC1DBE0 (secondary vtable slot 9)
BOOL CPrimSound::IsValid()
{
    return m_soundBuffers != 0;
}

// 0xC1DBF0 (secondary vtable slot 10)
void CPrimSound::SetVolume(float v)
{
    if (v < 0.0f)
        v = 0.0f;
    else if (v >= 1.0f)
        v = 1.0f;
    m_volume = v;
}

// ------------------------------------------------------------------------------------------------
// Channel helpers
// ------------------------------------------------------------------------------------------------

// 0xC1DDE0
void CPrimSound::SetPan(float left, float right)
{
    if (!m_sound3DBuffers)
        return;
    if ((m_flags & 0x10) == 0)
        return;
    m_panLeft  = left;
    m_panRight = right;
    for (unsigned i = 0; i < (unsigned)m_bufferCount; ++i)
    {
        void* buf = m_sound3DBuffers[i];
        if (buf)
        {
            // IDirectSound3DBuffer components (vtable +68 / +64) with the DS3D_IMMEDIATE flag.
            ((Fn3DSetComponent)VtblOf(buf)[17])(buf, *(DWORD*)&left, 1);
            ((Fn3DSetComponent)VtblOf(buf)[16])(buf, *(DWORD*)&right, 1);
        }
    }
}

// 0xC1DB70
int CPrimSound::PickChannel()
{
    if (!m_soundBuffers)
        return -1;
    int channel = 0;
    // BUG(CL-SND-PICK0): when m_bufferCount is 0 the original returns rand() % 0; count is non-zero in
    // practice (a created sound always has at least one channel), so the path is never taken.
    if (!m_bufferCount)
        return (int)((unsigned)rand() % (unsigned)m_bufferCount);
    for (;;)
    {
        void* buf = m_soundBuffers[channel];
        if (buf)
        {
            DWORD status = 0;
            ((FnBufGetStatus)VtblOf(buf)[9])(buf, &status);
            if ((status & 1) == 0)      // not DSBSTATUS_PLAYING -> this channel is free
                break;
        }
        if ((unsigned)++channel >= (unsigned)m_bufferCount)
            return (int)((unsigned)rand() % (unsigned)m_bufferCount);
    }
    return channel;
}

// 0xC1DC90
int CPrimSound::StopChannel(int channel)
{
    if (channel >= 0 && (unsigned)channel < (unsigned)m_bufferCount)
    {
        void* buf = m_soundBuffers[channel];
        if (buf)
            return (int)((FnBufStop)VtblOf(buf)[18])(buf);
    }
    return channel;
}

// 0xC1DD60
int CPrimSound::IsChannelPlaying(int channel)
{
    if (channel < 0 || (unsigned)channel >= (unsigned)m_bufferCount)
        return 0;
    void* buf = m_soundBuffers[channel];
    if (!buf)
        return 0;
    DWORD status = 0;
    ((FnBufGetStatus)VtblOf(buf)[9])(buf, &status);
    return status & 1;   // DSBSTATUS_PLAYING
}

// 0xC1DD00
int CPrimSound::ResetChannel(int channel)
{
    if (channel >= 0 && (unsigned)channel < (unsigned)m_bufferCount)
    {
        void* buf = m_soundBuffers[channel];
        if (buf)
            return (int)((FnBufSetCurrentPosition)VtblOf(buf)[13])(buf, 0);
    }
    return channel;
}

// 0xC1DFD0
int CPrimSound::SetChannelFrequency(int channel, int value)
{
    void* buf = m_soundBuffers[channel];
    if (buf && (m_flags & 0x40) != 0)
        return (int)((FnBufSetFrequency)VtblOf(buf)[16])(buf, (DWORD)value);
    return channel;
}

// 0xC1E000
int CPrimSound::SetChannelVolume(int channel, int value)
{
    void* buf = m_soundBuffers[channel];
    if (buf && (m_flags & 0x80) != 0)
        return (int)((FnBufSetVolume)VtblOf(buf)[15])(buf, (LONG)value);
    return channel;
}

// ------------------------------------------------------------------------------------------------
// 3D buffer creation / sound buffer creation
// ------------------------------------------------------------------------------------------------

// 0xC1E310
int CPrimSound::CreateSound3DBuffers()
{
    m_sound3DBuffers = (void**)malloc(4 * (size_t)m_bufferCount);
    memset(m_sound3DBuffers, 0, 4 * (size_t)m_bufferCount);

    for (unsigned i = 0; i < (unsigned)m_bufferCount; ++i)
    {
        void* buf = m_soundBuffers[i];
        if (!buf)
            continue;

        // QueryInterface(IID_IDirectSound3DBuffer) on the sound buffer.
        if (((FnQueryInterface)VtblOf(buf)[0])(buf, &g_iidDirectSound3DBuffer, &m_sound3DBuffers[i]) < 0)
        {
            // Dev assert "DirectSound3DBuffer QueryInterface Failed"; suppressed in retail. Release & fail.
            ClearElements();   // the original dispatches primary slot 2 on `this`
            return 0;
        }

        void* buf3d = m_sound3DBuffers[i];
        if (!buf3d)
            continue;

        // Read the current 3D parameters, overlay this prim's position/params, then write them back.
        DWORD params[16] = {0};
        ((Fn3DGetAllParams)VtblOf(buf3d)[3])(buf3d, params);
        *(float*)&params[13] = m_panLeft;
        *(float*)&params[14] = m_panRight;
        params[15] = (DWORD)m_priority;
        ((Fn3DSetAllParams)VtblOf(buf3d)[12])(buf3d, params, 0);
    }
    return 1;
}

// 0xC1E840
int CPrimSound::CreateSoundBuffer(int pWaveFile, int nLoop)
{
    if (!sub_BC10A0(&g_resourceRegistry))
        return 0;
    {
        void* engine = sub_BC10A0(&g_resourceRegistry);
        if (!((FnEngineReady)VtblOf(engine)[5])(engine))
            return 0;
    }

    WORD* wave[35];
    WaveFile_Init(wave);
    if (!OpenWaveFormat(wave, pWaveFile, (char)m_flags))
    {
        WaveFile_Destroy((int)wave);
        return 0;
    }

    m_soundBuffers = (void**)malloc(4 * (size_t)m_bufferCount);
    memset(m_soundBuffers, 0, 4 * (size_t)m_bufferCount);

    // Derive the playback length (ms) from the data size and the sample rate (wfx->nSamplesPerSec).
    int dataSize = WaveFile_GetSize(wave);
    m_bufferBytes = dataSize;
    double size = (double)dataSize;
    if (dataSize < 0)
        size += 4294967300.0;
    m_durationMs = (int)(size / (double)(((unsigned int*)wave[0])[2]) * 1000.0);

    // Fill a DSBUFFERDESC block: dwSize, dwFlags, dwBufferBytes, dwReserved, lpwfxFormat, then the 3D
    // parameter block (or the module default when the 3D flag bit is clear).
    DWORD desc[9] = {0};
    desc[0] = 36;                        // dwSize
    desc[1] = (DWORD)m_flags;            // dwFlags
    desc[2] = (DWORD)dataSize;           // dwBufferBytes
    desc[3] = 0;                         // dwReserved
    desc[4] = (DWORD)(DWORD_PTR)wave[0]; // lpwfxFormat
    int* params = &m_params3d[0];        // the 3D parameter block at +0x5C
    if ((m_flags & 0x10) == 0)
        params = &g_defaultSound3DParams;
    desc[5] = params[0];
    desc[6] = params[1];
    desc[7] = params[2];
    desc[8] = params[3];

    void* engine = sub_BC10A0(&g_resourceRegistry);
    void* device = (void*)((FnEngineReady)VtblOf(engine)[5])(engine);
    HRESULT hr = ((FnDsCreateSoundBuffer)VtblOf(device)[3])(device, desc, &m_soundBuffers[0], 0);
    if (hr < 0)
    {
        if (hr != (HRESULT)0x88780034 && (m_flags & 0x10) != 0)
            sub_BF7D60(hr);   // log "Wave File Error" for the 3D path
        WaveFile_Destroy((int)wave);
        return 0;
    }

    void* buf0 = m_soundBuffers[0];
    if (buf0)
    {
        ((FnBufSetVolume)VtblOf(buf0)[15])(buf0, (LONG)GetRegistryValue(&g_resourceRegistry));

        // Duplicate the primary buffer into the remaining channels.
        for (unsigned ch = 1; ch < (unsigned)m_bufferCount; ++ch)
        {
            void* dev = (void*)((FnEngineReady)VtblOf(sub_BC10A0(&g_resourceRegistry))[5])(sub_BC10A0(&g_resourceRegistry));
            if (((FnDsDuplicate)VtblOf(dev)[5])(dev, m_soundBuffers[0], &m_soundBuffers[ch]) < 0)
            {
                // Dev assert "DuplicateSoundBuffer Failed"; suppressed in retail.
                WaveFile_Destroy((int)wave);
                return 0;
            }
        }

        if (!FillBufferWithSound(this, (int)wave, (int)m_soundBuffers[0], nLoop))
        {
            // Dev assert "Sound Buffer Fill Failed"; suppressed in retail.
            WaveFile_Destroy((int)wave);
            return 0;
        }
    }

    WaveFile_Destroy((int)wave);
    return 1;
}

// 0xC1EBB0
void CPrimSound::Compute3DPan(float* pSelf, float* pListenerPos, int* pOutRange, DWORD* pOutPan)
{
    CPrimSound* self = (CPrimSound*)pSelf;

    float* camera = (float*)sub_BC10A0(&g_resourceRegistry);
    float* cam = camera + 44;   // camera position / 3D params block

    float dx = pListenerPos[0] - camera[44];
    float dy = pListenerPos[1] - camera[45];
    float dz = pListenerPos[2] - camera[46];
    float distance = (float)sqrt((double)(dx * dx + dy * dy + dz * dz)) * self->m_volumeDistScale;

    if (camera[56] < (double)distance)
    {
        if (camera[57] > (double)distance)
        {
            float t = (float)((1.0 - (distance - camera[56]) / (camera[57] - camera[56]))
                              * (double)(g_soundRangeHigh - g_soundRangeLow));
            *pOutRange = g_soundRangeLow + (int)t;
        }
        else
        {
            *pOutRange = g_soundRangeLow;
        }
    }
    else
    {
        *pOutRange = g_soundRangeHigh;
    }

    // Pan value from the 2D geometry (slope of the camera forward vector).
    float panValue;
    if (0.0f == cam[3] || cam[5] / cam[3] == 0.0f)
    {
        panValue = cam[0] - pListenerPos[0];
    }
    else
    {
        float slope = cam[5] / cam[3];
        float num   = pListenerPos[0] * slope - pListenerPos[2] + cam[2] - slope * cam[0];
        panValue    = num / (float)sqrt((double)(1.0f + slope * slope));
    }

    *pOutPan = (DWORD)abs((int)(panValue / cam[13] * 10000.0f));
    float probe[3];
    probe[0] = dx; probe[1] = dy; probe[2] = dz;
    if (sub_45C590(probe) < 1.570796370506287)
        *pOutPan = (DWORD)(-(int)*pOutPan);
}

// 0xC1E460
int CPrimSound::FillBufferWithSound(CPrimSound* pSelf, int pWaveFile, int pBuffer, int loop)
{
    void* buffer = (void*)pBuffer;
    if (!pBuffer)
        return 0;

    if (!RestoreBuffer(pBuffer))
        return 0;   // dev assert "Failed to Restore buffer!" suppressed

    void*  locked = 0;
    size_t lockedSize = 0;
    size_t read = 0;

    // Lock the whole buffer (m_bufferBytes bytes from offset 0).
    if (((FnBufLock)VtblOf(buffer)[11])(buffer, 0, (DWORD)pSelf->m_bufferBytes,
                                        &locked, (DWORD*)&lockedSize, 0, 0, 0) < 0)
        return 0;   // dev assert "Failed to lock buffer!" suppressed

    sub_C66050(pWaveFile);   // rewind the wave file
    if (WaveFile_ReadMemory(pWaveFile, locked, lockedSize, &read) < 0)
        return 0;   // dev assert "Failed to read!" suppressed

    WAVEFORMATEX* wfx = *(WAVEFORMATEX**)pWaveFile;   // wave->pwfx
    BYTE silence = (wfx->wBitsPerSample != 8) ? 0 : 0x80;

    size_t filled = read;
    if (read == 0)
    {
        memset(locked, silence, lockedSize);
    }
    else if (read < lockedSize)
    {
        if (!loop)
        {
            memset((char*)locked + read, silence, lockedSize - read);
        }
        else
        {
            // Loop the wave until the buffer is full.
            for (;;)
            {
                int hr = sub_C66050(pWaveFile);
                if (hr < 0)
                    return 0;   // dev assert "Failed to ResetFile()!" suppressed
                if ((int)WaveFile_Read(pWaveFile, (char*)locked + filled, lockedSize - filled, &read) < 0)
                    return 0;   // dev assert "Failed to read from wavefile()!" suppressed
                filled += read;
                if (filled >= lockedSize)
                    break;
            }
        }
    }

    ((FnBufUnlock)VtblOf(buffer)[19])(buffer, locked, (DWORD)lockedSize, 0, 0);
    return 1;
}

// 0xBC10B0
int CPrimSound::GetRegistryValue(void* pRegistry)
{
    return *(int*)((char*)pRegistry + 0x170);
}

// ------------------------------------------------------------------------------------------------
// Embedded CWaveFile reader (Dx3DSoundBuffer.obj)
// ------------------------------------------------------------------------------------------------

// 0xC1DA40
int CPrimSound::OpenWaveFormat(WORD** pWaveFile, int pSource, char flags)
{
    if (sub_C66770(pSource, 0, 1) < 0)
        return 0;
    if (!WaveFile_GetSize(pWaveFile))
        return 0;   // dev assert "Blank Wave!" suppressed
    WORD* wfx = *pWaveFile;
    if (!wfx)
        return 0;   // dev assert "Invalid Wave File Format." suppressed
    if ((flags & 0x10) == 0)
        return 1;                       // not 3D: any format accepted
    if (wfx[1] > 1)
        return 0;   // 3D requires mono; dev assert suppressed
    if (wfx[0] == 1)                    // WAVE_FORMAT_PCM
        return 1;
    return 0;        // dev assert suppressed
}

// 0xC1DB10
int CPrimSound::RestoreBuffer(int pBuffer)
{
    void* buffer = (void*)pBuffer;
    DWORD status = 0;
    if (!pBuffer || ((FnBufGetStatus)VtblOf(buffer)[9])(buffer, &status) < 0)
        return 0;
    if (status & 2)   // DSBSTATUS_BUFFERLOST: restore, retrying while it is still restoring
    {
        HRESULT hr;
        do
        {
            while ((hr = ((FnBufRestore)VtblOf(buffer)[20])(buffer)) == (HRESULT)0x88780096)
                Sleep(10);
        }
        while (hr);
    }
    return 1;
}

// 0xC65E50
void* CPrimSound::WaveFile_Init(void* pWaveFile)
{
    CWaveFile* wave = (CWaveFile*)pWaveFile;
    wave->pwfx    = 0;
    wave->hmmio   = 0;
    wave->dwSize  = 0;
    wave->allocBuffer = 0;
    wave->memBase   = 0;
    wave->memCursor = 0;
    wave->inMemory  = 0;
    return pWaveFile;
}

// 0xC66040
int CPrimSound::WaveFile_GetSize(void* pWaveFile)
{
    return (int)((CWaveFile*)pWaveFile)->dwSize;
}

// 0xC66100
MMRESULT CPrimSound::WaveFile_Read(int pWaveFile, void* pDst, size_t size, size_t* pRead)
{
    CWaveFile* wave = (CWaveFile*)pWaveFile;

    if (wave->inMemory)
    {
        if (!wave->memCursor)
            return 0x80004005;          // E_FAIL
        if (pRead)
            *pRead = 0;
        size_t avail = (size_t)(wave->memSize + (DWORD)wave->memBase) - (size_t)wave->memCursor;
        size_t n = size;
        if ((size_t)wave->memCursor + size > (size_t)wave->memBase + wave->memSize)
            n = avail;
        memcpy(pDst, wave->memCursor, n);
        if (pRead)
            *pRead = n;
        return 0;
    }

    if (!wave->hmmio)
        return 0x80004005;              // E_FAIL
    if (!pDst)
        return 0x80070057;              // E_INVALIDARG
    if (!pRead)
        return 0x80004005;

    *pRead = 0;
    MMIOINFO info;
    if (mmioGetInfo(wave->hmmio, &info, 0))
        return 0x80004005;

    size_t want = size;
    size_t remaining = wave->ck.cksize;
    if (size > remaining)
        want = remaining;
    wave->ck.cksize = remaining - want;

    size_t done = 0;
    if (want)
    {
        HPSTR end  = info.pchEndRead;
        char* next = info.pchNext;
        for (;;)
        {
            if (next == end)
            {
                if (mmioAdvance(wave->hmmio, &info, 0))
                    break;
                next = info.pchNext;
                end  = info.pchEndRead;
                if (info.pchNext == info.pchEndRead)
                    break;
            }
            *((BYTE*)pDst + done++) = *next++;
            info.pchNext = next;
            if (done >= want)
            {
                MMRESULT r = mmioSetInfo(wave->hmmio, &info, 0);
                if (!r)
                    *pRead = want;
                return r;
            }
        }
        return 0x80004005;
    }

    MMRESULT r = mmioSetInfo(wave->hmmio, &info, 0);
    if (!r)
        *pRead = want;
    return r;
}

// 0xC66260
int CPrimSound::WaveFile_ReadMemory(int pWaveFile, void* pDst, size_t size, size_t* pRead)
{
    CWaveFile* wave = (CWaveFile*)pWaveFile;
    size_t n = size;
    if (size > wave->dwSize)
        n = wave->dwSize;
    memcpy(pDst, wave->memBase, n);
    *pRead = n;
    return 0;
}

// 0xC66290
int CPrimSound::WaveFile_Close(int pWaveFile)
{
    CWaveFile* wave = (CWaveFile*)pWaveFile;

    if (wave->mode == 1)   // write/record mode: close the mmio handle and free the capture buffer
    {
        mmioClose(wave->hmmio, 0);
        void* alloc = wave->allocBuffer;
        wave->hmmio = 0;
        if (alloc)
        {
            free(alloc);
            wave->allocBuffer = 0;
            return 0;
        }
        return 0;
    }

    HMMIO h = wave->hmmio;
    *(DWORD*)(wave->mmioInfo) |= 0x10000000u;   // MMIO_DIRTY on the stored MMIOINFO
    if (!h)
        return 0x80004005;
    if (mmioSetInfo(h, (LPMMIOINFO)wave->mmioInfo, 0))
        return 0x80004005;
    if (mmioAscend(wave->hmmio, &wave->ck, 0))
        return 0x80004005;
    if (mmioAscend(wave->hmmio, &wave->ckRiff, 0))
        return 0x80004005;
    mmioSeek(wave->hmmio, 0, 0);
    if (mmioDescend(wave->hmmio, &wave->ckRiff, 0, 0))
        return 0x80004005;

    wave->ck.ckid = mmioFOURCC('d', 'a', 't', 'a');
    if (!mmioDescend(wave->hmmio, &wave->ck, &wave->ckRiff, MMIO_FINDCHUNK))
    {
        DWORD zero = 0;
        mmioWrite(wave->hmmio, (const char*)&zero, 4);
        mmioAscend(wave->hmmio, &wave->ck, 0);
    }
    if (mmioAscend(wave->hmmio, &wave->ckRiff, 0))
        return 0x80004005;
    mmioClose(wave->hmmio, 0);
    wave->hmmio = 0;
    return 0;
}

// 0xC66580
void CPrimSound::WaveFile_Destroy(int pWaveFile)
{
    CWaveFile* wave = (CWaveFile*)pWaveFile;
    WaveFile_Close(pWaveFile);
    if (!wave->inMemory)
    {
        if (wave->pwfx)
        {
            free(wave->pwfx);
            wave->pwfx = 0;
        }
    }
}
