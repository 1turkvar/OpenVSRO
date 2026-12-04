#pragma once

#include <stddef.h>   // offsetof
#include <windows.h>
#include "CGEffSound.h"

// CGEffSoundBody (RTTI .?AVCGEffSoundBody@@, vftable 0xDE674C, 30 slots). Concrete sound-body that
// carries all the runtime sound state. Direct base CGEffSound at +0 (nonvirtual); full chain
// CGEffSoundBody(+0) -> CGEffSound(+0) -> CGObj(+0) -> CObjChild(+0) -> CObj(+0). The vftable keeps the
// 30-slot shape of CGEffSound and overrides slots 0,1,2,5 and 7..29 (targets 0xA6xxxx/0xA7xxxx); slots
// 3,4,6 stay inherited from CObjChild. The real slot count is 30: the dword after slot 29 is .rdata
// string data, not a vtable entry (G14b_dump_vtable.tsv).
//
// Minimum occupied extent is 0x16C (G14). That lower bound is modelled as the layout here; the exact
// allocation size / tail padding is NOT proven, so sizeof is not asserted. The derived state begins at
// +0x20 (the inherited CGEffSound/base prefix is 0x20). Several members and the ctor/dtor cross pooled
// red-black-tree / checked-iterator / sound-facade boundaries whose owning classes are not yet ported,
// and the ctor/dtor carry C++ EH unwind funclets; those slots are declared here to fix the vtable
// layout but their bodies are deferred to a dedicated wave (their symbols resolve at exe link). Only
// the self-contained members are defined in this wave.
class CGEffSoundBody : public CGEffSound
{
public:
    // ---- slots 0,1: metadata accessors (override CGObj's), self-contained ----
    virtual void* GetClassMetadataAddress();   // slot 0  0xA76870 -> &g_CGEffSoundBodyRuntimeClass
    virtual int   GetClassMetadataValue();     // slot 1  0xA76890 -> (int)g_CGEffSoundBodyRuntimeClass.pParent

    // ---- slot 2: destructor (deferred: EH unwind + pooled-container teardown) ----
    virtual ~CGEffSoundBody();                 // slot 2  0xA768D0 / scalar thunk 0xA76B50

    // ---- slot 5: UpdateSounds (overrides CObjChild::OnTimer; deferred) ----
    // The sound body updates its sounds from the CObjChild timer callback; it installs 0xA73120 there.
    virtual void OnTimer(DWORD dwTimerId);     // slot 5  0xA73120 = UpdateSounds (deferred body)

    // ---- slots 7..29: sound operations. 5 are defined here; the rest are deferred. ----
    virtual void ClearSoundTables();                       // 7  0xA75D80 (deferred: EH)
    virtual void LoadSoundTables();                        // 8  0xA75020 (deferred: EH, 3413B)
    virtual void PlayDispatchedSound();                    // 9  0xA72A70 (deferred: facade)
    virtual void PlayUiSound();                            // 10 0xA72D40 (deferred: facade)
    virtual void PlayNamedDispatchedSound();               // 11 0xA72E40 (deferred: facade)
    virtual void PlayOneShotSound();                       // 12 0xA72FB0 (deferred: facade)
    virtual void PlayLoopingSound();                       // 13 0xA73050 (deferred: facade)
    virtual int  StopNamedSound(int a, int b, int c);      // 14 0xA730E0 (deferred)
    virtual void CreateLoadedSound();                      // 15 0xA67760 (deferred)
    virtual void* SetMasterVolume(int volume);             // 16 0xA73290 DEFINED
    virtual void SetEnvironmentVolume(int volume);         // 17 0xA6E350 (deferred)
    virtual void SetMusicVolume(int volume);               // 18 0xA6B560 (deferred)
    virtual int  StopMusic();                              // 19 0xA768A0 DEFINED
    virtual int  GetMusicPriority();                       // 20 0xA76880 DEFINED
    virtual void SetMusicPriority();                       // 21 0xA76060 (deferred: EH)
    virtual void AppendMusicPriority();                    // 22 0xA76280 (deferred: EH)
    virtual void ClearMusicPriority();                     // 23 0xA6E400 (deferred: EH)
    virtual void* GetPriorityQueue(int index);             // 24 0xA63640 DEFINED
    virtual void AdvanceMusic(int nParam);                 // 25 0xA6B6B0 (deferred; `retn 4`: CGame's queued command 0x1000 passes its lParam)

