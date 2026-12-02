#include "CRTModSound.h"
#include "CPrimSound.h"           // the ported 3D-sound primitive (Play / StopChannel)
#include "BSLib/BSDebug.h"        // BSAssertDialog

extern "C" void __cdecl _invalid_parameter_noinfo(void);   // CRT: _SECURE_SCL range-check trap

// Source compiland the original asserts name (used as the BSAssertDialog file argument).
static const char kSrcFile[] =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\RTModSound.cpp";

// ---- unported foreign helpers this modifier calls (addresses in comments) --------------------------
// 0xC5FA20: look the sound set's Tracks vector up in the owning manager by key; returns the vector addr.
extern int (__thiscall* FindSoundSetTracks_C5FA20)(void* pManager, int pKey, int bCreate);
// 0xC77470: insert a track record into the registry map (fills a pair node at pOutPair).
extern void* (__thiscall* RegisterSoundTrack_C77470)(void* pRegistry, void* pOutPair, void* pRecord);
// 0xC5DDA0: release/teardown every track in the vector (ModDataMtrl compiland helper).
extern void (__thiscall* ReleaseSoundTracks_C5DDA0)(void* pTracksVector, int param);
// 0xC1DD60: true when the given channel of the sound object is currently playing.
extern int (__thiscall* SoundChannelIsPlaying_C1DD60)(void* pSound, int channel);

// The foreign sound-track record (Tracks vector element). Only the touched fields are modeled.
struct RTModSoundTrack
{
    int         key;        // +0x00  identity key copied into the registry record
    CPrimSound* pSound;     // +0x04  the 3D-sound primitive to drive
    int         desc;       // +0x08  wave/descriptor block; its address is handed to the sound manager
};
C_ASSERT(offsetof(RTModSoundTrack, pSound) == 0x04);
C_ASSERT(offsetof(RTModSoundTrack, desc)   == 0x08);

// The animated mesh/material subobject m_field04 points to (only the listener parameter is read).
struct SoundMeshView
{
    BYTE _r00[0x44];
    int  param44;    // +0x44  listener parameter / flags (bit0 gates channel stop in slot 7)
};
C_ASSERT(offsetof(SoundMeshView, param44) == 0x44);

// The 3D-sound manager reached through context -> device(+0xF8) -> manager(+0x14); slot 0 primes a track.
struct SoundManagerVtbl
{
    int (__thiscall* PrepareTrack)(void* self, int a, int pDesc, int b);   // slot 0
};
struct SoundManager { SoundManagerVtbl* vtbl; };
struct SoundDevice  { BYTE _r00[0x14]; SoundManager* pManager; };          // device+0x14

// The context/descriptor object m_context08 points to. Holds the sound device, the lookup key, the gate
// flag, and the set name (used only in the oversize-assert message).
struct SoundContextView
{
    BYTE         _r00[0xD4];
    LString      name;        // +0xD4  sound-set name (for the oversize assert)
    BYTE         _rF0[0xF8 - (0xD4 + 0x1C)];
    SoundDevice* pDevice;     // +0xF8
    BYTE         _rFC[0x120 - 0xFC];
    int          key120;      // +0x120  lookup key (its address is passed to the finder)
    BYTE         _r124[0x134 - 0x124];
    int          field134;    // +0x134  nonzero gate
};
C_ASSERT(offsetof(SoundContextView, name)     == 0xD4);
C_ASSERT(offsetof(SoundContextView, pDevice)  == 0xF8);
C_ASSERT(offsetof(SoundContextView, key120)   == 0x120);
C_ASSERT(offsetof(SoundContextView, field134) == 0x134);

// The registry record slot 9 builds for each track (key, owner, index).
struct SoundTrackRecord
{
    int key;      // = track->key
    int owner;    // = this
    int index;    // track index
};

// A checked pointer-vector iterator image ({container, cursor}) used by AdvanceIterator.
struct CheckedIter
{
    void* container;   // +0x00
    char* cursor;      // +0x04
};

// 0xC83E60
CRTModSound::CRTModSound()
{
    // CRTMod::CRTMod ran first; the compiler installs the CRTModSound vftable.
    m_pTracks = 0;
    for (int i = 0; i < MAX_SOUND_TRACK_PER_ANI; ++i)
    {
        m_active[i]   = 0;
        m_channels[i] = -1;
    }
    m_field18 = 6;    // mod-type id
}

// 0xC83EC0 (real dtor; scalar-deleting thunk 0xC83FA0 is compiler-generated).
CRTModSound::~CRTModSound() {}

