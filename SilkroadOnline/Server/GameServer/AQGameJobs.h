#pragma once

#include <list>
#include <string>
#include <vector>

#include "ServerCommon/InstanceRecords.h"
#include "GameServer/AQBase.h"
#include "GameServer/CharData.h"

class CGuildMemberGS;

// Five database jobs whose constructors and destructors are of the GS9 part; their slots 2 and
// 6 .. 10 (unless defined here) are provided by GS10 (0x440060 .. 0x442050). Members that only
// later code fills have neutral names; the element types of the lists and the vector follow
// from the clear helpers (strings for 0x6c8ad0, trivial types otherwise) and are guesses.

// AQ_COSManipulator (vftable 0xAE3578): a COS (pet) of a player.
class AQ_COSManipulator : public CGameAQJobT<AQ_COSManipulator>
{
public:
    // AQ_COSManipulator::ctor (0x43c800)
    AQ_COSManipulator();
    // sub_43C9C0 (deleting vf00 0x446510): the members only (no ReleaseId).
    virtual ~AQ_COSManipulator() {}                                         // 0

    // AQ_COSManipulator::vf02 (0x440080): the values, the list, the string +5C, the vector
    // and the COS data (CharData::Release).
    virtual void ReleaseId();                                               // 2
    // Pending (GS10 budget): vf06 0x440870.
    virtual bool Execute();                                                 // 6
    // AQ_COSManipulator::vf07 (0x441180) / vf08 (0x4411c0): the object m_dw2C gets the answer
    // (slot 373). Always true.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // AQ_COSManipulator::vf09 (0x440800): the object m_dw2C busy (slot 342 1).
    virtual void OnPost();                                                  // 9
    // AQ_COSManipulator::vf10 (0x440830): a player m_dw2C free again (slot 342 0).
    virtual void OnUnpost();                                                // 10

public:
    int                     m_n28;          // +028 -1
    DWORD                   m_dw2C;         // +02C
    DWORD                   m_adw30[4];     // +030
    std::string             m_str40;        // +040
    std::string             m_str5C;        // +05C
    std::list<std::string>  m_list78;       // +078
    DWORD                   m_adw84[3];     // +084
    CharData                m_Data;         // +090
    CInstanceCOS            m_COS;          // +100
    std::vector<DWORD>      m_vec180;       // +180
};

C_ASSERT(FIELD_OFFSET(AQ_COSManipulator, m_str40) == 0x40);
C_ASSERT(FIELD_OFFSET(AQ_COSManipulator, m_list78) == 0x78);
C_ASSERT(FIELD_OFFSET(AQ_COSManipulator, m_Data) == 0x90);
C_ASSERT(FIELD_OFFSET(AQ_COSManipulator, m_COS) == 0x100);
C_ASSERT(FIELD_OFFSET(AQ_COSManipulator, m_vec180) == 0x180);

AQ_JOB_POOL_DECL(AQ_COSManipulator);

// AQ_TrainingCampQuery (vftable 0xAE35E0)
class AQ_TrainingCampQuery : public CGameAQJobT<AQ_TrainingCampQuery>
{
public:
    // AQ_TrainingCampQuery::ctor (0x43cbd0)
    AQ_TrainingCampQuery();
    // sub_43CC70 (deleting vf00 0x4465d0)
    virtual ~AQ_TrainingCampQuery() {}                                      // 0

    // AQ_TrainingCampQuery::vf02 (0x441740): kind 0 gives the honor ranks back (slot 0x18).
    virtual void ReleaseId();                                               // 2
    // AQ_TrainingCampQuery::vf06 (0x4417a0): kind 0 selects the honor ranks ("WHERE CampID IS
    // NOT NULL", connection 6); kinds 1 / 2 run m_strQuery on connection 7 (true when empty).
    virtual bool Execute();                                                 // 6
    // AQ_TrainingCampQuery::vf07 (0x4418a0) / vf08 (0x4418d0): to the training camp manager.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // nullsub_1 (0x66b100)
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

public:
    int                 m_n28;          // +28 the kind: 0 honor ranks, 1 / 2 an update; 3
    CDBRecordList       m_listHonorRank;    // +2C slot 0x18 (CInstanceTrainingCampHonorRank)
    DWORD               m_adw38[3];     // +38
    std::string         m_str44;        // +44
    std::string         m_strQuery;     // +60 the update of kinds 1 / 2
};

C_ASSERT(FIELD_OFFSET(AQ_TrainingCampQuery, m_listHonorRank) == 0x2C);
C_ASSERT(FIELD_OFFSET(AQ_TrainingCampQuery, m_str44) == 0x44);
C_ASSERT(FIELD_OFFSET(AQ_TrainingCampQuery, m_strQuery) == 0x60);

AQ_JOB_POOL_DECL(AQ_TrainingCampQuery);

// AQ_GuildQuery (vftable 0xAE3614)
class AQ_GuildQuery : public CGameAQJobT<AQ_GuildQuery>
{
public:
    // AQ_GuildQuery::ctor (0x43cd20)
    AQ_GuildQuery();
    // sub_43CDB0 (deleting vf00 0x446630)
    virtual ~AQ_GuildQuery() {}                                             // 0

    // AQ_GuildQuery::vf02 (0x441a10)
    virtual void ReleaseId();                                               // 2
    // AQ_GuildQuery::vf06 (0x441a30): kind 0 only; m_strQuery on connection 1 with the return
    // value into m_nResult. False for an empty statement.
    virtual bool Execute();                                                 // 6
    // AQ_GuildQuery::vf07 (0x441ac0) / vf08 (0x441ae0): to the guild manager.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