    virtual void SelectEnvironmentSoundSet();              // 26 0xA732D0 (deferred: EH)
    virtual int  SetEnvironmentVariant(int variant);       // 27 0xA63650 DEFINED
    virtual void ReleaseEnvironmentSounds();               // 28 0xA6E5E0 (deferred)
    virtual void SetSoundPathPrefix();                     // 29 0xA67DD0 (deferred)

public:
    // 0xA76540 whole-object constructor (deferred: 807B, builds the two hashes/cache/vectors).
    CGEffSoundBody();

public:
    // Derived state (object offsets; derived region starts at +0x20). Aggregates without recovered RTTI
    // are raw byte extents of the proven size (no invented classes), per the G14 field table.
    BYTE   m_effectSoundDefs[0x28];   // +0x20 effect definitions, wide-key hash
    BYTE   m_dispatchDescs[0x28];     // +0x48 dispatch descriptors, wide-key hash
    BYTE   m_resourceCache[0x44];     // +0x70 embedded resource cache (RTTI unknown)
    DWORD  m_dwB4;                    // +0xB4 unresolved/untouched
    BYTE   m_oneShotList[0x0C];       // +0xB8 active one-shot sound-pointer list (sentinel+0xBC,count+0xC0)
    int    m_masterVolume;           // +0xC4 master/effect volume (-10000 bypasses play)
    int    m_environmentVolume;      // +0xC8 environment volume
    int    m_musicVolume;            // +0xCC music volume
    BYTE   m_musicPath[0x1C];        // +0xD0 cached current narrow music path (SSO)
    DWORD  m_environmentDef;         // +0xEC borrowed current environment-definition pointer
    int    m_requestedVariant;       // +0xF0 requested environment variant
    int    m_loadedVariant;          // +0xF4 loaded environment variant
    DWORD  m_environmentName;        // +0xF8 borrowed environment name pointer
    int    m_musicHandle;            // +0xFC current music handle/state
    int    m_musicRepeat;            // +0x100 default music repeat counter (-1 = forever)
    int    m_overrideMode;           // +0x104 override mode
    int    m_musicPriority;          // +0x108 current override priority
    int    m_itemIndex;              // +0x10C current item index
    BYTE   m_stringVectors[0x40];    // +0x110 four 0x10-byte narrow-string vectors (priority queue base)
    BYTE   m_soundPathPrefix[0x1C];  // +0x150 narrow sound path prefix (SSO), ends the proven extent
};

// Proven field offsets (whole-object, including the 0x20 inherited prefix). sizeof is NOT asserted:
// G14 proves only a 0x16C minimum extent, exact size/tail is pending.
C_ASSERT(offsetof(CGEffSoundBody, m_effectSoundDefs) == 0x20);
C_ASSERT(offsetof(CGEffSoundBody, m_dispatchDescs)   == 0x48);
C_ASSERT(offsetof(CGEffSoundBody, m_resourceCache)   == 0x70);
C_ASSERT(offsetof(CGEffSoundBody, m_oneShotList)     == 0xB8);
C_ASSERT(offsetof(CGEffSoundBody, m_masterVolume)    == 0xC4);
C_ASSERT(offsetof(CGEffSoundBody, m_musicPath)       == 0xD0);
C_ASSERT(offsetof(CGEffSoundBody, m_environmentDef)  == 0xEC);
C_ASSERT(offsetof(CGEffSoundBody, m_requestedVariant)== 0xF0);
C_ASSERT(offsetof(CGEffSoundBody, m_musicHandle)     == 0xFC);
C_ASSERT(offsetof(CGEffSoundBody, m_musicPriority)   == 0x108);
C_ASSERT(offsetof(CGEffSoundBody, m_stringVectors)   == 0x110);
C_ASSERT(offsetof(CGEffSoundBody, m_soundPathPrefix) == 0x150);
