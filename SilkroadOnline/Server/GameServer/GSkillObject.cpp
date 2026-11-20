#include "GameServer/GSkillObject.h"

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/GObjFactory.h"

CChunkAllocatorST<CGSkillObject> CGSkillObject::s_Pool(NULL, 0, 500, "CGSkillObject");

CGSkillObject::CGSkillObject()
{
    m_abyLifeState[0] = 0;
    m_abyLifeState[1] = 0;
    ResetFields();
    m_pLifeState = m_abyLifeState;
}

CGSkillObject::~CGSkillObject()
{
}

void CGSkillObject::ResetFields()
{
    m_dw180 = 0;
    m_dw15C = 0;
    m_dw160 = 0;
    m_dw164 = 0;
    m_dw168 = 0;
    m_abyLifeState[0] = 0;
    m_abyLifeState[1] = 0;
    m_dw174 = 0;
    m_dw178 = 0;
    m_by17C = 0;
}

void CGSkillObject::Reset()
{
    CGObj::Reset();
    ResetFields();
    m_Link.Link();
}

void CGSkillObject::vf213(CGObj** ppObj)
{
    if (!*ppObj)
        return;
    if ((*ppObj)->m_by140)
    {
        (*ppObj)->m_by140 = 0;
        (*ppObj)->Release();
        s_Pool.Free((CGSkillObject*)*ppObj);
        *ppObj = NULL;
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "CGSkillObject");
        BSAssertFail();
        *ppObj = NULL;
    }
}

// sub_48C950 (sub_489DE0, TypeID 5-2): a skill object from the pool, Reset (slot 0) and taken
// (+0x140).
CGObj* GObjPool_New5_2()
{
    CGSkillObject* pObj = CGSkillObject::s_Pool.Alloc();
    pObj->Reset();
    pObj->m_by140 = 1;
    return pObj;
}
