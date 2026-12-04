#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"              // LString
#include "EngineCommon/EngineMath.h"    // Vector3

class CICharactor;
class CIGIDObject;

// SSoundManagerView: the sound manager (pointer at 0x0110AAD8, unported). Typed-vtable view of the
// slots the character classes call.
struct SSoundManagerView
{
    struct Vtbl
    {
        void* reserved_00_08[9];                                               // slots 0..8
        // slot 9 (+0x24): play the event sound pszName at pOwner.
        void (__thiscall* PlayEventSound)(SSoundManagerView* pMgr, const wchar_t* pszName,
                                          CICharactor* pOwner, int nZero);
        // slot 10 (+0x28): play the interface sound pszName (CIFWnd::CloseWindow: L"snd_window_close").
        void (__thiscall* PlayUiSound)(SSoundManagerView* pMgr, const wchar_t* pszName);
        // slot 11 (+0x2C): play the event sound pszName for a dropped item of type wTypeId at pOwner
        // (CIItem::LoadReferenceModel: L"snd_dropitem").
        void (__thiscall* PlayItemSound)(SSoundManagerView* pMgr, const wchar_t* pszName, int nTypeId,
                                         CIGIDObject* pOwner);
        // slot 12 (+0x30): play the sound file *pName once at *pPos with volume fVolume
        // (CICPlayer: the Hwan orb arrival).
        void (__thiscall* PlaySoundAt)(SSoundManagerView* pMgr, const LString* pName, const Vector3* pPos,
                                       float fVolume);
        void* reserved_13_15[3];                                               // slots 13..15
        // slots 16 / 17 (+0x40 / +0x44): the volumes of audio channels 1 and 2 of SAudioOptions as
        // DirectSound attenuations (-10000 = silent; CGame::ApplyAudioOptions). Names ours.
        void (__thiscall* SetSecondChannelVolume)(SSoundManagerView* pMgr, int nAttenuation);
        void (__thiscall* SetThirdChannelVolume)(SSoundManagerView* pMgr, int nAttenuation);
        // slot 18 (+0x48): the music volume as a DirectSound attenuation (-10000 = silent; CGame start-up).
        void (__thiscall* SetMusicVolume)(SSoundManagerView* pMgr, int nAttenuation);
        // slot 19 (+0x4C, CGEffSoundBody::StopMusic 0xA768A0): stop the background music (CPSQuit).
        int (__thiscall* StopMusic)(SSoundManagerView* pMgr);
        void* reserved_20;                                                     // slot 20
        // slot 21 (+0x54): start a looping sound.
        void (__thiscall* PlayLoop)(SSoundManagerView* pMgr, const char* pszName, int nChannel, int nLoop);
        void* reserved_22;                                                     // slot 22
        // slot 23 (+0x5C): stop the looping sound.
        void (__thiscall* StopLoop)(SSoundManagerView* pMgr, int nZero, int nChannel);
    };
    const Vtbl* vfptr;   // +0x00
};
extern SSoundManagerView* g_pSoundManager;   // 0x0110AAD8
