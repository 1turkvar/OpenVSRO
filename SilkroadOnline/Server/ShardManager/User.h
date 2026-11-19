#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "BSLib/BSDebug.h"

class CMsg;
struct sCharCreateData;

// The login data of a user (376 bytes, CUser + 0x78): filled by the agent's 0x6204 request,
// sent to the game server in 0x7802 (sUserLoginInfo_Write).
struct sUserLoginInfo
{
    // sUserLoginInfo_Init (0x404260): the fields of Reset, the two strings, +0x170 / +0x174.
    sUserLoginInfo();
    // sUserLoginInfo_dtor (0x4048c0)
    ~sUserLoginInfo();
    // sUserLoginInfo_Reset (0x404310): every field except the account ID string and +0x170 /
    // +0x174 / +0x172; the character name is cleared.
    void Reset();

    DWORD       dwJID;              // +000 CUser + 0x78
    DWORD       dwCharID;           // +004 CUser + 0x7C
    WORD        wAgentBodyID;       // +008 CUser + 0x80
    WORD        w00A;               // +00A
    DWORD       dwAgentSessionID;   // +00C CUser + 0x84 session of the agent server
    DWORD       dwClientSessionID;  // +010 CUser + 0x88 the client's session at the agent
    BYTE        b014;               // +014
    BYTE        b015;               // +015
    BYTE        b016;               // +016
    BYTE        b017;               // +017
    DWORD       dw018;              // +018 CUser + 0x90 (logged with the character events)
    BYTE        ab01C[0x110];       // +01C not touched by Init / Reset
    std::string strCharName;        // +12C CUser + 0x1A4
    WORD        wGameServerBodyID;  // +148 CUser + 0x1C0
    WORD        w14A;               // +14A
    DWORD       dwGameServerSession;// +14C CUser + 0x1C4
    DWORD       dw150;              // +150 CUser + 0x1C8
    std::string strAccountID;       // +154 CUser + 0x1CC
    DWORD       dw170;              // +170
    WORD        w174;               // +174
    WORD        w176;               // +176
};

C_ASSERT(FIELD_OFFSET(sUserLoginInfo, strCharName) == 0x12C);
C_ASSERT(FIELD_OFFSET(sUserLoginInfo, wGameServerBodyID) == 0x148);
C_ASSERT(FIELD_OFFSET(sUserLoginInfo, strAccountID) == 0x154);
C_ASSERT(sizeof(sUserLoginInfo) == 376);

// The record of a character slot (the CCharacter's record at +4): the fields read here.
struct CHAR_SLOT_RECORD
{
    BYTE    ab00[0x20];
    DWORD   dwCharID;       // +20
    BYTE    bDeleted;       // +24 deletion pending
    BYTE    ab25[0x93];
    DWORD   dwGuildID;      // +B8
};

C_ASSERT(FIELD_OFFSET(CHAR_SLOT_RECORD, dwGuildID) == 0xB8);

// Provided by the CUser owner (SM_main3): a character of the account.
class CCharacter
{
public:
    void*               m_pVtbl;        // +0 (placeholder for the owner's class)
    CHAR_SLOT_RECORD*   m_pRecord;      // +4

    // CCharacter::ApplyRename (0x42c1a0, owner SM_main3)
    void ApplyRename(const std::string& strName);
};

// User states (LOWORD of CUser::m_dwState); the HIWORD is the step of the login sequence.
enum
{
    USER_STATE_LOBBY        = 0,
    USER_STATE_ENTERING     = 1,
    USER_STATE_IN_GAME      = 2,
    USER_STATE_RESTORING    = 5,

    USER_STEP_PREPARE       = MAKELONG(1, 1),   // 0x7802 sent, waiting for 0xB002
    USER_STEP_ENTER         = MAKELONG(1, 2),   // waiting for 0xB003
    USER_STEP_SWITCH        = MAKELONG(1, 4),   // 0x6207 sent to the agent
    USER_STEP_RESTORE       = MAKELONG(0, 5),   // 0x380E restore posted
};

// A user (account) of the shard (0x270 bytes). The class belongs to the CUser owner
// (SM_main3: ctor, dtor, the character list, the play time); declared here with the members the
// main process uses.
class CUser
{
public:
    // CUser::FindCharacterByName (0x42a2f0)
    CCharacter* FindCharacterByName(const char* pszName);
    // CUser::CreateCharacter (0x429b70)
    BOOL CreateCharacter();
    // CUser::WriteCharList (0x42a3c0)
    void WriteCharList(CMsg* pMsg);
    // CUser::NotifyStartPlayTime_2320 / CUser::SendPlayTime_3122
    void NotifyStartPlayTime();
    BYTE SendPlayTime();
    // Provided by SM_main3 for SM_main2.
    // CUser::RemoveCharacterByID (0x42a460): 1 when the character was removed (its name).
    int RemoveCharacterByID(DWORD dwCharID, std::string& strName);
    // CUser::CancelCharDeletion (0x42a560)
    void CancelCharDeletion(DWORD dwCharID);
    // CUser_AddPendingJob (0x42abc0) / CUser_RemovePendingJob (0x42abd0): the pending
    // transaction list (COverlappedJobProxy at +0x218).
    bool AddPendingJob(DWORD dwJID, WORD wOpcode);
    void RemovePendingJob(WORD wOpcode, DWORD dwJID);

    WORD GetState() const       { return LOWORD(m_dwState); }

public:
    void*               m_pVtbl;            // +000 placeholder for the owner's vtable
    sCharCreateData*    m_pCreateData;      // +004 pending 0x7007 create request
    BYTE                m_PartyInfo[0x60];  // +008 sPartyMemberInfo (SM_social1)
    DWORD               m_dwPartyID;        // +068 (sPartyMemberInfo + 0x60)
    DWORD               m_dwGuildID;        // +06C
    DWORD               m_dwTrainingCampID; // +070
    DWORD               m_dw074;            // +074
    sUserLoginInfo      m_LoginInfo;        // +078
    BYTE                m_GameWorldPos[0x40];   // +1F0 (SM_world: WORD world +1F4)
    DWORD               m_dwStateTime;      // +230
    DWORD               m_dwState;          // +234
    BYTE                ab238[0x0C];        // +238
    DWORD               m_dwCharCount;      // +244
    DWORD               m_dw248;            // +248
    DWORD               m_dw24C;            // +24C
    BYTE                ab250[0x20];        // +250
};

C_ASSERT(FIELD_OFFSET(CUser, m_LoginInfo) == 0x78);
C_ASSERT(FIELD_OFFSET(CUser, m_GameWorldPos) == 0x1F0);
C_ASSERT(FIELD_OFFSET(CUser, m_dwState) == 0x234);
C_ASSERT(FIELD_OFFSET(CUser, m_dwCharCount) == 0x244);
C_ASSERT(FIELD_OFFSET(CUser, m_dw24C) == 0x24C);
C_ASSERT(sizeof(CUser) == 0x270);

inline DWORD User_GetGameWorldID(const CUser* pUser)
{
    return *(const DWORD*)(pUser->m_GameWorldPos + 4);
}
