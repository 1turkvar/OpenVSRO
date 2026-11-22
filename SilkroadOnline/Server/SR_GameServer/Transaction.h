#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "BSNet/Session.h"
#include "ServerCommon/GameWorldCommon.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/PartyInfo.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "SR_GameServer/GObj.h"

// The transactions of the game server: a request that waits for an answer, either of a player
// (trs_wait_response: the 0x3080 question to the client of the target) or of the shard manager
// (trs_sm_*: the party, training camp, guild, messenger and game world requests 0x7866,
// 0x7C80, 0x78F7, 0x7B06 and 0x7C14). COverlappedJobMgr (OverlappedJobMgr.h) registers a
// transaction under the ID of its owner, starts it (Request, then Lock), passes the answer
// (OnSuccess or OnFailure, then Unlock) and deletes it. The query type selects what the request
// carries and which manager gets the answer.
//
// The classes differ from SR_ShardManager's transaction / trs_*_job (SR_ShardManager\Transaction.h:
// pooled jobs with a participant list); only the request data blocks are shared (ServerCommon).

class CGObjChar;
class CGObjPC;
class CGuild;
class CPartyManager;
class CGuildManager;
class CTrainingCampManager;
class CGameWorldMgr;
class CManager_D6A998;
struct RefSkill;

class transaction;

// The transactions are linked in CClassLink<transaction> (0xC66910 .. 0xC66924) only when the
// auto link flag is set, which nothing does (see GS-312); its Unlink asserts an empty list.
template <>
struct CClassLinkTraits<transaction>
{
    enum { bAssertHead = 1 };
};

// ---------------------------------------------------------------------------------------------
// transaction (vftable 0xAE64DC, 0x24 bytes)

class transaction
{
public:
    // sub_46C6C0: the link (CClassLink_transaction, vftable 0xAE6504), 30 seconds timeout.
    transaction(DWORD dwOwnerID, WORD wOpcode);
    // sub_46C560 (deleting vf00 0x46C5E0)
    virtual ~transaction();                                                     // 0

    // vf01 (0x46C780): the owner, when it is still a player with the ID, is disconnected.
    virtual void OnTimeout();                                                   // 1
    // The answer of the shard manager / the player (result byte 1).
    virtual void OnSuccess(CMsg* pMsg) = 0;                                     // 2
    // vf03 (0x46C750): the error 0x1811 to the owner (the error code is not used).
    virtual void OnFailure(WORD wError);                                        // 3
    // Sends the request; 1 when it was sent (then Lock).
    virtual int Request() = 0;                                                  // 4
    // vf05 (0x46C7D0): the object with the owner ID.
    virtual CGObjChar* GetOwner();                                              // 5
    virtual void Lock() = 0;                                                    // 6
    virtual void Unlock() = 0;                                                  // 7
    // vf08 (0x46C5C0): "unknown".
    virtual void Dump();                                                        // 8

    static transaction* FromLink(CClassLink<transaction>* pLink)
    {
        return (transaction*)((BYTE*)pLink - 4);
    }

public:
    CClassLink<transaction> m_Link;         // +04
    WORD                    m_wOpcode;      // +14 the answer opcode (0xB866 ...)
    DWORD                   m_dwOwnerID;    // +18 the key of the job manager
    float                   m_fTimeout;     // +1C seconds
    float                   m_fElapsed;     // +20
};

C_ASSERT(FIELD_OFFSET(transaction, m_Link) == 0x04);
C_ASSERT(FIELD_OFFSET(transaction, m_wOpcode) == 0x14);
C_ASSERT(FIELD_OFFSET(transaction, m_dwOwnerID) == 0x18);
C_ASSERT(FIELD_OFFSET(transaction, m_fElapsed) == 0x20);
C_ASSERT(sizeof(transaction) == 0x24);

// ---------------------------------------------------------------------------------------------
// trs_wait_response (vftable 0xAE650C, 0x54 bytes): the question to the target player (0x3080)
// and the base of the trs_sm_* jobs. Query types: 1 trade, 2 / 3 party, 4 / 8 resurrection,
// 5 / 6 / 10 guild, 7 game world, 9 training camp.

class trs_wait_response : public transaction
{
public:
    // trs_wait_response::ctor (0x46C7E0; owner ID in ecx)
    trs_wait_response(DWORD dwOwnerID, WORD wOpcode);

