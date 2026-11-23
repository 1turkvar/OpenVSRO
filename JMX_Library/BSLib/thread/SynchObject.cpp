#include "SynchObject.h"

#include <string.h>

#include "ScriptState.h"

CSynchObject::CSynchObject()
{
    m_hObject = NULL;
}

CSynchObject::~CSynchObject()
{
    if (m_hObject)
    {
        CloseHandle(m_hObject);
        m_hObject = NULL;
    }
}

BOOL CSynchObject::Lock(DWORD dwTimeout)
{
    return WaitForSingleObject(m_hObject, dwTimeout) == WAIT_OBJECT_0;
}

BOOL CSynchObject::Unlock(LONG, LPLONG)
{
    return TRUE;
}

BOOL CSynchObject::IsCriticalSection()
{
    return FALSE;
}

CCriticalSectionBS::CCriticalSectionBS()
{
    InitializeCriticalSection(&m_cs);
}

CCriticalSectionBS::~CCriticalSectionBS()
{
    DeleteCriticalSection(&m_cs);
}

BOOL CCriticalSectionBS::Lock(DWORD)
{
    EnterCriticalSection(&m_cs);
    return TRUE;
}

BOOL CCriticalSectionBS::Unlock()
{
    LeaveCriticalSection(&m_cs);
    return TRUE;
}

BOOL CCriticalSectionBS::IsCriticalSection()
{
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// CScriptState members linked into this object (0x976B70 .. 0x976CC0; the rest of the class is in
// ScriptState.cpp)

// sub_976B70: the pcall is the inlined lua_pcall of DoFile (no arguments, LUA_MULTRET, no
// error function).
bool CScriptState::DoString(const char* pszText)
{
    if (luaL_loadbuffer(m_pMainState, pszText, strlen(pszText), "?") != 0)
        return false;
    return lua_pcall(m_pMainState, 0, LUA_MULTRET, 0) == 0;
}

// sub_976C40
const char* CScriptState::OptString(int nArg)
{
    return luaL_optlstring(m_pMainState, nArg, NULL, NULL);
}

// sub_976C90
double CScriptState::OptNumber(int nArg, double dDefault)
{
    return luaL_optnumber(m_pMainState, nArg, dDefault);
}

// sub_976CC0
void CScriptState::PushNumber(double dValue)
{
    lua_pushnumber(m_pMainState, dValue);
}
