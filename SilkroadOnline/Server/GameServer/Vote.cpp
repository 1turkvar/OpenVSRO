#include "GameServer/Vote.h"

#include <vector>

#include "BSNet/Msg.h"

namespace
{

// The fields of the game server's CVote that these helpers read.
inline const DWORD* Vote_Field14(const CVote* pVote)
{
    return (const DWORD*)((const BYTE*)pVote + 0x14);
}

inline const std::vector<BYTE>& Vote_Tally(const CVote* pVote)                 // +0x24
{
    return *(const std::vector<BYTE>*)((const BYTE*)pVote + 0x24);
}

inline const std::vector<DWORD>& Vote_Candidates(const CVote* pVote)           // +0x34
{
    return *(const std::vector<DWORD>*)((const BYTE*)pVote + 0x34);
}

} // namespace

void Vote_WriteCandidates(const CVote* pVote, CMsg* pMsg)
{
    pMsg->WriteBytes(Vote_Field14(pVote), 4);
    const std::vector<DWORD>& vecCandidate = Vote_Candidates(pVote);
    const std::vector<BYTE>& vecTally = Vote_Tally(pVote);
    BYTE byCount = (BYTE)vecCandidate.size();
    pMsg->WriteBytes(&byCount, 1);
    for (BYTE i = 0; i < byCount; ++i)
    {
        pMsg->WriteBytes(&vecCandidate.at(i), 4);
        pMsg->WriteBytes(&vecTally.at(i), 1);
    }
}

BOOL Vote_IsCandidate(const CVote* pVote, DWORD dwCharID)
{
    const std::vector<DWORD>& vecCandidate = Vote_Candidates(pVote);
    for (std::vector<DWORD>::const_iterator it = vecCandidate.begin(); it != vecCandidate.end();
         ++it)
    {
        if (dwCharID == *it)
            return TRUE;
    }
    return FALSE;
}
