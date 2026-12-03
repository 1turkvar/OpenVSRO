#pragma once

// TypeID.h: STypeID, the 16-bit item / object type key of the client's data loader (no RTTI;
// name ours after the TypeID columns). The packing is the one of the reference data's TypeID
// (server ServerCommon\RefDataObj.h RefTypeID_Pack): bit 0 CashItem (always 0 here), bit 1
// Bionic, bits 2-4 TypeID1, 5-6 TypeID2, 7-10 TypeID3, 11-15 TypeID4. CStallNetworkData::
// ReadTidGroupMap returns the same key computed inline (Bionic 0).

#include <windows.h>

// STypeID (0x02)
struct STypeID
{
    // sro_client 0x6D5520 (__thiscall, retn 0x14; the out-of-line copy lies in the
    // StallNetworkData.cpp range): the key of the five columns; the data loader 0x952890 builds
    // its map keys with it (Bionic 0 at both call sites). eax: this.
    STypeID(BYTE byBionic, BYTE byTypeID1, BYTE byTypeID2, BYTE byTypeID3, WORD wTypeID4)
    {
        wValue = (WORD)(2 * (byBionic & 1 | 2 * (byTypeID1 & 7 | 8 * (byTypeID2 & 3
            | 4 * ((wTypeID4 << 4) | byTypeID3 & 0xF)))));
    }

    // Field accessors of the packing above.
    bool Bionic() const   { return (wValue & 2) != 0; }
    BYTE GetTID1() const  { return (BYTE)((wValue >> 2) & 7); }
    BYTE GetTID2() const  { return (BYTE)((wValue >> 5) & 3); }
    BYTE GetTID3() const  { return (BYTE)((wValue >> 7) & 0xF); }
    BYTE GetTID4() const  { return (BYTE)((wValue >> 11) & 0x1F); }

    // Out-of-line predicates of the client (__thiscall on the key; names from the index). Each is
    // one Bionic/TypeID1/TypeID2[/TypeID3] test; CIGIDObject::CreateIGIDObjectByType picks the
    // spawned object's class with them.
    // 0x9C1CA0: not bionic, TypeID1 4, TypeID2 1 (CITeleportGate).
    bool IsTypeId_4_1() const { return !Bionic() && GetTID1() == 4 && GetTID2() == 1; }
    // 0x9C1CC0: not bionic, TypeID1 4, TypeID2 2 (CIEventRuntimeObj).
    bool IsTypeId_4_2() const { return !Bionic() && GetTID1() == 4 && GetTID2() == 2; }
    // 0x69A3F0: bionic, TypeID1 1, TypeID2 2, TypeID3 2 (CICNPC).
    bool IsTypeId_Flag1_1_2_2() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 2; }
    // 0x504F20: bionic, TypeID1 1, TypeID2 2, TypeID3 3 (CICCos).
    bool IsTypeId_1_2_3() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 3; }
    // 0x564A60: bionic, TypeID1 1, TypeID2 2, TypeID3 4 (CICGuard).
    bool IsTidItemEquip4() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 4; }
    // 0x52DC00: bionic, TypeID1 1, TypeID2 2, TypeID3 5 (CICATStruct).
    bool IsTeleportPortal() const { return Bionic() && GetTID1() == 1 && GetTID2() == 2 && GetTID3() == 5; }

    WORD        wValue;     // +00
};

C_ASSERT(sizeof(STypeID) == 0x02);
