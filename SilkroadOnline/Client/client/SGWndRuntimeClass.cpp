#include "SGWndRuntimeClass.h"

// 0xB94B40
bool SGWndRuntimeClass::IsDerivedFrom(const SGWndRuntimeClass* pClass, const SGWndRuntimeClass* pBase)
{
    for (const SGWndRuntimeClass* pWalk = pClass; pWalk != NULL; pWalk = pWalk->pParent)
    {
        if (pWalk == pBase)
            return true;
    }
    return false;
}
