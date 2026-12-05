#pragma once

#include <windows.h>
#include <stddef.h>

class CGScript;
class CScriptCommandBase;

// The execute handler of a script command ("Process_<token>" in CGScript's function table): runs pCommand
// on pScript. -1 stops the script, 2 ends this frame's run after the command, anything else continues.
typedef int (__thiscall* PFN_SCRIPT_PROCESS)(CGScript* pScript, CScriptCommandBase* pCommand);

// CScriptCommandBase (RTTI .?AVCScriptCommandBase@@, vftable 0xD82FA0 with one slot: the virtual
// destructor). The base of the 53 SC_* script commands a CGScript parses from a script line
// (`<seconds> <token> args...`) and queues by time. Its constructor and destructor exist only inlined
// (the emissions 0x503590 / 0x504510 are unreferenced). sizeof 0x0C; the SC_* add their arguments.
class CScriptCommandBase
{
public:
    CScriptCommandBase() : m_pfnProcess(NULL), m_dwTimeMs(0) {}
    virtual ~CScriptCommandBase() {}

    PFN_SCRIPT_PROCESS m_pfnProcess;   // +0x04 the "Process_" handler of the command's token
    DWORD              m_dwTimeMs;     // +0x08 the script time the command runs at (ms)
};

C_ASSERT(offsetof(CScriptCommandBase, m_pfnProcess) == 0x04);
C_ASSERT(offsetof(CScriptCommandBase, m_dwTimeMs)   == 0x08);
C_ASSERT(sizeof(CScriptCommandBase) == 0x0C);