    // vf01 (0x46CE20): Fail with the timeout error of the query type.
    virtual void OnTimeout();                                                   // 1
    // vf02 (0x46CB30): the answer byte of the target to the manager of the query type.
    virtual void OnSuccess(CMsg* pMsg);                                         // 2
    // vf03 (0x46CEA0)
    virtual void OnFailure(WORD wError);                                        // 3
    // vf04 (0x46C8E0): the 0x3080 question to the target (+30); 0 without the target.
    virtual int Request();                                                      // 4
    virtual void Lock() {}                                                      // 6 nullsub_1
    virtual void Unlock() {}                                                    // 7 nullsub_1
    // vf08 (0x46C600)
    virtual void Dump();                                                        // 8

    // sub_46CEC0 (error in bl, job in esi): the failure to the manager of the query type.
    void Fail(WORD wError);

public:
    DWORD           m_dwSubjectID;      // +24 trade / party / guild ID of the request
    BYTE            m_byQueryType;      // +28 0xFF until set
    DWORD           m_dwRequester;      // +2C
    DWORD           m_dwTarget;         // +30
    DWORD           m_dwParam1;         // +34 a value, a string or an object by query type
    DWORD           m_dwParam2;         // +38
    DWORD           m_dwParam3;         // +3C
    DWORD           m_dwParam4;         // +40 not set by the constructor
    DWORD           m_dwParam5;         // +44 not set by the constructor
    sGuildJobData   m_GuildJob;         // +48
};

C_ASSERT(FIELD_OFFSET(trs_wait_response, m_dwSubjectID) == 0x24);
C_ASSERT(FIELD_OFFSET(trs_wait_response, m_byQueryType) == 0x28);
C_ASSERT(FIELD_OFFSET(trs_wait_response, m_dwTarget) == 0x30);
C_ASSERT(FIELD_OFFSET(trs_wait_response, m_dwParam4) == 0x40);
C_ASSERT(FIELD_OFFSET(trs_wait_response, m_GuildJob) == 0x48);
C_ASSERT(sizeof(trs_wait_response) == 0x54);

// GameServerExtern.h / GameWorldExtern.h
CGObjPC* Game_FindPCByJID(DWORD dwJID);
void GObjPC_SendError(CGObjPC* pPC, WORD wOpcode, WORD wError);

// The failure answers of the guild and training camp jobs (the helpers of their managers'
// failure handlers sub_5CC8D0 / sub_5E0FA0, job in a register): the requester (+2C, a JID) gets
// the error under the answer opcode when he is still online. One function per opcode in the
// binary; every caller ignores eax (the result of sub_4E7250 or the NULL player).
template <WORD wOpcode>
void WaitResponse_SendError(trs_wait_response* pJob, WORD wError)
{
    CGObjPC* pPC = Game_FindPCByJID(pJob->m_dwRequester);
    if (pPC)
        GObjPC_SendError(pPC, wOpcode, wError);
}

// The same with the opcode chosen by the second parameter (+38): wOpcode1 when it is 1.
template <WORD wOpcode1, WORD wOpcodeOther>
void WaitResponse_SendErrorByParam2(trs_wait_response* pJob, WORD wError)
{
    CGObjPC* pPC = Game_FindPCByJID(pJob->m_dwRequester);
    if (pPC)
    {
        WORD wOpcode = wOpcode1;
        if (pJob->m_dwParam2 != 1)
            wOpcode = wOpcodeOther;
        GObjPC_SendError(pPC, wOpcode, wError);
    }
}

// ---------------------------------------------------------------------------------------------
// The jobs to the shard manager. Each packet: opcode, BYTE query type, DWORD owner ID, the data
// of the query type; it goes to the shard manager (MainProcess_SendToShardManager) and the job
// answers 1, also for an unknown query type (asserted).

// trs_sm_partyjob (vftable 0xAE6534, 0x1114 bytes): 0x7866 / answer 0xB866. Query types 0, 2,
// 10 .. 13.
class trs_sm_partyjob : public trs_wait_response
{
public:
    // trs_sm_partyjob::ctor (0x46CF50; owner ID in ecx)
    explicit trs_sm_partyjob(DWORD dwOwnerID);
    // trs_sm_partyjob::dtor (0x46D080, deleting vf00 0x46CFF0): query type 0 deletes the two
    // members (+38 / +3C).
    virtual ~trs_sm_partyjob();                                                 // 0

