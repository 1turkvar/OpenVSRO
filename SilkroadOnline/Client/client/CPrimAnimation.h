#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CPrim.h"    // base: CPrim : public IPrim (sizeof 0x38, LString m_name, LVector<int> m_elements)

// Foreign sub-object held by CPrimAnimation at +0x38: the "Animation" class (RTTI .?AVAnimation@@,
// vftable 0x00E0C1B8). Constructed by 0xC00D90, destroyed by 0xC01550, filled from the .ban by 0xC01CA0.
// It is unported, so it is modelled as a typed struct: only the embedded per-bone int vector (its own
// std::vector at +0x40) is reached into by CPrimAnimation::Load; the rest is opaque and owned by Animation.
struct AnimationData
{
    void* vftable;         // +0x00  Animation vftable
    BYTE  _members[0x3C];  // +0x04..+0x3F  two pooled strings + scalar state (opaque, owned by Animation)
    int*  boneFirst;       // +0x40  std::vector<int>::_Myfirst : per-bone source handles read from the file
    int*  boneLast;        // +0x44  _Mylast
    int*  boneEnd;         // +0x48  _Myend (capacity)
};
C_ASSERT(sizeof(AnimationData)              == 0x4C);
C_ASSERT(offsetof(AnimationData, boneFirst) == 0x40);

// One entry of CPrimAnimation's animation-key list (the std::list node value; node = 8-byte links + this
// 16-byte value, matching the 24-byte node freed by the original). The leading pair is the bone handle
// and its sequential index; the trailing 8 bytes are animation fields filled by the insert helper.
struct AnimKeyRef
{
    int boneHandle;    // +0x00  child-primitive handle for this bone/track
    int index;         // +0x04  sequential index within the set
    int _reserved[2];  // +0x08  filled by the insert helper (foreign)
};
C_ASSERT(sizeof(AnimKeyRef) == 16);

// CPrimAnimation (RTTI .?AVCPrimAnimation@@, vftable 0x00E0C1C4) : public CPrim.
//
// Source compiland: "D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\PrimAnimation.cpp".
// The ".ban" animation-set primitive (magic "JMXVBAN 0102"). Beyond the CPrim base it owns an Animation
// sub-object, a second name string, a loaded flag and the animation-key list.
class CPrimAnimation : public CPrim
{
public:
    // 0xC01950: CPrim::CPrim (base) then construct the Animation sub-object, the name string and the key
    // list, set m_formatType = 3 ("JMXVBAN" selector) and clear the loaded flag.
    CPrimAnimation();

    // vtable slot 0 (dtor 0xC01A00; scalar-deleting thunk 0xC01AE0, compiler re-emitted): CPrim's
    // ClearElements, destroy the key list / name string / Animation sub-object, then CPrim::~CPrim.
    virtual ~CPrimAnimation();

    // vtable slot 1 (0xBFF080) — overrides CPrim::OnQueryName: store the source path (base m_name and the
    // local name string), clear the loaded flag, return 1. The actual file read is done by Load().
    virtual int OnQueryName(void* pNamePath, int nContext);

    // 0xC01E20: open the .ban archive named by pPath through pFileManager, validate the header, read the
    // animation data into the Animation sub-object and build the key list (one entry per bone). Idempotent
    // (returns 1 immediately once loaded). Non-virtual. Returns 1 on success, 0 on failure.
    int Load(void* pFileManager, void* pPath);

    // 0xC02050: load the set on first use (from m_name2 through file manager 0); 1 once loaded, 0 when
    // no source path is set or the load fails.
    int IsResourceReady();

    // 0xBFB9F0: the base primitive record (CPrim's slot 3 with no flags).
    BOOL WriteToArchive(CJArchiveFm* pAr)   { return CPrim::WriteToArchive(pAr, 0) != 0; }
    // 0xBFBA10: read it back (CPrim's slot 4, the data not kept).
    BOOL ReadFromArchive(CJArchiveFm* pAr)  { return CPrim::ReadFromArchive(pAr, FALSE) != 0; }

public:
    AnimationData        m_animation;  // +0x38  Animation sub-object (ctor 0xC00D90 / dtor 0xC01550)
    LString              m_name2;      // +0x84  second copy of the source path (set by OnQueryName)
    BYTE                 m_loaded;     // +0xA0  non-zero once Load() has populated the set
    LList<AnimKeyRef>::Type m_animKeys; // +0xA4 per-bone animation-key list
};

C_ASSERT(sizeof(CPrimAnimation)               == 0xB0);
C_ASSERT(offsetof(CPrimAnimation, m_animation) == 0x38);
C_ASSERT(offsetof(CPrimAnimation, m_name2)     == 0x84);
C_ASSERT(offsetof(CPrimAnimation, m_loaded)    == 0xA0);
C_ASSERT(offsetof(CPrimAnimation, m_animKeys)  == 0xA4);
