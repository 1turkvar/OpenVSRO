#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

class CMsg;
class CByteStream;
class CGObjPC;

// The packet helpers of the game server. MainProcess_SendToShardManager (sub_430990) is
// declared in GameServerExtern.h and defined in GameNet.cpp.

// sub_430A00 (__cdecl): a new packet of the network engine with the opcode.
CMsg* GameMsg_Alloc(WORD wOpcode);

// A data buffer object (e.g. 0xC66A00, the source of g_PCDataStream): vtable +0, data +4, size
// +C, capacity +10. The owner of the class (the CGObjPC serialisation part) replaces this view.
struct GAME_DATA_BUFFER
{
    void*   pVtbl;          // +00
    BYTE*   pData;          // +04
    DWORD   dw08;           // +08
    int     nSize;          // +0C
    int     nCapacity;      // +10
};

// sub_430A20 (__cdecl): sends the size bytes of the buffer to the player's client in packets of
// the opcode (slots 158 / 159), each filled up to 0x20 bytes below its capacity.
void GObjPC_SendBufferSplit(const GAME_DATA_BUFFER* pBuffer, CGObjPC* pPC, WORD wOpcode);

// sub_436EE0 (string in eax, stream in ecx; CGObjStruct::vf294): WORD length (lstrlenA), then the
// characters; returns the stream.
CByteStream* ByteStream_WriteStdString(CByteStream* pStream, const std::string& str);