    virtual void OnTimeout();                                                   // 1 (0x46D730)
    virtual void OnSuccess(CMsg* pMsg);                                         // 2 (0x46D3A0)
    virtual void OnFailure(WORD wError);                                        // 3 (0x46D750)
    virtual int Request();                                                      // 4 (0x46D4B0)
    virtual void Lock();                                                        // 6 (0x46D1A0)
    virtual void Unlock();                                                      // 7 (0x46D260)
    virtual void Dump();                                                        // 8 (0x46C620)

public:
    sPartyMatchEntryData    m_Entry;    // +54
    CMsg                    m_Msg;      // +7C the answer of query type 13
    std::string             m_strText;  // +10F8
};

C_ASSERT(FIELD_OFFSET(trs_sm_partyjob, m_Entry) == 0x54);
C_ASSERT(FIELD_OFFSET(trs_sm_partyjob, m_Msg) == 0x7C);
C_ASSERT(FIELD_OFFSET(trs_sm_partyjob, m_strText) == 0x10F8);
C_ASSERT(sizeof(trs_sm_partyjob) == 0x1114);

// trs_sm_trainingcampjob (vftable 0xAE655C, 0x1114 bytes): 0x7C80 / answer 0xBC80. Query types
// 0 .. 4, 7, 16 .. 19.
class trs_sm_trainingcampjob : public trs_wait_response
{
public:
    // trs_sm_trainingcampjob::ctor (0x46D770; owner ID in ecx)
    explicit trs_sm_trainingcampjob(DWORD dwOwnerID);
    // trs_sm_trainingcampjob::dtor (0x46D8A0, deleting vf00 0x46D810)
    virtual ~trs_sm_trainingcampjob();                                          // 0

    virtual void OnTimeout();                                                   // 1 (0x46DCF0)
    virtual void OnSuccess(CMsg* pMsg);                                         // 2 (0x46D960)
    virtual void OnFailure(WORD wError);                                        // 3 (0x46DD10)
    virtual int Request();                                                      // 4 (0x46DA50)
    virtual void Lock();                                                        // 6 (0x46DD30)
    virtual void Unlock();                                                      // 7 (0x46DDE0)
    virtual void Dump();                                                        // 8 (0x46C640)

public:
    TrainingCampRegInfo     m_RegInfo;  // +54
    CMsg                    m_Msg;      // +7C the answer of query type 19
    std::string             m_strText;  // +10F8
};

C_ASSERT(FIELD_OFFSET(trs_sm_trainingcampjob, m_RegInfo) == 0x54);
C_ASSERT(FIELD_OFFSET(trs_sm_trainingcampjob, m_Msg) == 0x7C);
C_ASSERT(sizeof(trs_sm_trainingcampjob) == 0x1114);

// trs_sm_guildjob (vftable 0xAE6584, 0x198 bytes): 0x78F7 / answer 0xB8F7. Query types 0 .. 3,
// 9 .. 11, 16, 17, 19 .. 21, 30, 33, 36 .. 44, 46, 50.
class trs_sm_guildjob : public trs_wait_response
{
public:
    // trs_sm_guildjob::ctor (0x46DF10; owner ID in ecx)
    explicit trs_sm_guildjob(DWORD dwOwnerID);
    // trs_sm_guildjob::dtor (0x46DFE0, deleting vf00 0x46DFC0)
    virtual ~trs_sm_guildjob();                                                 // 0

    virtual void OnTimeout();                                                   // 1 (0x46E7E0)
    virtual void OnSuccess(CMsg* pMsg);                                         // 2 (0x46E090)
    virtual void OnFailure(WORD wError);                                        // 3 (0x46E800)
    virtual int Request();                                                      // 4 (0x46E2B0)
    virtual void Lock();                                                        // 6 (0x46E0E0)
    virtual void Unlock();                                                      // 7 (0x46E160)
    virtual void Dump();                                                        // 8 (0x46C660)

public:
    std::string     m_strName;          // +54 the guild name of query type 0
    std::string     m_strText;          // +70 the text of query type 37
    BYTE            m_abData[0x100];    // +8C the block of query types 38 / 40
    sGuildJobData   m_WarData;          // +18C query type 50
};

C_ASSERT(FIELD_OFFSET(trs_sm_guildjob, m_strName) == 0x54);
C_ASSERT(FIELD_OFFSET(trs_sm_guildjob, m_strText) == 0x70);
C_ASSERT(FIELD_OFFSET(trs_sm_guildjob, m_abData) == 0x8C);
C_ASSERT(FIELD_OFFSET(trs_sm_guildjob, m_WarData) == 0x18C);
C_ASSERT(sizeof(trs_sm_guildjob) == 0x198);

