#pragma once

#include <windows.h>
#include <mmsystem.h>

struct SOggStream;
class COggStreamDecoder;

// Modern Windows WASAPI (event-driven shared mode) audio stream backend.
// Self-contained COM declarations so it compiles cleanly on VC++ 2005 without requiring
// Vista/Win10 SDK headers and requires zero external DLLs (built into Windows 7/10/11).
// If WASAPI initialization fails, CStreamingMusicPlayer falls back to DirectSound.
class CModernAudioStream
{
public:
    CModernAudioStream();
    ~CModernAudioStream();

    // Open default render endpoint in shared mode for the given PCM format.
    // Returns TRUE on success; FALSE triggers DirectSound fallback.
    BOOL Open(const WAVEFORMATEX* pFormat);
    void Close();

    BOOL Start();
    void Stop();

    BOOL IsOpen() const { return m_pAudioClient != NULL; }
    HANDLE GetEvent() const { return m_hAudioEvent; }

    // Set DirectSound-style attenuation (0 = full, <= -10000 = mute).
    BOOL SetAttenuation(LONG lVolume);

    // Fill available buffer frames from the Ogg stream.
    // Returns TRUE while audio remains to be played, FALSE when EOF is reached and padding is 0.
    BOOL PumpAudio(COggStreamDecoder* pDecoder, SOggStream* pStream, DWORD* pdwDecodedBytes, DWORD dwTotalBytes);

private:
    struct IMMDeviceEnumerator* m_pEnumerator;
    struct IMMDevice*           m_pDevice;
    struct IAudioClient*        m_pAudioClient;
    struct IAudioRenderClient*  m_pRenderClient;
    struct ISimpleAudioVolume*  m_pSimpleVolume;
    HANDLE                      m_hAudioEvent;
    UINT32                      m_uBufferFrames;
    WORD                        m_wBlockAlign;
    BOOL                        m_bStarted;
    BOOL                        m_bEofReached;
    BOOL                        m_bComInit;
};
