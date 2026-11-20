#pragma once

#include <windows.h>

#include "BSLib/BSDebug.h"

// The singleton step of the game server's manager classes (CCmdDispatcher, CFormulae, ...):
// before the vtable of the class is stored the constructor asserts that there is no other
// object and sets the global pointer; the destructor clears it after the members are gone.
// The base has no data and no virtuals, so it adds nothing to the layout.
template <class T, T** ppInstance>
class CGameSingletonT
{
public:
    CGameSingletonT()
    {
        if (*ppInstance)
            BSAssertFail();
        *ppInstance = static_cast<T*>(this);
    }

    ~CGameSingletonT()
    {
        *ppInstance = NULL;
    }
};

// The getters of the singletons (sub_40BAD0 and the others): assert without an object.
template <class T>
inline T* GameSingleton_Get(T* pInstance)
{
    if (!pInstance)
        BSAssertFail();
    return pInstance;
}
