#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SAudioOptions: the three volumes of the sound options and their mute flags (embedded at
// CGame+0x560; CGame::ApplyAudioOptions 0x835280 copies one in as four dwords and hands the volumes
// to the sound manager). No RTTI; name ours. Volume i goes to the sound manager slot of channel i:
// 0 the music (SetMusicVolume), 1 and 2 the two other channels (SSoundManagerView slots 16 / 17).
struct SAudioOptions
{
    enum
    {
        CHANNEL_MUSIC  = 0,
        CHANNEL_SECOND = 1,   // sound manager slot 16
        CHANNEL_THIRD  = 2,   // sound manager slot 17
        CHANNEL_COUNT  = 3
    };

    int  anVolume[CHANNEL_COUNT];   // +0x00 0..100 (CGame's defaults 30 / 50 / 50)
    BYTE abMute[CHANNEL_COUNT];     // +0x0C nonzero: the channel is silent (-10000)
    BYTE byReserved0F;              // +0x0F copied with the rest
};
C_ASSERT(sizeof(SAudioOptions) == 0x10);
C_ASSERT(offsetof(SAudioOptions, abMute) == 0x0C);
