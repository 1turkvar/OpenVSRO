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

    // slots 7..29: 23 pure-virtual sound operations (every entry is __purecall 0xB436FD). Signatures
    // unknown; defer to the CGEffSoundBody override wave. Pure so each slot stays __purecall.
    virtual void SoundVFunc07() = 0;
    virtual void SoundVFunc08() = 0;
    virtual void SoundVFunc09() = 0;
    virtual void SoundVFunc10() = 0;
    virtual void SoundVFunc11() = 0;
    virtual void SoundVFunc12() = 0;
    virtual void SoundVFunc13() = 0;
    virtual void SoundVFunc14() = 0;
    virtual void SoundVFunc15() = 0;
    virtual void SoundVFunc16() = 0;
    virtual void SoundVFunc17() = 0;
    virtual void SoundVFunc18() = 0;
    virtual void SoundVFunc19() = 0;
    virtual void SoundVFunc20() = 0;
    virtual void SoundVFunc21() = 0;
    virtual void SoundVFunc22() = 0;
    virtual void SoundVFunc23() = 0;
    virtual void SoundVFunc24() = 0;
    virtual void SoundVFunc25() = 0;
    virtual void SoundVFunc26() = 0;
    virtual void SoundVFunc27() = 0;
    virtual void SoundVFunc28() = 0;
    virtual void SoundVFunc29() = 0;

protected:
    // 0xA63490 (non-SEED supplemental sequence): call CGObj::CGObj at the unchanged receiver, install
    // the CGEffSound vptr, return this. Initializes no CGEffSound storage. It is not one of the two
    // analyzed seeds, so it is left as the compiler-generated default constructor (same shape); it is
    // protected because the class is abstract and only a derived (CGEffSoundBody) ctor runs it.
    CGEffSound() {}
};

// CGEffSound declares no data member of its own, so its size equals the inherited 0x20 prefix.
C_ASSERT(sizeof(CGEffSound) == 0x20);
