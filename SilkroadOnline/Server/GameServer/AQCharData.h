#pragma once

#include <list>
#include <string>

#include "BSLib/DB/Database.h"
#include "GameServer/AQBase.h"
#include "GameServer/CharData.h"

class CGObjPC;

// What an AQ_CharDataLoader loads (+0x28).
enum
{
    CHAR_DATA_LOAD_NONE         = -1,
    CHAR_DATA_LOAD_CHAR         = 0,    // the character of a login (answered to the lobby)
    CHAR_DATA_LOAD_CHEST        = 1,
    CHAR_DATA_LOAD_COS          = 2,
    CHAR_DATA_LOAD_MEMO         = 3,    // the messenger memos
    CHAR_DATA_LOAD_GUILD_CHEST  = 5,    // +0x38 is the shard ID
};

// AQ_CharDataLoader (vftable 0xAE3510): loads the data of a character from the shard database
// (the lobby: the login; the chest, COS, memo and guild chest requests of a player).
class AQ_CharDataLoader : public CGameAQJobT<AQ_CharDataLoader>
{
public:
    // AQ_CharDataLoader::ctor (0x43c400)
    AQ_CharDataLoader();
    // sub_43C4A0 (deleting vf00 0x446450): ReleaseId, then the members.
    virtual ~AQ_CharDataLoader();                                           // 0

    // AQ_CharDataLoader::vf02 (0x43d1e0)
    virtual void ReleaseId();                                               // 2
    // AQ_CharDataLoader::vf06 (0x43d980). Pending: see the notes of the GS9 part.
    virtual bool Execute();                                                 // 6
    // AQ_CharDataLoader::vf07 (0x43e360): always true.
    virtual bool OnComplete();                                              // 7
    // AQ_CharDataLoader::vf08 (0x43e510): always true.
    virtual bool OnFail();                                                  // 8
    // AQ_CharDataLoader::vf09 (0x43d220): a chest load marks the player busy (slot 342 1).
    virtual void OnPost();                                                  // 9
    // AQ_CharDataLoader::vf10 (0x43d260)
    virtual void OnUnpost();                                                // 10

    // sub_43D140 (JID in ebx, job in esi, __stdcall): asserts JID and character ID; character
    // data still held is asserted and released first.
    void Init(DWORD dwJID, DWORD dwCharID, int nTarget, DWORD dw34);

public:
    int             m_nTarget;          // +28 CHAR_DATA_LOAD_*
    DWORD           m_dwJID;            // +2C
    DWORD           m_dwCharID;         // +30
    DWORD           m_dw34;             // +34
    DWORD           m_dwShardID;        // +38 the guild chest load
    DWORD           m_dw3C;             // +3C
    PCData          m_Data;             // +40
    CDBRecordList   m_listMemo;         // +130 slot 0x15 (CInstanceMemo)
    CDBRecordList   m_listBlocked;      // +13C slot 0x24 (CInstanceBlockedWhispererEntity)
};

C_ASSERT(FIELD_OFFSET(AQ_CharDataLoader, m_nTarget) == 0x28);
C_ASSERT(FIELD_OFFSET(AQ_CharDataLoader, m_dwJID) == 0x2C);
C_ASSERT(FIELD_OFFSET(AQ_CharDataLoader, m_dwShardID) == 0x38);
C_ASSERT(FIELD_OFFSET(AQ_CharDataLoader, m_Data) == 0x40);
C_ASSERT(FIELD_OFFSET(AQ_CharDataLoader, m_listMemo) == 0x130);
C_ASSERT(FIELD_OFFSET(AQ_CharDataLoader, m_listBlocked) == 0x13C);
C_ASSERT(sizeof(AQ_CharDataLoader) == 0x148);

AQ_JOB_POOL_DECL(AQ_CharDataLoader);

// AQ_CharDataSaver (vftable 0xAE35AC): saves the data of a player who leaves the game world
// (CLobby::OnPCLeftWorld). Only the constructor and the destructor are of this part.
class AQ_CharDataSaver : public CGameAQJobT<AQ_CharDataSaver>
{
public:
    typedef std::list<std::string> StringList;

    // AQ_CharDataSaver::ctor (0x43cad0)
    AQ_CharDataSaver();
    // AQ_CharDataSaver::dtor (0x43cb50, deleting vf00 0x446570): ReleaseId, then the list.
    virtual ~AQ_CharDataSaver();                                            // 0

    // Provided by GS10: vf02 0x441240, vf06 0x4412e0, vf07 0x4413c0 / vf08 0x441420 (they
    // call CLobby::OnCharDataSaved); slot 9 sub_44F420 (GS12), slot 10 sub_44BE70 (GS11).
    virtual void ReleaseId();                                               // 2
    virtual bool Execute();                                                 // 6
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    virtual void OnPost();                                                  // 9
    virtual void OnUnpost();                                                // 10

    // Provided by GS10: sub_441260 (player in ebx, job in esi, __stdcall (-1, 0)); FALSE when
    // the job could not be filled.
    BOOL Init(CGObjPC* pPC, int nMinusOne, int nZero);

public:
    DWORD           m_adw28[3];         // +28
    StringList      m_list34;           // +34 (element type from the clear helper 0x6c8ad0)
};

C_ASSERT(FIELD_OFFSET(AQ_CharDataSaver, m_list34) == 0x34);

AQ_JOB_POOL_DECL(AQ_CharDataSaver);

// ---------------------------------------------------------------------------------------------
// Provided by GS72 (the messenger manager 0xD6A998) and GS34 / GS36 (CGObjPC)

class CManager_D6A998;
class CMessenger_GS;
// sub_5D74F0 (manager in eax; JID, 0): the messenger of the JID, NULL without one.
CMessenger_GS* Manager_D6A998_FindMessenger(CManager_D6A998* pMgr, DWORD dwJID, int nZero);
// sub_5D6F00 (list in esi, messenger pushed): takes the loaded memos; false when it does not.
bool Messenger_TakeMemos(CDBRecordList* pList, CMessenger_GS* pMessenger);
// sub_5D6C50: after the memos were taken.
void Messenger_OnMemosLoaded(CMessenger_GS* pMessenger);
// slot 373 (+0x5D4) of the player: the loaded data of a job (job, TRUE / FALSE).
void GObjPC_OnCharDataLoaded(CGObjPC* pPC, AQ_CharDataLoader* pLoader, BOOL bSucceeded);
