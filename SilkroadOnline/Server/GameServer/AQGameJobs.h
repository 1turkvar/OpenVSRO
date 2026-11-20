#pragma once

#include <list>
#include <string>
#include <vector>

#include "ServerCommon/InstanceRecords.h"
#include "GameServer/AQBase.h"
#include "GameServer/CharData.h"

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

    // vf02 0x440080, vf06 0x440870, vf07 0x441180, vf08 0x4411c0, vf09 0x440800,
    // vf10 0x440830 (GS10).
    virtual void ReleaseId();                                               // 2
    virtual bool Execute();                                                 // 6
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    virtual void OnPost();                                                  // 9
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

    // vf02 0x441740, vf06 0x4417a0, vf07 0x4418a0, vf08 0x4418d0 (GS10).
    virtual void ReleaseId();                                               // 2
    virtual bool Execute();                                                 // 6
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // nullsub_1 (0x66b100)
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

public:
    int                 m_n28;          // +28 3
    std::list<DWORD>    m_list2C;       // +2C
    DWORD               m_adw38[3];     // +38
    std::string         m_str44;        // +44
    std::string         m_str60;        // +60
};

C_ASSERT(FIELD_OFFSET(AQ_TrainingCampQuery, m_list2C) == 0x2C);
C_ASSERT(FIELD_OFFSET(AQ_TrainingCampQuery, m_str44) == 0x44);
C_ASSERT(FIELD_OFFSET(AQ_TrainingCampQuery, m_str60) == 0x60);

AQ_JOB_POOL_DECL(AQ_TrainingCampQuery);

// AQ_GuildQuery (vftable 0xAE3614)
class AQ_GuildQuery : public CGameAQJobT<AQ_GuildQuery>
{
public:
    // AQ_GuildQuery::ctor (0x43cd20)
    AQ_GuildQuery();
    // sub_43CDB0 (deleting vf00 0x446630)
    virtual ~AQ_GuildQuery() {}                                             // 0

    // vf02 0x441a10, vf06 0x441a30, vf07 0x441ac0, vf08 0x441ae0 (GS10).
    virtual void ReleaseId();                                               // 2
    virtual bool Execute();                                                 // 6
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

public:
    int             m_n28;          // +28 1
    DWORD           m_dw2C;         // +2C
    DWORD           m_dw30;         // +30
    DWORD           m_dw34;         // +34
    DWORD           m_dw38;         // +38
    DWORD           m_dw3C;         // +3C
    std::string     m_str40;        // +40
};

C_ASSERT(FIELD_OFFSET(AQ_GuildQuery, m_str40) == 0x40);

AQ_JOB_POOL_DECL(AQ_GuildQuery);

// AQ_GameWorld (vftable 0xAE3648): the instance game world record of a character.
class AQ_GameWorld : public CGameAQJobT<AQ_GameWorld>
{
public:
    // AQ_GameWorld::ctor (0x43ce30)
    AQ_GameWorld();
    // CDBRecord::dtor_4 of the analysis (0x43CF70, deleting vf00 0x446690)
    virtual ~AQ_GameWorld() {}                                              // 0

    // vf02 0x441e30, vf06 0x441e90, vf07 0x441f30, vf08 0x441f60 (GS10).
    virtual void ReleaseId();                                               // 2
    virtual bool Execute();                                                 // 6
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

public:
    int                         m_n28;          // +28 2
    DWORD                       m_dw2C;         // +2C
    DWORD                       m_dw30;         // +30
    DWORD                       m_dw34;         // +34
    std::string                 m_str38;        // +38
    DWORD                       m_dw54;         // +54
    CCharInstanceGameWorldData  m_Record;       // +58
};

C_ASSERT(FIELD_OFFSET(AQ_GameWorld, m_str38) == 0x38);
C_ASSERT(FIELD_OFFSET(AQ_GameWorld, m_dw54) == 0x54);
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

    // vf02 0x442050, vf06 0x441fd0 (GS10).
    virtual void ReleaseId();                                               // 2
    virtual bool Execute();                                                 // 6
    AQ_JOB_RETURN_TRUE(OnComplete)                                          // 7
    AQ_JOB_RETURN_TRUE(OnFail)                                              // 8
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

public:
    std::string     m_strQuery;     // +28
};

C_ASSERT(FIELD_OFFSET(AQ_BrutalQuery, m_strQuery) == 0x28);

AQ_JOB_POOL_DECL(AQ_BrutalQuery);