// trs_sm_messengerjob (vftable 0xAE65AC, 0x9C bytes): 0x7B06 / answer 0xBB06. Query types 2, 3,
// 7.
class trs_sm_messengerjob : public trs_wait_response
{
public:
    // trs_sm_messengerjob::ctor (0x46E820; owner ID in ecx)
    explicit trs_sm_messengerjob(DWORD dwOwnerID);
    // sub_46E8E0 (deleting vf00 0x46E8C0)
    virtual ~trs_sm_messengerjob();                                             // 0

    virtual void OnTimeout();                                                   // 1 (0x46EC90)
    virtual void OnSuccess(CMsg* pMsg);                                         // 2 (0x46E9E0)
    virtual void OnFailure(WORD wError);                                        // 3 (0x46ECB0)
    virtual int Request();                                                      // 4 (0x46EA30)
    // vf06 / vf07 (both 0x46EA10): only the query type check.
    virtual void Lock();                                                        // 6
    virtual void Unlock();                                                      // 7
    // vf08: trs_wait_response's (0x46C600).

public:
    std::string                 m_strTo;        // +54
    std::string                 m_strText;      // +70
    std::vector<std::string>    m_vecName;      // +8C the names of query type 7
};

C_ASSERT(FIELD_OFFSET(trs_sm_messengerjob, m_strTo) == 0x54);
C_ASSERT(FIELD_OFFSET(trs_sm_messengerjob, m_strText) == 0x70);
C_ASSERT(FIELD_OFFSET(trs_sm_messengerjob, m_vecName) == 0x8C);
C_ASSERT(sizeof(trs_sm_messengerjob) == 0x9C);

// trs_sm_gameworldjob (vftable 0xAE65D4, 0x80 bytes): 0x7C14 / answer 0xBC14. Query type 1.
class trs_sm_gameworldjob : public trs_wait_response
{
public:
    // trs_sm_gameworldjob::ctor (0x46ECD0; owner ID in ecx)
    explicit trs_sm_gameworldjob(DWORD dwOwnerID);
    // sub_46EDD0 (deleting vf00 0x46ED40)
    virtual ~trs_sm_gameworldjob();                                             // 0

    virtual void OnTimeout();                                                   // 1 (0x46EF20)
    virtual void OnSuccess(CMsg* pMsg);                                         // 2 (0x46EE40)
    virtual void OnFailure(WORD wError);                                        // 3 (0x46EF40)
    virtual int Request();                                                      // 4 (0x46EE70)
    virtual void Lock();                                                        // 6 (0x46EF60)
    virtual void Unlock();                                                      // 7 (0x46EFA0)
    virtual void Dump();                                                        // 8 (0x46C680)

public:
    sGameWorldCreateParam   m_Param;    // +54 a copy of the parameters (+38) at the request
};

C_ASSERT(FIELD_OFFSET(trs_sm_gameworldjob, m_Param) == 0x54);
C_ASSERT(sizeof(trs_sm_gameworldjob) == 0x80);

// sub_46F530 (__stdcall): a new 0x7C00 packet with the DWORD and the WORD (not sent).
CMsg* Transaction_NewMsg7C00(DWORD dwID, WORD wValue);

// ---------------------------------------------------------------------------------------------
// Defined by GS34 / GS36 (CGObjChar / CGObjPC)

// The object ID of a character (+0x08).
inline DWORD GObjChar_GetObjectID(CGObjChar* pChar)
{
    return *(DWORD*)((BYTE*)pChar + 8);
}
// The lock count of a player (+0x1CE4; the counted Unlock of the guild / training camp jobs)
// and its training camp (+0x1CCC): CGObjPC::m_nLockCount / m_pTrainingCamp (GObjPC.h).
// The block +0xA30 of a character (the active skills / buffs).
inline BYTE* GObjChar_GetBlockA30(CGObjChar* pChar)
{
    return (BYTE*)pChar + 0xA30;
}
// slot 92 (+0x170): (0, the value, 0, 0, 0, 0) after the resurrection answer.
inline void GObjChar_OffsetExpPoint(CGObjChar* pChar, int nZero, DWORD dwValue, int nZero2, int nZero3,
                            int nZero4, int nZero5)
{
    GObj_Cast(pChar)->OffsetExpPoint(nZero, dwValue, nZero2, nZero3, nZero4, nZero5);
}

// ---------------------------------------------------------------------------------------------
// Provided by GS62 / GS67 / GS68 / GS69 / GS70 / GS72 / GS73 / GS77 / GS18 (the managers that
// own the query types). The managers pass the job; the getters before the calls only assert.

// sub_59B8D0: CGCharSkillBlock::UseSkill (GCharSkillBlock.h; CGItemMonsterCapsule::vf307 passes
// the item serial and the item Data, CGItemExpendable::vf309 the item serial).