    // sub_441940 (member in edi, job in esi, __stdcall): kind 0, the master election check
    // "_Guild_Master_Election_Available" of the member's guild. FALSE when the statement does
    // not fit.
    BOOL InitElectionCheck(CGuildMemberGS* pMember, DWORD dwArg);

public:
    int             m_n28;          // +28 the kind (0 the election check); 1
    DWORD           m_dwGuildID;    // +2C
    DWORD           m_dw30;         // +30
    DWORD           m_dw34;         // +34
    int             m_nResult;      // +38 the return value of the procedure
    DWORD           m_dw3C;         // +3C
    std::string     m_strQuery;     // +40
};

C_ASSERT(FIELD_OFFSET(AQ_GuildQuery, m_nResult) == 0x38);
C_ASSERT(FIELD_OFFSET(AQ_GuildQuery, m_strQuery) == 0x40);

AQ_JOB_POOL_DECL(AQ_GuildQuery);

// AQ_GameWorld (vftable 0xAE3648): the instance game world record of a character.
class AQ_GameWorld : public CGameAQJobT<AQ_GameWorld>
{
public:
    // AQ_GameWorld::ctor (0x43ce30)
    AQ_GameWorld();
    // CDBRecord::dtor_4 of the analysis (0x43CF70, deleting vf00 0x446690)
    virtual ~AQ_GameWorld() {}                                              // 0

    // AQ_GameWorld::vf02 (0x441e30): also WorldID (group 0) / LayerID (group 2) of the record
    // to 0.
    virtual void ReleaseId();                                               // 2
    // AQ_GameWorld::vf06 (0x441e90): kinds 0 / 1, m_strQuery on connection 0 with the return
    // value into m_nResult. False for an empty statement.
    virtual bool Execute();                                                 // 6
    // AQ_GameWorld::vf07 (0x441f30) / vf08 (0x441f60): to the game world manager.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

public:
    int                         m_n28;          // +28 the kind; 2
    DWORD                       m_dw2C;         // +2C
    int                         m_nResult;      // +30 the return value of the procedure
    DWORD                       m_dw34;         // +34
    std::string                 m_strQuery;     // +38
    DWORD                       m_dwJID;        // +54 (slot 2 of the player)
    CCharInstanceGameWorldData  m_Record;       // +58
};

C_ASSERT(FIELD_OFFSET(AQ_GameWorld, m_strQuery) == 0x38);
C_ASSERT(FIELD_OFFSET(AQ_GameWorld, m_dwJID) == 0x54);
C_ASSERT(FIELD_OFFSET(AQ_GameWorld, m_Record) == 0x58);

AQ_JOB_POOL_DECL(AQ_GameWorld);

// AQ_BrutalQuery (vftable 0xAE367C): one statement text.
class AQ_BrutalQuery : public CGameAQJobT<AQ_BrutalQuery>
{
public:
    // AQ_BrutalQuery::ctor (0x43d010)
    AQ_BrutalQuery();
    // sub_43D080 (deleting vf00 0x4466f0)
    virtual ~AQ_BrutalQuery() {}                                            // 0

    // AQ_BrutalQuery::vf02 (0x442050)
    virtual void ReleaseId();                                               // 2
    // AQ_BrutalQuery::vf06 (0x441fd0): m_strQuery on connection 0; false when empty.
    virtual bool Execute();                                                 // 6
    AQ_JOB_RETURN_TRUE(OnComplete)                                          // 7
    AQ_JOB_RETURN_TRUE(OnFail)                                              // 8
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

    // sub_442070 (job in ebx, text in edi): always TRUE.
    BOOL Init(const char* pszQuery);

    // sub_4420C0 (text in eax): a job for a non-empty statement, posted to the second overlap
    // task; a job that cannot be filled or posted goes back to its pool (slot 3). The original
    // returns whatever AL holds (the post result on the main path); callers ignore it.
    static bool Post(const char* pszQuery);
    // sub_442120 (string in eax): Post of a non-empty string.
    static bool Post(const std::string& strQuery);

public:
    std::string     m_strQuery;     // +28
};

C_ASSERT(FIELD_OFFSET(AQ_BrutalQuery, m_strQuery) == 0x28);

AQ_JOB_POOL_DECL(AQ_BrutalQuery);

// ---------------------------------------------------------------------------------------------
// Provided by the training camp, guild and game world managers

class CTrainingCampManager;
class CGameWorldMgr;
// sub_5E1390 (job in esi): the answer of a training camp job.
void TrainingCampManager_OnQueryDone(AQ_TrainingCampQuery* pJob, CTrainingCampManager* pMgr,
                                     BOOL bSucceeded);
// sub_5C7F10 (job in eax): the answer of a guild job (the callers assert the guild manager).
void GuildManager_OnQueryDone(AQ_GuildQuery* pJob, BOOL bSucceeded);
// sub_5F7660 (job in eax): the answer of a game world job.
void GameWorldMgr_OnQueryDone(AQ_GameWorld* pJob, CGameWorldMgr* pMgr, BOOL bSucceeded);
// sub_5E4390 (member in eax): the guild ID of a guild member.
DWORD GuildMember_GetGuildID(CGuildMemberGS* pMember);
