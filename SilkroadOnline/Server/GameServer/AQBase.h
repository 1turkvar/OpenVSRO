#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include "ServerFramework/OverlapJob.h"

class CGObjPC;

// The database jobs of the game server (AQ_*): the main process fills a job from its pool,
// posts it to an overlap task (CMainProcess::PostJobToTask calls OnPost first), the task runs
// Prepare and Execute on the database and the main process calls OnComplete or OnFail with the
// answer before the job goes back to its pool.
//
//     AQ_X* pJob = AQ_X::Alloc();
//     if (pJob->Init(...)) GetSingleton_CMainProcess()->PostJobToTask(pJob, pTask);
//
// Every class derives from CGameAQJobT<AQ_X>, which supplies the per-class pool, ReturnToPool
// (vf03) and Prepare (the shared return-true stub 0x455eb0).

// The kind of a job (AQ_Base +0x20) as the constructors set it.
enum
{
    AQ_TYPE_NONE                = -1,
    AQ_TYPE_CHAR_DATA_LOADER    = 0,
    AQ_TYPE_ITEM_XCHANGER       = 2,
    AQ_TYPE_CHAR_DATA_SAVER     = 3,
    AQ_TYPE_SKILL_MANAGER       = 4, // set by Init, not by the constructor
    AQ_TYPE_COS_MANIPULATOR     = 5,
    AQ_TYPE_BRUTAL_QUERY        = 6,
    AQ_TYPE_QUEST_DATA_MANAGER  = 7,
    AQ_TYPE_GDB_SELECTOR        = 9,
    AQ_TYPE_TIMED_JOB           = 10, // also AQ_TimedJobForPet
    AQ_TYPE_GUILD_QUERY         = 11,
    AQ_TYPE_GAME_WORLD          = 12,
    AQ_TYPE_TRIJOB              = 13,
    AQ_TYPE_MUTATED_ITEM        = 14,
    AQ_TYPE_SIEGE               = 19,
    AQ_TYPE_TRAINING_CAMP_QUERY = 21,
    AQ_TYPE_WHISPER_BLOCKING    = 25,
    AQ_TYPE_AVATAR_SPECIAL      = 26,
    AQ_TYPE_ITEM_QUOTATION      = 27, // set by Init, not by the constructor
    AQ_TYPE_BIND_OPTION_WITH_ITEM = 29, // set by Init, not by the constructor
    AQ_TYPE_OPEN_MARKET         = 30,
    AQ_TYPE_COLLECTION_BOOK     = 31,
};

// AQ_Base (vftable 0xAE1110, 0x28 bytes).
class AQ_Base : public ServerFramework::COverlapJob_Local
{
public:
    // AQ_Base::ctor (0x439280)
    AQ_Base()
    {
        m_nType = AQ_TYPE_NONE;
    }
    // sub_439350 (deleting destructor vf00 0x4392e0): only the base destructors.
    virtual ~AQ_Base() {}                                                   // 0

    // Slot 9: before the job goes to an overlap task (CMainProcess::PostJobToTask); the jobs
    // of a player mark it busy (CGObjChar slot 342 with 1).
    virtual void OnPost() = 0;                                              // 9
    // Slot 10: the counterpart of OnPost (slot 342 with 0).
    virtual void OnUnpost() = 0;                                            // 10
    // Slot 11 (nullsub_4 0x9bf500, retn 4): the player of a job is set again
    // (AQ_StorageUpdater::vf11 0x45d940 overrides it).
    virtual void Slot11(CGObjPC* pPC) {}                                    // 11

    // The inlined start of every Init: the main task of the main process (sub_4393A0) owns
    // the job.
    void InitOwner();

public:
    int     m_nType;        // +20 AQ_TYPE_*
    DWORD   m_dw24;         // +24 not set by the constructors of this part
};

C_ASSERT(FIELD_OFFSET(AQ_Base, m_nType) == 0x20);
C_ASSERT(sizeof(AQ_Base) == 0x28);

// The per-class part of a job. TBase is the job class it derives from (AQ_TimedJobForPet
// derives from AQ_TimedJob and has a pool of its own).
template <class T, class TBase = AQ_Base>
class CGameAQJobT : public TBase
{
public:
    // vf03 of every AQ class (AQ_AvatarSpecial::vf03 0x4393e0 and the others): a job with an
    // ID releases it (virtual ReleaseId) and goes back to the class pool.
    virtual void ReturnToPool()                                             // 3
    {
        if (this->m_dwID)
        {
            this->ReleaseId();
            s_Pool.Free(static_cast<T*>(this));
        }
    }

    // ReturnConst_1 (0x455eb0): nothing to prepare.
    virtual bool Prepare()                                                  // 5
    {
        return true;
    }

    // The pool object with an overlap job ID (sub_43D100: pool Alloc, then AcquireId).
    static T* Alloc()
    {
        T* p = s_Pool.Alloc();
        p->AcquireId();
        return p;
    }

    // CChunkAllocatorST_AQ_<class> (500 jobs per block, named after the class).
    static CChunkAllocatorST<T> s_Pool;
};

// The pool of a job class: AQ_JOB_POOL_DECL after the class in its header, AQ_JOB_POOL in its
// .cpp (the dynamic initializer names the pool after the class, e.g. 0x4396b0 / 0x439990
// "AQ_AvatarSpecial"; the exit function frees it).
#define AQ_JOB_POOL_DECL(T) \
    template <> CChunkAllocatorST<T> CGameAQJobT<T>::s_Pool
#define AQ_JOB_POOL(T) \
    template <> CChunkAllocatorST<T> CGameAQJobT<T>::s_Pool(NULL, 0, 500, #T)
// The same for a job class derived from another job class B.
#define AQ_JOB_POOL_DECL_EX(T, B) \
    template <> CChunkAllocatorST<T> CGameAQJobT<T, B>::s_Pool
#define AQ_JOB_POOL_EX(T, B) \
    template <> CChunkAllocatorST<T> CGameAQJobT<T, B>::s_Pool(NULL, 0, 500, #T)

// The return-true stub 0x455eb0 in the OnComplete / OnFail slots of the jobs without an answer.
#define AQ_JOB_RETURN_TRUE(name) \
    virtual bool name() { return true; }
