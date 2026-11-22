#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

// NavMeshBuild.h: small helpers of the navigation mesh builder of the map loader (sub_9B6DE0,
// chunk 106). The two record types are elements of the builder's vectors (60 and 140 bytes);
// their other members and real names come with that chunk.

// A 60-byte record of the builder (vector of 0x3C-byte elements; the region manager's
// sub_98D2C0 resizes one, chunk 106). The implicit copy constructor (sub_9931F0) and
// assignment (sub_98D600) copy the members one by one.
struct SNavBuildRecord3C
{
    // sub_9C0050 (record in eax; the default value of the vector's resize sub_98D9C0): clears
    // adw04, by34 and byUsed; byKind, by18 and adw1C are left as they are.
    SNavBuildRecord3C();

    BYTE    byKind;         // +00 0 / 4: free kinds
    DWORD   adw04[5];       // +04
    BYTE    by18;           // +18
    DWORD   adw1C[6];       // +1C
    BYTE    by34;           // +34
    BYTE    ab35[0x03];     // +35
    BYTE    byUsed;         // +38
    BYTE    ab39[0x03];     // +39

    // sub_9B6730 (__thiscall): the kind is 0 or 4 and the record is not used.
    BOOL IsFree() const;
    // sub_9B31E0 (__cdecl; sub_9B5380): the index of the record in the vector (by address);
    // -1 when it is not in it. ax (the binary leaves the full index in eax).
    static short IndexOf(const std::vector<SNavBuildRecord3C>* pVec,
                         const SNavBuildRecord3C* pRecord);
};

C_ASSERT(sizeof(SNavBuildRecord3C) == 0x3C);

// A 140-byte record of the builder (vector of 0x8C-byte elements).
struct SNavBuildRecord8C
{
    BYTE    ab00[0x20];     // +00
    WORD    wLink;          // +20
    BYTE    ab22[0x69];     // +22
    BYTE    byUsed;         // +8B

    // sub_9B6750 (record in eax): +20 and +8B are both 0.
    BOOL IsFree() const;
};

C_ASSERT(sizeof(SNavBuildRecord8C) == 0x8C);

// sub_9B6310 (a0 in ecx, b2 in ebx, a2 in edi, a1 in esi, b0 / b1 pushed): meant as "the two
// triangles have the same corners". See BUG(GS-1970).
BOOL NavBuild_SameCorners(DWORD dwA0, DWORD dwA1, DWORD dwA2, DWORD dwB0, DWORD dwB1,
                          DWORD dwB2);
