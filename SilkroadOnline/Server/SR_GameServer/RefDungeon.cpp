#include "SR_GameServer/RefDungeon.h"

#include "BSLib/BSDebug.h"
#include "BSLib/Util/FStream.h"
#include "SR_GameServer/RefBlock.h"

CRefDungeon::CRefDungeon()
{
    m_wRegionID = 0;
    m_pwFastestCell = NULL;
}

CRefDungeon::~CRefDungeon()
{
}

WORD* CRefDungeon::Create(WORD wRegionID, DWORD dwBlockCount)
{
    m_wRegionID = wRegionID;
    m_vecBlock.resize(dwBlockCount);
    m_pwFastestCell = new WORD[dwBlockCount * dwBlockCount];
    return m_pwFastestCell;
}

void CRefDungeon::Release()
{
    for (DWORD i = 0; i < m_vecBlock.size(); ++i)
    {
        if (!m_vecBlock[i])
            continue;
        m_vecBlock[i]->Release();
        delete m_vecBlock[i];
        m_vecBlock[i] = NULL;
    }
    m_vecBlock.clear();
    if (m_pwFastestCell)
    {
        delete[] m_pwFastestCell;
        m_pwFastestCell = NULL;
    }
    m_wRegionID = 0;
}

int CRefDungeon::Slot03(DWORD /*dw1*/, DWORD /*dw2*/)
{
    return 0;
}

CRefBlock* CRefDungeon::GetBlock(DWORD dwBlockID)
{
    if (dwBlockID < m_vecBlock.size())
        return m_vecBlock[dwBlockID];
    // BUG(GS-1030): the assert checks the opposite condition and never fires here.
    if (dwBlockID < m_vecBlock.size())
        BSAssertFail();
    return NULL;
}

int CRefDungeon::GetFastestCell(DWORD dwCurBlockID, DWORD dwDestBlockID)
{
    DWORD dwCount = (DWORD)m_vecBlock.size();
    if (dwCurBlockID < dwCount && dwDestBlockID < dwCount)
        return m_pwFastestCell[dwCurBlockID + dwDestBlockID * dwCount];
    BSAssertFail();
    return -1;
}

CFStream& operator>>(CFStream& file, CRefDungeon& dungeon)
{
    DWORD dwCount = (DWORD)dungeon.m_vecBlock.size();
    for (DWORD i = 0; i < dwCount; ++i)
    {
        CRefBlock* pBlock = new CRefBlock;
        file >> *pBlock;
        if (i != pBlock->m_dwID)
            BSAssertFail();
        dungeon.m_vecBlock[i] = pBlock;
    }
    file.Read(dungeon.m_pwFastestCell, 2 * dwCount * dwCount);
    return file;
}
