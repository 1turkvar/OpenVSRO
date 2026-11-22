#include "SR_GameServer/AITactics.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/RefClassFactory.h"

// AIMsg.cpp: AI::CFactoryObj and AI::CAIMsg, the reference counted messages the monsters send
// each other (CGameAI's factory +9C hands them out, AI::CTactics::SetMsg / ProcessMsg read them).

int AI::CFactoryObj::Init()
{
    m_dw04 = 0;
    m_nRefCount = 0;
    m_pFactory = NULL;
    return 0;
}

LONG AI::CFactoryObj::Release()
{
    LONG nRefCount = m_nRefCount;
    if (!nRefCount)
    {
        BSAssertFail();
        return m_nRefCount;
    }
    m_nRefCount = nRefCount - 1;
    if (nRefCount == 1)
    {
        if (!m_pFactory)
        {
            BSAssertFail();
            return m_nRefCount;
        }
        // sub_54CB30: the factory of the messages (the only kind of factory object).
        static_cast<CRefClassFactory<CAIMsg>*>(m_pFactory)->Free(static_cast<CAIMsg*>(this));
        m_pFactory = NULL;
    }
    return m_nRefCount;
}

AI::CAIMsg::CAIMsg()
{
    m_wType = 0;
    m_dwCapacity = 0x100;
    m_nReadPos = 0;
    m_nSize = 0;
    m_bReading = 0;
}

AI::CAIMsg::~CAIMsg()
{
}

int AI::CAIMsg::Reset()
{
    m_nReadPos = 0;
    m_nSize = 0;
    m_bReading = 0;
    return 0;
}
