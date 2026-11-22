#pragma once

#include <winsock2.h>
#include <windows.h>

// BoxOffice.h: CWicket (vftable 0xB011E8, 13 slots; ctor sub_601D70, dtor 0x601DF0, chunk 55)
// and CBoxOffice (vftable 0xB01220). The full classes come with a later chunk; declared here
// are the leading fields of CWicket that its leaf functions use.

// The object +8 of a wicket (set by CWicket::vf02 from its first argument). Its type comes with
// the class; only the WORD +8 (the folded getter 0x53BFA0), a game server index, is known.
struct WICKET_TARGET
{
    BYTE        ab00[8];
    WORD        wServerIndex;       // +08
};

C_ASSERT(FIELD_OFFSET(WICKET_TARGET, wServerIndex) == 0x08);

class CWicket
{
public:
    // Slots 0 and 1 (vf00 0x601D30, vector deleting destructor 0x6042B0) give the vftable
    // pointer +0; their signatures and slots 2 .. 12 come with the class.
    virtual void vf00();                                        // 0
    virtual ~CWicket();                                         // 1

    // sub_5ECFB0 (wicket in eax; sub_419900, sub_5F80B0, sub_67A820 ..): the object +8 of the
    // wicket is set and its WORD +8 (the folded getter 0x53BFA0) is the index of this game
    // server (0xC82514).
    BOOL IsOnThisServer() const;                                // 0x5ECFB0

public:
    DWORD                   m_dw04;             // +04 not set by the ctor
    const WICKET_TARGET*    m_pTarget;          // +08 the ctor writes WORD 1 to +8 and +A, then
                                                //     the DWORD 0
    DWORD                   m_dw0C;             // +0C
};

C_ASSERT(FIELD_OFFSET(CWicket, m_pTarget) == 0x08);
