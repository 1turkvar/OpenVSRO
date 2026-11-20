#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/DB/Database.h"

class CInstanceStaticAvatar;

// PCStaticAvatar.cpp: the static avatar of a player (CGObjPC +0x1F20, 8 bytes): the record of
// the _STATICAVATAR table the player owns (CharData.h PCData::m_listStaticAvatar gives it).

struct PC_STATIC_AVATAR
{
    // sub_4A3E40 (holder in eax; CGObjPC::ctor)
    PC_STATIC_AVATAR()
    {
        dwValue = 0;
        pRecord = NULL;
    }

    // sub_4A3E60 (holder in esi; CGObjPC::vf214, and through sub_4A3E50 the ctor / dtor of
    // CGObjPC): the record goes back to its table; without a table it is logged (and kept).
    void Release();
    // sub_4A3EB0 (list in ecx, value in eax, holder in esi; CGObjPC::vf212): takes the first
    // record of the list (asserted non-empty). Always TRUE.
    BOOL Take(CDBRecordList* pList, DWORD dwValue);
    // sub_4A3F00 (holder in eax; sub_4F0F00): Param1 of the record.
    int GetParam() const;
    // sub_4A3F10 (value in ecx, holder in edx; CGItemExpendable::vf307 TypeID4 4, the RefObjID
    // of the item): Param1 becomes dwValue and the update is posted as an AQ_BrutalQuery; on
    // failure Param1 is set back. FALSE on failure.
    BOOL SetParam(DWORD dwValue);

    DWORD                   dwValue;    // +0
    CInstanceStaticAvatar*  pRecord;    // +4
};

C_ASSERT(sizeof(PC_STATIC_AVATAR) == 8);

// The holder in the player (+0x1F20).
inline PC_STATIC_AVATAR* GObjPC_GetStaticAvatar(void* pPC)
{
    return (PC_STATIC_AVATAR*)((BYTE*)pPC + 0x1F20);
}
