#include "CEEGlobalData.h"

#include <stdlib.h>   // free (0xB42C7C) - the mapped values are released with free(), not delete

// 0x0CA8280
CEEGlobalData::CEEGlobalData(CEEParameterRegistry* pRegistry)
    : m_pRegistry(pRegistry)
{
    // The compiler installs the vptr and default-constructs m_mapParam (the original's head-sentinel
    // alloc 0xCA3D00 + size=0). Only the trailing scalar is zeroed here.
    m_field04 = 0;
}

// 0x0CA7A60
CEEGlobalData::~CEEGlobalData()
{
    // Free the mapped values, then m_mapParam's member dtor erases the tree and frees the head
    // sentinel (the inlined recursive erase 0xCA59D0 + pool-free of the 48-byte head).
    FreeAllValues();
}

// 0x0CA5620
void CEEGlobalData::FreeAllValues()
{
    for (LMap<LString, IEEParameter*>::Type::iterator it = m_mapParam.begin();
         it != m_mapParam.end(); ++it)
    {
        // The original releases the value with free(), not delete - preserved exactly.
        free(it->second);
    }
    m_mapParam.clear();
}

// 0x0CA82F0
IEEParameter* CEEGlobalData::GetOrCreate(const LString& name)
{
    // 1. Already built? Return the stored value.
    LMap<LString, IEEParameter*>::Type::iterator it = m_mapParam.find(name);
    if (it != m_mapParam.end())
        return it->second;

    // 2. Otherwise look the name up in the creator registry; miss -> nothing to build.
    CEEParameterRegistry::iterator itCreator = m_pRegistry->find(name);
    if (itCreator == m_pRegistry->end())
        return 0;

    // 3. Build the value through the registered creator and store it under the same name.
    PFN_CreateEEParameter creator = itCreator->second;
    IEEParameter* pParam = creator(0);
    m_mapParam[name] = pParam;
    return pParam;
}
