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

    WORD        wValue;     // +00
};

C_ASSERT(sizeof(STypeID) == 0x02);
