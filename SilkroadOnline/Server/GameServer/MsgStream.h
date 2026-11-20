#pragma once

#include <windows.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/ByteStream.h"

class CMsg;
struct GAME_DATA_BUFFER;

// The byte stream of the game server that works on the buffer of another object: a packet
// (the constructor below) or a data buffer such as the one of g_PCDataStream (0xCD3A80, whose
// +14 is the buffer object 0xC66A00). The game server's stream is 0x18 bytes: the source
// object follows the CByteStream part. The positions are those of the packet's buffer, header
// included.
class CMsgStream : public CByteStream
{
public:
    // sub_42C8F0 (stream in edi, packet in esi): the stream reads / writes the packet's buffer
    // (asserts a packet without capacity and takes its buffer anyway).
    explicit CMsgStream(CMsg* pMsg);
    // 0x42F7D0 (inlined at every use): asserts that the stream gave the buffer back.
    ~CMsgStream()
    {
        if (m_pBuffer)
            BSAssertFail();
    }

    // sub_42C820 (packet in eax, stream in esi): the positions go back to the packet (only
    // values from 6 to its capacity), the size of its header follows the write position, and
    // the stream lets everything go.
    void Detach(CMsg* pMsg);

    // sub_4CBDE0 (stream in edi, buffer in esi; CGObjPC::vf391): the stream works on the data
    // buffer (its read position +8, size +C, capacity +10; asserts a buffer without capacity
    // and takes its data anyway).
    void AttachBuffer(GAME_DATA_BUFFER* pBuffer);
    // sub_4CBE20 (buffer in ebx, stream in esi; CGObjPC::vf391, sub_5C8D40): the positions go
    // back to the buffer (a size out of 0 .. capacity - 1 is asserted and stored anyway), and the
    // stream lets everything go.
    void DetachBuffer(GAME_DATA_BUFFER* pBuffer);

public:
    void*   m_pSource;      // +14 the packet / buffer object
};

C_ASSERT(FIELD_OFFSET(CMsgStream, m_pSource) == 0x14);
C_ASSERT(sizeof(CMsgStream) == 0x18);
