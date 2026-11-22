#pragma once

#include <winsock2.h>
#include <windows.h>

#include <map>

// Manager_D6A9B0.h: the manager 0xD6A9B0 (g_pManager_D6A9B0, GameExtern.h; the object 0xD155E8):
// a std::map whose keys go to every player that enters the world. Its name is not known; the
// constructor / destructor bodies are the map's (sub_614B50 / sub_614E60 through the exit thunk
// sub_614BC0), the 0x34BA message handler comes with a later chunk.

class CManager_D6A9B0
{
public:
    // sub_6149E0 (__stdcall; GObjPC_PrepareEnterWorld): the count of the entries with a value
    // (BYTE, asserted above 255), then the key of each into g_PCDataStream. The caller ignores
    // eax.
    void WriteToPCDataStream();

public:
    std::map<DWORD, void*>  m_map;      // +00
};
