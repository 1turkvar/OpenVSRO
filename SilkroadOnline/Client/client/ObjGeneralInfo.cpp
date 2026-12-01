#include "ObjGeneralInfo.h"
#include "BSLib/PoolAlloc.h"   // CPoolAlloc<false>::Deallocate (the unlocked pool, 0x402AE0, sized free)

// Archive helpers (CJArchiveMem-family, ECX = archive; the coverage index lists them as free, their
// owning archive class is a later batch). VC8 forbids __thiscall on a free function, so each is kept as
// a __thiscall function pointer of the exact type recovered from the call-site asm.
typedef void        (__thiscall* FnArEnsureWriteSpace)(SMemArchive* archive);                        // 0x40EEC0
typedef void        (__thiscall* FnArWriteBytes)(SMemArchive* archive, const void* src, unsigned len);// 0x40EE60
typedef void        (__thiscall* FnArCheckReadSpace)(SMemArchive* archive, int shortfall);           // 0x40EBA0
typedef SMemArchive*(__thiscall* FnArReadStringInto)(SMemArchive* archive, SObjNameString* dest);    // 0xA09210
extern FnArEnsureWriteSpace g_pfnArchive_EnsureWriteSpace;
extern FnArWriteBytes       g_pfnArchive_WriteBytes;
extern FnArCheckReadSpace   g_pfnArchive_CheckReadSpace;
extern FnArReadStringInto   g_pfnArchive_ReadStringInto;

extern "C" size_t __cdecl _mbstrlen(const char* s);          // CRT multibyte string length

// 0xBD47C0
ObjGeneralInfo::ObjGeneralInfo()
{
    name.size        = 0;        // this+0x1C
    name.capacity    = 15;       // this+0x20
    name.inlineBuf[0] = 0;       // this+0x0C
    packedType       = 0x0002FFFF;  // this+0x04
    fieldA           = -1;       // this+0x24
    fieldB           = -1;       // this+0x28
}

// 0xBD48E0
ObjGeneralInfo::~ObjGeneralInfo()
{
    if ( name.capacity >= 0x10 )
        CPoolAlloc<false>::Deallocate(name.heapPtr, name.capacity + 1);
    name.capacity    = 15;
    name.size        = 0;
    name.inlineBuf[0] = 0;
}

// 0xBD47F0 (vftable slot 0)
int ObjGeneralInfo::Write(SMemArchive* archive)
{
    const char* nameChars = ( name.capacity < 0x10 ) ? name.inlineBuf : name.heapPtr;

    // packedType
    if ( archive->cursor + 4 > archive->end )
        g_pfnArchive_EnsureWriteSpace(archive);
    *(unsigned*)archive->cursor = packedType;
    archive->cursor += 4;

    // the name: a 4-byte length prefix followed by the characters
    unsigned nameLen = _mbstrlen(nameChars);
    g_pfnArchive_WriteBytes(archive, &nameLen, 4);
    g_pfnArchive_WriteBytes(archive, nameChars, nameLen);

    // fieldA
    if ( archive->cursor + 4 > archive->end )
        g_pfnArchive_EnsureWriteSpace(archive);
    *(unsigned*)archive->cursor = (unsigned)fieldA;
    archive->cursor += 4;

    // fieldB
    if ( archive->cursor + 4 > archive->end )
        g_pfnArchive_EnsureWriteSpace(archive);
    *(unsigned*)archive->cursor = (unsigned)fieldB;
    archive->cursor += 4;

    return 1;
}

// 0xBD8B80 (vftable slot 1)
int ObjGeneralInfo::Read(SMemArchive* archive)
{
    // packedType
    if ( archive->cursor + 4 > archive->end )
        g_pfnArchive_CheckReadSpace(archive, (int)archive->cursor - (int)archive->end + 4);
    packedType = *(unsigned*)archive->cursor;
    archive->cursor += 4;

    // the name (the helper reads it into the embedded string and returns the archive)
    SMemArchive* ar = g_pfnArchive_ReadStringInto(archive, &name);

    // fieldA
    if ( ar->cursor + 4 > ar->end )
        g_pfnArchive_CheckReadSpace(ar, (int)ar->cursor - (int)ar->end + 4);
    fieldA = *(int*)ar->cursor;
    ar->cursor += 4;

    // fieldB
    if ( ar->cursor + 4 > ar->end )
        g_pfnArchive_CheckReadSpace(ar, (int)ar->cursor - (int)ar->end + 4);
    fieldB = *(int*)ar->cursor;
    ar->cursor += 4;

    return 1;
}
