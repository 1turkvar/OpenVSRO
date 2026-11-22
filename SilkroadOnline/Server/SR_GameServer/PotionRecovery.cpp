#include "SR_GameServer/PotionRecovery.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjExtern.h"

POTION_RECOVERY::POTION_RECOVERY(int nTotal)
{
    nAmount = nTotal / 5;
    nTicks = 4;
    if (nAmount <= 0)
        BSAssertFail();
    if (nAmount < 1)
        nAmount = 1;
    else if (nAmount >= 1000000)
        nAmount = 1000000;
}

void CPotionRecovery::Init(CGObjChar* pOwner)
{
    Clear();
    m_pOwner = pOwner;
}

void CPotionRecovery::Clear()
{
    for (int i = 0; i < 2; ++i)
        m_list[i].clear();
}

int CPotionRecovery::GetQueued(int nIndex)
{
    int nSum = 0;
    RecoveryList& list = m_list[nIndex];
    for (RecoveryList::iterator it = list.begin(); it != list.end(); ++it)
        nSum += it->nTicks * it->nAmount;
    return nSum;
}

void CPotionRecovery::Tick()
{
    int nHP = 0;
    int nMP = 0;
    for (int i = 0; i < 2; ++i)
    {
        RecoveryList& list = m_list[i];
        if (!list.size())
            continue;
        POTION_RECOVERY& entry = list.front();
        if (entry.nTicks <= 0)
            BSAssertFail();
        if (i == 0)
            nHP = entry.nAmount;
        else
            nMP = entry.nAmount;
        if (--entry.nTicks <= 0)
            list.erase(list.begin());
    }
    if (nHP > 0 || nMP > 0)
        GObjChar_Recover(m_pOwner, nHP, nMP, 0x20);
}

void CPotionRecovery::Add(BOOL bOverTime, int nHP, int nMP)
{
    CGObj* pOwner = GObj_Cast(m_pOwner);
    if (!bOverTime)
    {
        int nGiveHP = 0;
        int nGiveMP = 0;
        for (int i = 0; i < 2; ++i)
        {
            int nAmount = i ? nMP : nHP;
            if (!nAmount)
                continue;
            int nCur = i ? pOwner->GetCurMP() : pOwner->GetCurHP();
            int nMax = i ? pOwner->GetMaxMP() : pOwner->GetMaxHP();
            int nOver = nCur + nAmount - nMax;
            RecoveryList& list = m_list[i];
            if (nOver > 0)
            {
                list.clear();
            }
            else
            {
                // Keep the entries up to the one that overflows the maximum.
                for (RecoveryList::iterator it = list.begin(); it != list.end(); ++it)
                {
                    nOver += it->nTicks * it->nAmount;
                    if (nOver > 0)
                    {
                        ++it;
                        while (it != list.end())
                            it = list.erase(it);
                        break;
                    }
                }
            }
            if (i == 0)
                nGiveHP = nHP;
            else
                nGiveMP = nMP;
        }
        GObjChar_Recover(m_pOwner, nGiveHP, nGiveMP, 0x20);
        return;
    }

    int nGiveHP = 0;
    int nGiveMP = 0;
    if (nHP > 0)
    {
        int nMaxHP = pOwner->GetMaxHP();
        int nCurHP = pOwner->GetCurHP();
        if (nCurHP + GetQueued(0) <= nMaxHP)
        {
            POTION_RECOVERY entry(nHP);
            nGiveHP = entry.nAmount;
            m_list[0].push_back(entry);
        }
    }
    if (nMP > 0)
    {
        int nMaxMP = pOwner->GetMaxMP();
        int nCurMP = pOwner->GetCurMP();
        // BUG(GS-450): MP is queued only below the maximum, HP up to and at it.
        if (nCurMP + GetQueued(1) < nMaxMP)
        {
            POTION_RECOVERY entry(nMP);
            nGiveMP = entry.nAmount;
            m_list[1].push_back(entry);
        }
    }
    if (nGiveHP > 0 || nGiveMP > 0)
        GObjChar_Recover(m_pOwner, nGiveHP, nGiveMP, 0x20);
}