// 0xC83FC0 (vslot 1)
int CRTModSound::Initialize(int param0C, int context08, int param10, int param04, int param14)
{
    if (!CRTMod::Initialize(param0C, context08, param10, param04, param14))
        return 0;

    SoundContextView* pCtx = reinterpret_cast<SoundContextView*>(context08);
    if (!pCtx->field134)
        return 0;

    m_pTracks = reinterpret_cast<LVector<RTModSoundTrack*>::Type*>(
        FindSoundSetTracks_C5FA20(reinterpret_cast<void*>(param04),
                                  reinterpret_cast<int>(&pCtx->key120), 1));
    if (!m_pTracks)
        return 0;

    // Debug guard: the Tracks vector must fit the fixed per-animation channel arrays.
    if (m_pTracks->size() > (size_t)MAX_SOUND_TRACK_PER_ANI
        && !BSAssertDialog(46, kSrcFile, "(%s) m_pSndSet->Tracks.size()(%d) <= MAX_SOUND_TRACK_PER_ANI",
                           pCtx->name.c_str(), (int)m_pTracks->size()))
    {
        __debugbreak();
    }
    return 1;
}

// 0xC84170 (vslot 2)
int CRTModSound::Reserved02(int)
{
    if (!MeetsContextThreshold() || !m_field14)
        return 0;

    const SoundMeshView* pMesh = reinterpret_cast<const SoundMeshView*>(m_field04);
    int k = 0;
    for (LVector<RTModSoundTrack*>::Type::iterator it = m_pTracks->begin();
         it != m_pTracks->end(); ++it, ++k)
    {
        RTModSoundTrack* pTrack = *it;
        if (pTrack && pTrack->pSound
            && !SoundChannelIsPlaying_C1DD60(pTrack->pSound, m_channels[k]))
        {
            m_channels[k] = pTrack->pSound->Play(0, 1, pMesh->param44, 0);
        }
    }
    return 0;
}

// 0xC840C0 (vslot 7)
int CRTModSound::Reserved07(int)
{
    const SoundMeshView* pMesh = reinterpret_cast<const SoundMeshView*>(m_field04);
    int k = 0;
    for (LVector<RTModSoundTrack*>::Type::iterator it = m_pTracks->begin();
         it != m_pTracks->end(); ++it, ++k)
    {
        m_active[k] = 1;
        if ((pMesh->param44 & 1) != 0)
        {
            RTModSoundTrack* pTrack = *it;
            if (pTrack)
                pTrack->pSound->StopChannel(m_channels[k]);
            m_channels[k] = -1;
        }
    }
    return 0;
}

// 0xC83ED0 (vslot 8)
int CRTModSound::Reserved08(int index)
{
    if ((unsigned)index >= (unsigned)MAX_SOUND_TRACK_PER_ANI
        && !BSAssertDialog(83, kSrcFile, "index < MAX_SOUND_TRACK_PER_ANI"))
    {
        __debugbreak();
    }
    if ((unsigned)index >= m_pTracks->size()
        && !BSAssertDialog(84, kSrcFile, "index < m_pSndSet->Tracks.size()"))
    {
        __debugbreak();
    }

    SoundContextView* pCtx = reinterpret_cast<SoundContextView*>(m_context08);
    SoundManager* pMgr = pCtx->pDevice->pManager;
    RTModSoundTrack* pTrack = (*m_pTracks)[index];        // _SECURE_SCL range-checked

    int result = reinterpret_cast<int>(&*m_pTracks->begin());
    if (pMgr)
    {
        result = pMgr->vtbl->PrepareTrack(pMgr, 0, reinterpret_cast<int>(&pTrack->desc), 0);
        if (pTrack->pSound)
        {
            const SoundMeshView* pMesh = reinterpret_cast<const SoundMeshView*>(m_field04);
            result = pTrack->pSound->Play(0, 1, pMesh->param44, 0);
            m_channels[index] = result;
        }
    }
    return result;
}

// 0xC84240 (vslot 9)
int CRTModSound::Reserved09(int pRegistry)
{
    int index = 0;
    for (LVector<RTModSoundTrack*>::Type::iterator it = m_pTracks->begin();
         it != m_pTracks->end(); ++it, ++index)
    {
        RTModSoundTrack* pTrack = *it;
        if (pTrack)
        {
            SoundTrackRecord record;
            record.key   = pTrack->key;
            record.owner = reinterpret_cast<int>(this);
            record.index = index;
            char outPair[12];
            RegisterSoundTrack_C77470(reinterpret_cast<void*>(pRegistry), outPair, &record);
        }
    }
    return 0;
}

// 0xC83EB0 (vslot 11)
int CRTModSound::Reserved11(int param)
{
    // tail-forwards to the track-set teardown helper with the Tracks vector as its object.
    ReleaseSoundTracks_C5DDA0(m_pTracks, param);
    return 0;
}

// 0xC84080
void* CRTModSound::AdvanceIterator(void* self, void* out, int /*unused*/)
{
    CheckedIter* pSelf = reinterpret_cast<CheckedIter*>(self);
    CheckedIter* pOut  = reinterpret_cast<CheckedIter*>(out);
    pOut->container = pSelf->container;
    pOut->cursor    = pSelf->cursor;
    if (!pSelf->container)
        _invalid_parameter_noinfo();
    // container+8 is the vector's end pointer; the cursor must not be past it.
    if (pSelf->cursor >= *reinterpret_cast<char**>(static_cast<char*>(pSelf->container) + 8))
        _invalid_parameter_noinfo();
    pSelf->cursor += 4;
    return pOut;
}
