#pragma once

#include <windows.h>

#include <vector>

class CMsg;

// The parameters of a game world layer (instance) the shard manager opens: read from the
// request of a game server (0x7C14) or of a schedule job, kept by the layer. The game server
// builds the same block for its trs_sm_gameworldjob.

// ---------------------------------------------------------------------------------------------
// sGameWorldCreateParam (44 bytes): ctor 0x41ada0, dtor 0x4170a0 (SR_GameServer: ctor
// sub_471410, dtor sub_46ED60)

struct sGameWorldCreateParam
{
    sGameWorldCreateParam();

    // sGameWorldCreateParam::CopyAssign (0x65ba00): the fields, then the vector when the source
    // has one. BUG(SM-102): an empty source vector leaves the old one in place.
    void CopyTo(sGameWorldCreateParam& dst) const;
    // sGameWorldCreateParam::ReadFromMsg (0x65d620) / WriteToMsg (0x65b120).
    void ReadFromMsg(CMsg* pMsg);
    void WriteToMsg(CMsg* pMsg) const;

    DWORD               m_dw0;                  // +0
    BYTE                m_b4;                   // +4   1
    DWORD               m_dw8;                  // +8
    BYTE                m_b12;                  // +C
    BYTE                m_b13;                  // +D
    DWORD               m_dwDuration;           // +10  ms until the layer closes
    DWORD               m_dwEmptyRemainTime;    // +14  ms an empty layer stays open
    BYTE                m_b24;                  // +18  not sent
    std::vector<DWORD>  m_vecParam;             // +1C
};

C_ASSERT(FIELD_OFFSET(sGameWorldCreateParam, m_vecParam) == 0x1C);
C_ASSERT(sizeof(sGameWorldCreateParam) == 0x2C);
