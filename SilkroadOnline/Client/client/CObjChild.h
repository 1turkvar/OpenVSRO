#pragma once

#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LList : the client's pooled (allocator_nonthread) std::list
#include "CObj.h"

// CObjChild (RTTI .?AVCObjChild@@, vftable 0xD949F8, 7 slots). Direct base CObj at +0 (nonvirtual);
// base chain CObjChild(+0) -> CObj(+0), no further base. G31 proves an occupied prefix of 0x20 bytes
// (the list count at +0x1C ends the proven layout at +0x20); no allocation size appears in the
// constructor, so 0x20 is the supported working layout, not an independently proved allocation size.
//
// The vftable overrides CObj's three slots and adds four. Declaration order is slot order:
//   slot 0 GetClassMetadataAddress (override)   slot 4 ReturnMinusOneForArgument
//   slot 1 GetClassMetadataValue   (override)   slot 5 IgnoreArgument (non-SEED body 0x46FD90)
//   slot 2 ~CObjChild / scalar dtor (override)  slot 6 ReturnZeroForArgument
//   slot 3 GetSharedDispatchMetadata
//
// Fields (offsets are relative to the complete object, i.e. include the CObj vptr prefix at +0x00):
//   +0x04/+0x08  previous/next links of an embedded intrusive node that begins at this+4.
//   +0x0C        unresolved node-associated state; the default ctor zeros it, the copy ctor copies it.
//   +0x10        pointer to a head-pointer cell used by embedded-node unlink. Dereferenced as a
//                pointer-to-pointer; not a proven parent pointer.
//   +0x14..+0x1F a 12-byte std::list control block (proxy/head/size). The original drove it through
//                the library intrusive-list thunks (allocate head 0x5CED50, clear 0x571540, copy
//                0x5D24C0); it is now a real pooled LList<SLibraryEntry> member (see m_children). The
//                node is 8 bytes of links + the 0x14 value = 0x1C bytes, exactly the sentinel size the
//                original allocated and freed.
class CObjChild : public CObj
{
public:
    // 0x5D2910 (slot 0): return the fixed metadata address 0x0110F818. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x5D2920 (slot 1): return the global metadata dword at 0x0110F824. No object access.
    virtual int GetClassMetadataValue();
    // 0xB92B80 nondeleting dtor; 0x5D2930 scalar deleting thunk (slot 2). Clears the embedded node
    // and list, frees the list sentinel, restores the CObj vptr; the thunk frees this via MemCacheFree
    // (0xB96130) when its flags bit 0 is set and returns the original this.
    virtual ~CObjChild();
    // 0xB924F0 (slot 3): return the fixed shared dispatch-metadata address 0x00E08E2C. No object access.
    virtual void* GetSharedDispatchMetadata();
    // 0x46FDA0 (slot 4): ignore the argument, return -1.
    virtual int ReturnMinusOneForArgument(void* arg);
    // 0x46FD90 (slot 5, non-SEED body C2 04 00 = `ret 4`): ignore the argument and return nothing.
    // The original leaves EAX untouched (caller residual); a void return emits `ret 4` with no EAX
    // write, the closest faithful match. This is original behavior, not a defect.
    virtual void IgnoreArgument(void* arg);
    // 0x46FD80 (slot 6): ignore the argument, return 0.
    virtual int ReturnZeroForArgument(void* arg);

public:
    // 0xB92C90: install the CObjChild vptr, construct the empty +0x14 list (its control block replaces
    // the original's allocate-head + zero-count), and zero the +0x0C state. Leaves +0x04/+0x08/+0x10
    // uninitialized (exact).
    CObjChild();
    // 0x5D2890: copy ctor. Installs the vptr, shallow-copies the four dwords +0x04..+0x10, then
    // copy-constructs the +0x14 list from the source. See the shallow-link note in the .cpp.
    CObjChild(const CObjChild& src);

    // 0xB93290: walk the +0x14 list for the first node whose +8 word equals pKey and clear bit 1 of
    // its +0x18 byte; return 1 on a match, 0 for a null key or an empty list. Preserves the original
    // non-advancing/diagnostic control flow. BUG(CL-0980).
    int DisableFirstMatchingEntry(void* pKey);

public:
    // The list value (0x14 bytes). A std::list node is 8 bytes of next/prev links followed by this
    // value, so one node is 0x1C bytes -- the exact sentinel size the original allocated at +0x18 and
    // freed (sub_402AE0(.., 0x1C)). DisableFirstMatchingEntry reads pKey (node+8) and byFlags (node+0x18).
    struct SLibraryEntry
    {
        void*         pKey;             // +0x00  matched against the key in DisableFirstMatchingEntry
        unsigned char abReserved[0x0C]; // +0x04  node-associated state, not read by the ported bodies
        unsigned char byFlags;          // +0x10  bit 1 cleared on a match
        unsigned char abPad11[3];       // +0x11  padding to the 0x14 value size
    };

public:
    void* m_nodePrev;      // +0x04
    void* m_nodeNext;      // +0x08
    int   m_dw0C;          // +0x0C
    void* m_pHeadCell;     // +0x10
    // +0x14  owned pooled entry list. std::list over std::allocator_nonthread: under _SECURE_SCL=1 its
    // control block is 12 bytes (proxy + head + size), filling +0x14..+0x1F exactly as the original's
    // intrusive control block (control word / head / count) did.
    LList<SLibraryEntry>::Type m_children;

private:
    CObjChild& operator=(const CObjChild&); // not defined; no assignment reached in the original
};

C_ASSERT(sizeof(CObjChild) == 0x20);
C_ASSERT(offsetof(CObjChild, m_nodePrev)   == 0x04);
C_ASSERT(offsetof(CObjChild, m_nodeNext)   == 0x08);
C_ASSERT(offsetof(CObjChild, m_dw0C)       == 0x0C);
C_ASSERT(offsetof(CObjChild, m_pHeadCell)  == 0x10);
C_ASSERT(offsetof(CObjChild, m_children)   == 0x14);
C_ASSERT(sizeof(CObjChild::SLibraryEntry) == 0x14);
C_ASSERT(offsetof(CObjChild::SLibraryEntry, byFlags) == 0x10);
