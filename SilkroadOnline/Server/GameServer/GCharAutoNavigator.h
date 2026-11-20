#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;

// GCharAutoNavigator.cpp: the auto navigator of a character (CGObjChar +0x1BF4). It walks the
// character to a target until the distance is between the minimum and the maximum range of the
// running automatic command (GCharAutoCommandActor.h); the moves are queued as 0x7021 (0x70C5
// for a player on a vehicle) commands of the character's command source.

// CGCharAutoNavigator (vftable 0xAECD1C, 0x1C bytes)
class CGCharAutoNavigator
{
public:
    // sub_4B02D0 (navigator in eax; the CGObjChar constructor)
    CGCharAutoNavigator();
    // sub_4B0310 (scalar deleting 0x4B02F0): Release.
    virtual ~CGCharAutoNavigator();

    // CGObjChar::SetField_0x4 (0x4B0340; owner in ecx, navigator in eax): 1.
    BOOL SetOwner(CGObjChar* pOwner);
    // sub_4B0320 (navigator in eax; CGObjChar::vf214): every field 0.
    void Release();
    // sub_4B0490 (navigator in ebx; CGObjChar::vf211): one step towards the target every 100 ms.
    void Update();
    // sub_4B03F0 (navigator in eax): a moving owner stops (slot 300 with the move angle), the
    // target is dropped.
    void Stop(BOOL bStopMove);
    // sub_4B0350 (maximum in eax, navigator in ecx; target, minimum pushed): follows the target;
    // FALSE while the owner casts (+0xC44) or without the target.
    BOOL SetTarget(DWORD dwTargetID, WORD wMinRange, WORD wMaxRange);
    // sub_4B0B40 (navigator in eax, minimum in cx, maximum in dx)
    void SetRange(WORD wMinRange, WORD wMaxRange);

private:
    // sub_4B0450 (navigator in edi): the target forgets its chaser, the target ID 0.
    void ClearTarget();
    // sub_4B0B20 (navigator in eax): the target object exists.
    BOOL HasTarget();

public:
    CGObjChar*  m_pOwner;           // +04
    DWORD       m_dwTargetID;       // +08
    WORD        m_wMinRange;        // +0C
    WORD        m_wMaxRange;        // +0E
    BYTE        m_by10;             // +10 only reset
    BYTE        m_pad11[3];         // +11
    DWORD       m_dwLastUpdate;     // +14
    DWORD       m_dwChaserID;       // +18 the game ID of the character that follows this one
};

C_ASSERT(FIELD_OFFSET(CGCharAutoNavigator, m_pOwner) == 0x04);
C_ASSERT(FIELD_OFFSET(CGCharAutoNavigator, m_wMinRange) == 0x0C);
C_ASSERT(FIELD_OFFSET(CGCharAutoNavigator, m_dwChaserID) == 0x18);
C_ASSERT(sizeof(CGCharAutoNavigator) == 0x1C);
