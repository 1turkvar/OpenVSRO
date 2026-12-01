#pragma once

#include <stddef.h>   // offsetof
#include "CGObj.h"

// CGEffSound (RTTI .?AVCGEffSound@@, vftable 0xDE6204, 30 slots). Abstract sound-effect base. Direct
// base CGObj at +0 (nonvirtual); full chain CGEffSound(+0) -> CGObj(+0) -> CObjChild(+0) -> CObj(+0),
// no further base. G37 proves only two seeds, both destructor bodies; CGEffSound adds no instance
// field of its own (no seed reads or writes past the inherited 0x20 prefix), and no constructor seed
// exists in the manifest. Exact allocation size is not proven (RTTI gives no sizeof, no CGEffSound
// alloc/stride), so 0x20 is the supported working layout matching the base; there may be an unproven
// tail. The derived CGEffSoundBody (a separate RTTI class, its own wave) carries the sound state.
//
// The vftable keeps CGObj's slots 0..1 and CObjChild's slots 3..6, overrides only slot 2 (the
// destructor), and adds 23 new pure-virtual slots 7..29:
//   slot 0 GetClassMetadataAddress (inherited CGObj, 0x629F60)
//   slot 1 GetClassMetadataValue   (inherited CGObj, 0x629F70)
//   slot 2 ~CGEffSound / scalar dtor (own override, 0xA634B0 / 0xA634C0)
//   slot 3 GetSharedDispatchMetadata (inherited CObjChild, 0xB924F0)
//   slot 4 ReturnMinusOneForArgument (inherited CObjChild, 0x46FDA0)
//   slot 5 IgnoreArgument            (inherited CObjChild, 0x46FD90)
//   slot 6 ReturnZeroForArgument     (inherited CObjChild, 0x46FD80)
//   slots 7..29  pure virtual sound operations, every entry 0xB436FD = __purecall
// The 23 pure slots carry no recovered signature (RTTI exposes none); CGEffSoundBody supplies their
// overrides. They are declared pure here so the compiler emits __purecall in each slot, matching the
// binary exactly. Their argument lists are unknown and modelled as `()`; argument count does not move
// a slot in the MSVC vftable, so this preserves the slot layout. Recover real signatures from the
// CGEffSoundBody overrides and call sites in that later wave.
class CGEffSound : public CGObj
{
public:
    // 0xA634B0 nondeleting dtor; 0xA634C0 scalar deleting thunk (slot 2 override). The dtor installs
    // the CGEffSound vptr then tail-calls CGObj::~CGObj (base cleanup finally restores the CObj vptr);
    // it adds no CGEffSound cleanup. The thunk frees this via MemCacheFree (0xB96130) when its flags
    // bit 0 is set and returns the original this. EAX is the base-cleanup residue, not normalized.
    virtual ~CGEffSound();

    // slots 7..29: 23 pure-virtual sound operations (every entry is __purecall 0xB436FD in this base).
    // CGEffSoundBody supplies the real overrides; the slot NAMES below are recovered from that override
    // wave (G14) so the derived class can bind by name. Argument lists are still partly unproven and are
    // modelled minimally; argument count does not move a slot in the MSVC vftable, so the slot layout is
    // preserved. Pure here so each slot stays __purecall in the CGEffSound table.
    virtual void ClearSoundTables() = 0;                        // slot 7  (0xA75D80 in CGEffSoundBody)
    virtual void LoadSoundTables() = 0;                         // slot 8  (0xA75020)
    virtual void PlayDispatchedSound() = 0;                     // slot 9  (0xA72A70)
    virtual void PlayUiSound() = 0;                             // slot 10 (0xA72D40)
    virtual void PlayNamedDispatchedSound() = 0;               // slot 11 (0xA72E40)
    virtual void PlayOneShotSound() = 0;                        // slot 12 (0xA72FB0)
    virtual void PlayLoopingSound() = 0;                        // slot 13 (0xA73050)
    virtual int  StopNamedSound(int a, int b, int c) = 0;      // slot 14 (0xA730E0, ret 0xC)
    virtual void CreateLoadedSound() = 0;                       // slot 15 (0xA67760)
    virtual void* SetMasterVolume(int volume) = 0;             // slot 16 (0xA73290)
    virtual void SetEnvironmentVolume(int volume) = 0;         // slot 17 (0xA6E350)
    virtual void SetMusicVolume(int volume) = 0;               // slot 18 (0xA6B560)
    virtual int  StopMusic() = 0;                              // slot 19 (0xA768A0)
    virtual int  GetMusicPriority() = 0;                       // slot 20 (0xA76880)
    virtual void SetMusicPriority() = 0;                        // slot 21 (0xA76060)
    virtual void AppendMusicPriority() = 0;                     // slot 22 (0xA76280)
    virtual void ClearMusicPriority() = 0;                      // slot 23 (0xA6E400)
    virtual void* GetPriorityQueue(int index) = 0;            // slot 24 (0xA63640)
    virtual void AdvanceMusic() = 0;                            // slot 25 (0xA6B6B0)
    virtual void SelectEnvironmentSoundSet() = 0;              // slot 26 (0xA732D0)
    virtual int  SetEnvironmentVariant(int variant) = 0;      // slot 27 (0xA63650)
    virtual void ReleaseEnvironmentSounds() = 0;               // slot 28 (0xA6E5E0)
    virtual void SetSoundPathPrefix() = 0;                     // slot 29 (0xA67DD0)

protected:
    // 0xA63490 (non-SEED supplemental sequence): call CGObj::CGObj at the unchanged receiver, install
    // the CGEffSound vptr, return this. Initializes no CGEffSound storage. It is not one of the two
    // analyzed seeds, so it is left as the compiler-generated default constructor (same shape); it is
    // protected because the class is abstract and only a derived (CGEffSoundBody) ctor runs it.
    CGEffSound() {}
};

// CGEffSound declares no data member of its own, so its size equals the inherited 0x20 prefix.
C_ASSERT(sizeof(CGEffSound) == 0x20);
