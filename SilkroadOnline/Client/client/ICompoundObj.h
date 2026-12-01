#pragma once

#include <windows.h>

// ICompoundObj (RTTI .?AVICompoundObj@@, type descriptor 0xED9978, vftable 0xE0D25C). Abstract root
// interface with NO base class (hierarchy 0xE31398 lists only itself; no CObj/CObjChild base). It is
// the direct base of CCompoundObj (and CCompBldg / CCompSimple), each at displacement 0; those remain
// their own owner units and their fields are NOT interface fields. G36 proves only the +0 vptr; exact
// object size is unresolved (RTTI gives no sizeof, no alloc/stride), so the 4-byte vptr-only layout is
// the working hypothesis and there may be an unproven tail.
//
// The vftable has 67 slots (0xE0D25C..0xE0D364), in this exact order:
//   slot 0              scalar deleting destructor (own, 0xC26DD0; nondeleting body 0xC26DC0)
//   slots 1..58         __purecall (0xB436FD) — 58 pure-virtual operations
//   slot 59 (+0xEC)     ReturnZeroForRequestA (own, 0xC1FBB0)
//   slot 60 (+0xF0)     ReturnZeroForRequestB (own, 0xC1FBC0)
//   slot 61 (+0xF4)     ReturnZeroForRequestC (own, 0xC1FBD0)
//   slots 62..66        __purecall (0xB436FD) — 5 more pure-virtual operations
// The 63 pure slots carry no recovered signature (RTTI exposes none); the CCompoundObj/CCompBldg/
// CCompSimple override waves supply them. They are declared pure here so the compiler emits __purecall
// in each slot, matching the binary exactly. Argument lists are unknown and modelled as `()`; argument
// count does not move a slot in the MSVC vftable, so this preserves slot layout. (Thirteen of these
// slots - 4,5,6,8,16,20,21,25,28,53,57,58,66 - now carry the real signature recovered from the
// CCompoundObj override wave; they stay pure `=0` here, so ICompoundObj's own vftable is unchanged.)
// The standalone
// constructor 0xC25390 is dead (no recorded callers, not a vtable entry) and is NOT ported; the
// compiler-generated default constructor installs the same vptr.
class ICompoundObj
{
public:
    // slot 0. Nondeleting dtor 0xC26DC0: store vftable 0xE0D25C to [this]; ret. It resets the vptr
    // only (no free, no base/member teardown) and leaves EAX untouched (its incoming machine value).
    // The compiler-emitted scalar deleting thunk 0xC26DD0 (slot 0, 31 bytes) tests bit 0 of its flags
    // word and calls CRT free (j__free 0xB42C7C) when set, returning the original this.
    virtual ~ICompoundObj();

    // slots 1..58: 58 pure-virtual operations (every entry is __purecall 0xB436FD). Signatures
    // unknown; defer to the CCompoundObj/CCompBldg/CCompSimple override waves. Pure so each slot
    // stays __purecall.
    virtual void PureVFunc01() = 0;
    virtual void PureVFunc02() = 0;
    virtual void PureVFunc03() = 0;
    virtual void* GetBounds() = 0;
    virtual int SetPackedOpacity(unsigned char opacity) = 0;
    virtual void* GetTransform() = 0;
    virtual void PureVFunc07() = 0;
    virtual float GetAnimationSpeed() = 0;
    virtual void PureVFunc09() = 0;
    virtual void PureVFunc10() = 0;
    virtual void PureVFunc11() = 0;
    virtual void PureVFunc12() = 0;
    virtual void PureVFunc13() = 0;
    virtual void PureVFunc14() = 0;
    virtual void PureVFunc15() = 0;
    virtual void SetPrimaryFlag(int enable) = 0;
    virtual void PureVFunc17() = 0;
    virtual void PureVFunc18() = 0;
    virtual void PureVFunc19() = 0;
    virtual float* GetPosition(float* out) = 0;
    virtual void SetColorComponents(float red, float green, float blue) = 0;
    virtual void PureVFunc22() = 0;
    virtual void PureVFunc23() = 0;
    virtual void PureVFunc24() = 0;
    virtual int SetAuxiliaryValue(int value) = 0;
    virtual void PureVFunc26() = 0;
    virtual void PureVFunc27() = 0;
    virtual int GetAttachedOperationIndex(void* entry) = 0;
    virtual void PureVFunc29() = 0;
    virtual void PureVFunc30() = 0;
    virtual void PureVFunc31() = 0;
    virtual void PureVFunc32() = 0;
    virtual void PureVFunc33() = 0;
    virtual void PureVFunc34() = 0;
    virtual void PureVFunc35() = 0;
    virtual void PureVFunc36() = 0;
    virtual void PureVFunc37() = 0;
    virtual void PureVFunc38() = 0;
    virtual void PureVFunc39() = 0;
    virtual void PureVFunc40() = 0;
    virtual void PureVFunc41() = 0;
    virtual void PureVFunc42() = 0;
    virtual void PureVFunc43() = 0;
    virtual void PureVFunc44() = 0;
    virtual void PureVFunc45() = 0;
    virtual void PureVFunc46() = 0;
    virtual void PureVFunc47() = 0;
    virtual void PureVFunc48() = 0;
    virtual void PureVFunc49() = 0;
    virtual void PureVFunc50() = 0;
    virtual void PureVFunc51() = 0;
    virtual void PureVFunc52() = 0;
    virtual float GetYaw() = 0;
    virtual void PureVFunc54() = 0;
    virtual void PureVFunc55() = 0;
    virtual void PureVFunc56() = 0;
    virtual char GetBehaviorByte() = 0;
    virtual char SetBehaviorByte(char value) = 0;

    // slot 59 (+0xEC). 0xC1FBB0: bytes 33 C0 C2 04 00 = xor eax,eax; ret 4. Returns 0 and ignores its
    // one opaque 32-bit argument; ECX/object unused. Spelled __thiscall(int) with one stack word.
    virtual int ReturnZeroForRequestA(void* request);
    // slot 60 (+0xF0). 0xC1FBC0: identical bytes; a distinct interface operation, kept a distinct slot.
    virtual int ReturnZeroForRequestB(void* request);
    // slot 61 (+0xF4). 0xC1FBD0: identical bytes; a distinct interface operation, kept a distinct slot.
    virtual int ReturnZeroForRequestC(void* request);

    // slots 62..66: 5 more pure-virtual operations (__purecall 0xB436FD). Signatures unknown.
    virtual void PureVFunc62() = 0;
    virtual void PureVFunc63() = 0;
    virtual void PureVFunc64() = 0;
    virtual void PureVFunc65() = 0;
    virtual int GetAfterimageFlag() = 0;
};

// Only the +0 vptr is proven (G36); exact sizeof is unresolved. 4 (vptr-only) is the working
// hypothesis, consistent with the other abstract roots.
C_ASSERT(sizeof(ICompoundObj) == 4);
