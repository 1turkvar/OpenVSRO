#include "client/IRMManager.h"

#include "client/IRMAnimation.h"

// 0xEEDE08 (dynamic initializer 0xD75BC0, atexit 0xD7CB70)
CIRMManager g_IRMManager;

// 0x82BE30
CIRMManager::CIRMManager()
{
}

// 0x82C140
CIRMManager::~CIRMManager()
{
    Clear();
}

// 0x82BE60
BOOL CIRMManager::Clear()
{
    for (LHashMap<LString, CIRMGroup*>::Type::iterator itGroup = m_hashGroup.begin();
         itGroup != m_hashGroup.end(); ++itGroup)
    {
        CIRMGroup* pGroup = itGroup->second;
        for (CIRMGroup::iterator itList = pGroup->begin(); itList != pGroup->end(); ++itList)
        {
            CIRMResourceList* pList = itList->second;
            for (CIRMResourceList::iterator it = pList->begin(); it != pList->end(); ++it)
            {
                SIRMResource* pRes = *it;
                delete pRes->m_pAnimation;
                delete pRes;
            }
            pList->clear();
            delete pList;
        }
        pGroup->clear();
        delete pGroup;
    }
    m_hashGroup.clear();
    return TRUE;
}
