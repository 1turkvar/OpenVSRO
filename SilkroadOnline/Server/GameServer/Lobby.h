#pragma once

#include <winsock2.h>
#include <windows.h>
#include <hash_map>

#include "BSLib/BSDebug.h"
#include "GameServer/MapFind.h"

class CMsg;
class CGObjPC;

// The lobby of the game server (CMainProcess + 0x423B0): the players the shard manager sent
// here (0x7802) until they are in the game world (0x3012) or were logged out.
//
// Provided by GS8 (CLobby 0x437170 ..): the class is laid out here with the members the main
// process uses; GS8 completes it. Find and Detach (sub_4024B0, sub_402510) are of the first
// part.

// One player of the lobby. Provided by GS8; the members are the ones the main process reads.
class CLobbyEntry
{
public:
    virtual ~CLobbyEntry();                     // 0 (deleted by the 0x7804 logout)

    float       m_fElapsed;                     // +004 0 when the character data was sent
    DWORD       m_dwRelayID;                    // +008 the 0x7803 relay, answered by 0x3012
    DWORD       m_dwJID;                        // +00C
    BYTE        m_ab010[0x0C];                  // +010
    DWORD       m_dwAgentSession;               // +01C the client's session on the agent
    BYTE        m_ab020[0x118];                 // +020
    CGObjPC*    m_pPC;                          // +138 the character
    BYTE        m_ab13C[4];                     // +13C
    BYTE        m_byMode;                       // +140 the 0x7802 mode (1 login, 2, 3 ...)
    BYTE        m_ab141[3];                     // +141
    int         m_nState;                       // +144 1 prepared, 2 character data sent
    DWORD       m_dwPartyID;                    // +148 the party of modes 2 and 3
    DWORD       m_dw14C;                        // +14C copied to the player's +0x1CD0
    DWORD       m_dwPrepareTick;                // +150 GetTickCount of the 0x7802
    DWORD       m_dwLastTick;                   // +154 GetTickCount of the last step
};

C_ASSERT(FIELD_OFFSET(CLobbyEntry, m_dwRelayID) == 0x08);
C_ASSERT(FIELD_OFFSET(CLobbyEntry, m_dwAgentSession) == 0x1C);
C_ASSERT(FIELD_OFFSET(CLobbyEntry, m_pPC) == 0x138);
C_ASSERT(FIELD_OFFSET(CLobbyEntry, m_byMode) == 0x140);
C_ASSERT(FIELD_OFFSET(CLobbyEntry, m_nState) == 0x144);
C_ASSERT(FIELD_OFFSET(CLobbyEntry, m_dw14C) == 0x14C);
C_ASSERT(FIELD_OFFSET(CLobbyEntry, m_dwLastTick) == 0x154);

typedef stdext::hash_map<DWORD, CLobbyEntry*> LobbyEntryMap;

class CLobby
{
public:
    CLobby();                                   // CLobby::ctor 0x437170 (GS8)
    virtual ~CLobby();                          // 0 (0x437250, GS8)

    // sub_4024B0: the entry of the JID, NULL when there is none.
    CLobbyEntry* Find(DWORD dwJID)              { return MapFindValue(m_mapEntry, dwJID); }
    // sub_402510: the entry of the JID taken out of the lobby (not deleted), NULL when there is
    // none.
    CLobbyEntry* Detach(DWORD dwJID)            { return MapDetachValue(m_mapEntry, dwJID); }

    // Provided by GS8.
    // sub_4372C0: deletes every entry.
    void Clear();
    // sub_437370: removes and deletes the entry of the JID.
    void Remove(DWORD dwJID);
    // sub_4374C0: the 0x7802 request (the shard manager prepares a player); 0x401 when the
    // entry was made, the error otherwise. *pdwJID gets the JID read from the request.
    WORD OnPrepareUser(CMsg* pMsg, BYTE byMode, DWORD dwRelayID, DWORD* pdwJID);
    // CharDataSavingCompleted: the 0x34B6 answer (the client was reset).
    void OnCharDataSavingCompleted(DWORD dwJID, BOOL bSucceeded);

public:
    DWORD           m_dw04;                     // +04
    LobbyEntryMap   m_mapEntry;                 // +08
};

C_ASSERT(FIELD_OFFSET(CLobby, m_mapEntry) == 0x08);
C_ASSERT(sizeof(CLobby) == 0x30);
