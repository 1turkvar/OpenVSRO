#pragma once

#include <windows.h>

// CEventArg: the base of the arguments the game passes to the event handlers of its objects
// (CGame::RemoveObject builds one on the stack). Only the vtable is set by the constructor
// (sub_411260, inlined in many callers) and the destructor (scalar deleting 0x411270); the
// members of the argument classes are of the event part.
class CEventArg
{
public:
    CEventArg() {}                              // sub_411260
    virtual ~CEventArg() {}                     // 0 (0x411270)
};
