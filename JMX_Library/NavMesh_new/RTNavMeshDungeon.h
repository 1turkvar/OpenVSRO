#pragma once

#include <winsock2.h>
#include <windows.h>

#include <set>
#include <vector>

#include "NavMesh_new/RTNavMesh.h"

// RTNavMeshDungeon.h: the navigation mesh of a dungeon (CRTNavMeshDungeon, vftable 0xB43594 of
// 6 slots; the IDungeon part +0x14 has the vftable 0xB435B4 of 15 slots). The constructor
// 0x998AD0 (chunk 106) gives the layout below; the slots and most members come with chunk 48.
// The map loader creates the dungeon meshes of the names ending in 'd' (sub_9AA660, chunk 123).

// The dungeon interface (vftable 0xB43554, 15 pure slots; names with chunk 48).
class IDungeon
{
public:
    virtual void Slot00() = 0;                                                  // 0
    virtual void Slot01() = 0;                                                  // 1
    virtual void Slot02() = 0;                                                  // 2
    virtual void Slot03() = 0;                                                  // 3
    virtual void Slot04() = 0;                                                  // 4
    virtual void Slot05() = 0;                                                  // 5
    virtual void Slot06() = 0;                                                  // 6
    virtual void Slot07() = 0;                                                  // 7
    virtual void Slot08() = 0;                                                  // 8
    virtual void Slot09() = 0;                                                  // 9
    virtual void Slot10() = 0;                                                  // 10
    virtual void Slot11() = 0;                                                  // 11
    virtual void Slot12() = 0;                                                  // 12
    virtual void Slot13() = 0;                                                  // 13
    virtual void Slot14() = 0;                                                  // 14
};

class CRTNavMeshDungeon : public CRTNavMesh, public IDungeon
{
public:
    // The dungeon ID of the instance mesh (the "no dungeon" ID).
    enum { DUNGEON_ID_NONE = 0x8001 };

    // sub_998D60 (mesh in eax): sets m_wDungeonID; DUNGEON_ID_NONE also clears m_vec28 and
    // m_set38. eax: (this & 0xFFFF0000) | wDungeonID, or the set's head after the clear; both
    // callers (sub_9AA260, chunk 92, and a chunk 123 loader) ignore it.
    void SetDungeonID(WORD wDungeonID);
    // 0x99EAA0 (mesh in eax, index in edx; IDA j_STL_vector_Xran_300): m_vec7C.at(nIndex) (an
    // index out of range throws out_of_range).
    DWORD GetValue7C(size_t nIndex);

public:
    BYTE                m_ab18[0x10];       // +18
    std::vector<DWORD>  m_vec28;            // +28 element type a guess (4 bytes, no destructor)
    std::set<DWORD>     m_set38;            // +38 key type a guess (trivial nodes)
    BYTE                m_ab44[0x38];       // +44 constructed by sub_99E6F0 (chunk 106)
    std::vector<DWORD>  m_vec7C;            // +7C
    WORD                m_wDungeonID;       // +8C
    WORD                m_w8E;              // +8E
    // +90: constructed by sub_99E6A0 (chunk 106); the size of the class is not known yet.
};

C_ASSERT(FIELD_OFFSET(CRTNavMeshDungeon, m_vec28) == 0x28);
C_ASSERT(FIELD_OFFSET(CRTNavMeshDungeon, m_set38) == 0x38);
C_ASSERT(FIELD_OFFSET(CRTNavMeshDungeon, m_vec7C) == 0x7C);
C_ASSERT(FIELD_OFFSET(CRTNavMeshDungeon, m_wDungeonID) == 0x8C);
