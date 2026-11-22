#include "SR_GameServer/ZoeZoeRnd.h"

#include <stdlib.h>

// sub_599BE0
CZoeZoeRnd::CZoeZoeRnd()
{
}

// sub_599C40: the source clears the map in the destructor body before the member goes.
CZoeZoeRnd::~CZoeZoeRnd()
{
    m_mapBias.clear();
}

// sub_599CC0 (chance in eax, this and key pushed): the key's bias is the score the roll must not
// exceed for a hit. A new key starts at 2 * chance (- 100 after a hit); every later roll adds the
// chance (- 100 after a hit). The compares are signed.
BOOL CZoeZoeRnd::Roll(int nChance, DWORD dwKey)
{
    if (!nChance)
        return FALSE;
    if (nChance >= 100)
        return TRUE;
    if (nChance < 0)
        nChance = 0;

    int nRoll = rand() % 101;
    std::map<DWORD, int>::iterator it = m_mapBias.find(dwKey);
    if (it == m_mapBias.end())
    {
        if (nRoll <= nChance)
        {
            m_mapBias.insert(std::map<DWORD, int>::value_type(dwKey, 2 * nChance - 100));
            return TRUE;
        }
        m_mapBias.insert(std::map<DWORD, int>::value_type(dwKey, 2 * nChance));
        return FALSE;
    }
    if (nRoll > it->second)
    {
        it->second += nChance;
        return FALSE;
    }
    it->second += nChance - 100;
    return TRUE;
}
