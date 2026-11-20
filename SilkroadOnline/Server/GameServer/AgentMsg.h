#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"

class CMsg;

// The part of a player's client context that CAgentMsg reads (the context class belongs to a
// later part, which completes it).
struct AGENT_CLIENT_CONTEXT
{
    BYTE    ab00[0x0C];             // +00
    DWORD   dwAgentSession;         // +0C the session of the client's agent server (< 0x800)
    DWORD   dwClientID;             // +10 the client on that agent
};

// CAgentMsg: one packet for many clients, sent once per agent server with the list of its
// clients (CFleaMarket::BroadcastToParticipants, CGameWorld, CGuild::BroadcastToLocalMember,
// ...). Usually a stack object: Reset, AddTargetClient for every client, Send.
class CAgentMsg
{
public:
    enum
    {
        MAX_AGENT_SESSION   = 0x800,
        // Opcodes of the agent server.
        MSG_MULTI_CLIENT    = 0x220A,   // payload, DWORD client[n], WORD n, WORD opcode
        MSG_CLIENT_LIST     = 0x220E,   // payload, for the clients of the 0x220F lists before
        MSG_CLIENT_LIST_ADD = 0x220F,   // WORD opcode, WORD n, DWORD client[n] (n <= 1019)
        MAX_LIST_CHUNK      = 1019,
        // A 0x220A message stays below this size; bigger ones go as lists.
        MAX_MULTI_SIZE      = 4076,
    };

    // sub_4718C0 (__stdcall; the static object 0xCC4CB0 of FleaMarket.cpp): every list
    // reserves 1000 clients.
    CAgentMsg();
    // sub_471960 (__stdcall): the lists.
    ~CAgentMsg() {}

    // sub_405420
    void Reset()                                { m_nUsedSessions = 0; }
    // sub_405430: adds the client to the list of its agent server.
    void AddTargetClient(const AGENT_CLIENT_CONTEXT* pContext);
    // sub_4054D0: sends the packet to every agent server with clients and empties the lists.
    void Send(CMsg* pMsg);

public:
    DWORD               m_adwUsedSession[MAX_AGENT_SESSION];    // +0000 sessions with clients
    std::vector<DWORD>  m_avecClient[MAX_AGENT_SESSION];        // +2000 by agent session
    int                 m_nUsedSessions;                        // +A000
};

C_ASSERT(FIELD_OFFSET(CAgentMsg, m_avecClient) == 0x2000);
C_ASSERT(FIELD_OFFSET(CAgentMsg, m_nUsedSessions) == 0xA000);