// A member of a game server party (0x68 bytes): sub_5BAD30 ctor (Party.cpp: the info, then
// +00 = 0), sub_5BAD90 dtor (the lock of the player is cleared), sub_46C6A0 the deleting
// destructor; sub_5BAE80 (member in eax, player in esi) fills the member info from the player.
class CParty;
struct sPartyMember
{
    sPartyMember();
    ~sPartyMember();

    // sub_5BB0B0 (member in eax, packet in esi; sub_5BB0A0 only forwards to it): m_Info.Read.
    BYTE ReadInfo(CMsg* pMsg);
    // sub_5BAE20 (member in eax, party in esi; sub_5BC210): +00 = the party, and the player of
    // the member's ID (when online) gets it (GObjPC_SetParty). The caller ignores eax.
    void SetParty(CParty* pParty);
    // sub_5BB0C0 (member in edi, player in esi; flags pushed; sub_5BC730, Party.cpp): the parts
    // of the info the flags ask for, from the player (8 level, 2 HP / MP tenths, 1 region /
    // position / world, 0x10 guild name, 0x20 top masteries, 0x40 name / RefObjID). Returns the
    // write mask of the parts (HP / MP only when a tenth changed).
    BYTE UpdateInfo(CGObjPC* pPC, BYTE byFlags);

    DWORD               m_dw00;     // +00 the party (CParty*)
    sPartyMemberInfo    m_Info;     // +04
};
void PartyMember_FillFromPC(sPartyMember* pMember, CGObjPC* pPC);

// sub_5BEAC0 (job in eax, error in ecx): the failed party transaction.
void PartyManager_OnTrsFailed(CPartyManager* pMgr, transaction* pJob, WORD wError);
// sub_5BE350 (job in esi, answer in al): the answer of the target to a party question.
void PartyManager_OnWaitResponse(CPartyManager* pMgr, trs_wait_response* pJob, BYTE byAnswer);
// sub_5BE680 (job in eax, manager pushed): the answer of the shard manager to a party job.
void PartyManager_OnJobResult(CPartyManager* pMgr, trs_sm_partyjob* pJob);

// sub_5CC8D0 (job in ecx, error in eax)
void GuildManager_OnTrsFailed(CGuildManager* pMgr, transaction* pJob, WORD wError);
// sub_5C8510 (__stdcall job, answer)
void GuildManager_OnWaitResponse(CGuildManager* pMgr, trs_wait_response* pJob, BYTE byAnswer);
// sub_5C8990 (job in eax, manager in ecx)
void GuildManager_OnJobResult(CGuildManager* pMgr, trs_sm_guildjob* pJob);
// Guild_PermVector_Size_43E620: the guild job's vector of query type 20 (8-byte elements).
struct GUILD_JOB_PAIR
{
    DWORD   dw0;
    DWORD   dw4;
};
typedef std::vector<GUILD_JOB_PAIR> GuildJobPairVector;

// sub_5E0FA0 (job in ecx, error in ax)
void TrainingCampManager_OnTrsFailed(CTrainingCampManager* pMgr, transaction* pJob, WORD wError);
// sub_5DF910 (job in esi, answer pushed)
void TrainingCampManager_OnWaitResponse(CTrainingCampManager* pMgr, trs_wait_response* pJob,
                                        BYTE byAnswer);
// sub_5DF9B0 (job in eax, manager in ecx)
void TrainingCampManager_OnJobResult(CTrainingCampManager* pMgr, trs_sm_trainingcampjob* pJob);
// sub_5DD8B0 (camp in edi): after the resurrection of a camp leader.
void TrainingCamp_5DD8B0(CTrainingCampCommon* pCamp);

// sub_5D82B0 (job in esi, error in edi)
void Manager_D6A998_OnTrsFailed(CManager_D6A998* pMgr, transaction* pJob, WORD wError);
// sub_5D82F0 (job in eax, manager in ecx, packet pushed)
void Manager_D6A998_OnJobResult(CManager_D6A998* pMgr, trs_sm_messengerjob* pJob, CMsg* pMsg);

// sub_5F8510 (job in esi)
// CGameWorldMgr::OnTrsFailed: GameWorldMgr.h.
// sub_5F8550 (job in esi; manager, answer pushed)
// CGameWorldMgr::OnWaitResponse: GameWorldMgr.h.
// sub_5F83B0 (job in ecx, packet pushed)
// CGameWorldMgr::OnJobResult: GameWorldMgr.h.
