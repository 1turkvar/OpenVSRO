#pragma once

#include <winsock2.h>
#include <windows.h>

#include <list>
#include <map>
#include <string>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "ServerCommon/GameWorldCommon.h"       // sGameWorldCreateParam

class AQ_Siege;

class CDBRecord;

class CGObj;

class CGObjChar;

class CGObjPC;

class CGObjSiegeObject;

class CGObjSiegeStruct;

class CGuild;

class CInstanceSiegeFortress;

class CInstanceSiegeFortressBattleRecord;

class CInstanceSiegeFortressItemForge;

class CInstanceSiegeFortressRequest;

class CInstanceSiegeFortressStoneState;

class CMsg;

class CMsgStream;

struct RefSiegeFortress;

// SiegeFortress.h: the siege fortresses of the game server. CSiegeFortressCommon holds the
// record of a fortress and its sub records (requests, item forges, battle records, stone
// states), CSiegeFortress adds the game server's part (structures, guards, the dungeon), and
// CSiegeFortressMgr (the singleton at 0xD158C8, pointer g_pSiegeFortressMgr 0xD6A9EC) owns the
// fortresses by FortressID.
//
// Members marked with a chunk number have no body yet; their chunk ports them.

// ---------------------------------------------------------------------------------------------
// The sub records of a fortress (0x0C bytes each): vftable, the record (+4), the in-use byte of
// the pool block (+8). Their vf00 sends the block back to its pool (a block that is not in use
// is logged "why do you about to delete already deleted !!! [%s]" and asserted).
// sub_627CB0 (sub record in edi, record in esi; the loaders): sets the record (asserted), 1.

class SiegeFortressSubRecord
{
public:
    virtual void Release() = 0;                                             // 0

    // sub_628700 (sub record in esi; AQ_Siege ITEM_FORGE_UPDATE, BATTLE_RECORD_UPDATE,
    // STONE_STATE_UPDATE; one folded function for the three classes): the update statement of
    // the record (the record asserted). Provided by chunk 45.
    BOOL BuildUpdate(std::string* pstrQuery);

    CDBRecord*          m_pRecord;          // +04
    BYTE                m_bInUse;           // +08
};

C_ASSERT(sizeof(SiegeFortressSubRecord) == 0x0C);

// SiegeFortressRequest (vftable 0xB042B8; pool sub_627C00 / sub_62AAB0): a guild's request for
// the fortress war (record CInstanceSiegeFortressRequest).
class SiegeFortressRequest : public SiegeFortressSubRecord
{
public:
    virtual void Release();                                                 // 0 (0x627C40)

    CInstanceSiegeFortressRequest* GetRecord() const
    {
        return (CInstanceSiegeFortressRequest*)m_pRecord;
    }

    // sub_627CD0 (sub record in esi): INSERT of the request. Provided by chunk 45.
    BOOL BuildAdd(std::string* pstrQuery, DWORD dwCharID);
    // DB_Delete_SiegeFortressRequest (0x627DE0, query in ebx, sub record in esi). Chunk 45.
    BOOL BuildRemove(std::string* pstrQuery);
};

// SiegeFortressItemForge (vftable 0xB042C0; pool sub_627EA0 / sub_62AD30).
class SiegeFortressItemForge : public SiegeFortressSubRecord
{
public:
    virtual void Release();                                                 // 0 (0x627EE0)

    CInstanceSiegeFortressItemForge* GetRecord() const
    {
        return (CInstanceSiegeFortressItemForge*)m_pRecord;
    }

    // DB_Insert_SiegeFortressItemForge (0x628040, sub record in ecx, query in edx). Chunk 45.
    BOOL BuildAdd(std::string* pstrQuery);
    // DB_Delete_SiegeFortressItemForge (0x628230, query in ebx, sub record in esi). Chunk 45.
    BOOL BuildRemove(std::string* pstrQuery);
    // sub_6282F0 (query in ebx, sub record in esi). Chunk 45.
    BOOL BuildCollect(std::string* pstrQuery, DWORD dwCharID, WORD wValue);
};

// SiegeFortressBattleRecord (vftable 0xB042C8; pool sub_6283C0 / sub_62AFB0).
class SiegeFortressBattleRecord : public SiegeFortressSubRecord
{
public:
    virtual void Release();                                                 // 0 (0x628400)

    CInstanceSiegeFortressBattleRecord* GetRecord() const
    {
        return (CInstanceSiegeFortressBattleRecord*)m_pRecord;
    }

    // DB_Insert_SiegeFortressBattleRecord (0x628470, sub record in ecx). Chunk 45.
    BOOL BuildAdd(std::string* pstrQuery);
    // DB_Delete_SiegeFortressBattleRecord (0x628640, query in ebx, sub record in esi). Chunk 45.
    BOOL BuildRemove(std::string* pstrQuery);
};

// SiegeFortressStoneState (vftable 0xB042D0; pool sub_628720 / sub_62B230).
class SiegeFortressStoneState : public SiegeFortressSubRecord
{
public:
    virtual void Release();                                                 // 0 (0x628760)

    CInstanceSiegeFortressStoneState* GetRecord() const
    {
        return (CInstanceSiegeFortressStoneState*)m_pRecord;
    }

    // DB_Insert_SiegeFortressStoneState (0x6287D0, sub record in esi). Chunk 45.
    BOOL BuildAdd(std::string* pstrQuery);
    // DB_Delete_SiegeFortressStoneState (0x628890, query in ebx, sub record in esi). Chunk 45.
    BOOL BuildRemove(std::string* pstrQuery);
};

// ---------------------------------------------------------------------------------------------
// CSiegeFortressCommon (vftable 0xB042D8, 4 slots, 0x78 bytes): ctor sub_628950, dtor
// CSiegeFortressCommon::dtor (0x628AE0: Clear, the record back to the connection pool 0x25 of
// dword_D6AA18, the containers).

class CSiegeFortressCommon
{
public:
    typedef std::map<DWORD, CGObjSiegeObject*> ObjectMap;
    typedef std::map<DWORD, CGObjSiegeStruct*> StructMap;
    typedef std::list<SiegeFortressItemForge*> ItemForgeList;
    typedef std::map<DWORD, SiegeFortressRequest*> RequestMap;
    typedef std::map<DWORD, SiegeFortressBattleRecord*> BattleRecordMap;
    typedef std::list<SiegeFortressStoneState*> StoneStateList;

    CSiegeFortressCommon();                                                 // 0x628950 (chunk 58)
    virtual ~CSiegeFortressCommon();                                        // 0 (0x628A20 / 0x628AE0)
    // vf01 (0x62A450): takes the record (asserted: no record yet and one given); a record
    // without CreatedDungeonTime gets the local time. 1, 0 after the assert.
    virtual int SetRecord(CInstanceSiegeFortress* pRecord);                 // 1
    // vf02 (0x62A4A0, chunk 109): loads the sub records ("At initialize Server, Loading Siege
    // data :: CurrentTax = %I64d"); FALSE on failure.
    virtual BOOL Load();                                                    // 2
    // vf03 (0x628E90, chunk 109): frees the sub records while the connection pool exists. eax:
    // the last helper's result (uninitialised without the pool).
    virtual DWORD* Clear();                                                 // 3

    CInstanceSiegeFortress* GetRecord() const { return m_pRecord; }
    // The DWORD +0x0C (IDA's CGObjPC::GetField_0xC): set while the gate of the fortress may not
    // be attacked (0x3040).
    DWORD GetDword0C() const { return m_dw0C; }
    // The WORD +0x10 (sub_6353A0 reads it through the manager).
    WORD GetWord10() const { return m_w10; }

    // sub_62A270 (fortress in eax, guild ID pushed; Initialize_8, sub_5C3380, sub_61D3D0,
    // sub_61D540): the request of the guild (map +0x3C), NULL without one.
    SiegeFortressRequest* FindRequest(DWORD dwGuildID);
    // sub_62A3F0 (fortress in eax): the structure object of the spot ID, NULL without one.
    // Provided by chunk 53.
    CGObj* FindStruct(DWORD dwSpotID);
    // sub_62A520 (fortress in eax): the reference row of the fortress. Chunk 53.
    const RefSiegeFortress* GetRef();
    // sub_62A550 (fortress in esi): adds the amount to the tax income of the fortress.
    void AddTaxIncome(__int64 nAmount);
    // sub_62A740 (fortress in eax): sets the DWORD +0x0C to 1. eax: this.
    CSiegeFortressCommon* SetDword0C();
    // sub_62A750 (fortress in eax): the first structure whose slot 249 (IsSiegeStructType1) is
    // set, NULL without one.
    CGObjSiegeStruct* FindStructType1();

protected:
    CInstanceSiegeFortress* m_pRecord;      // +04
    DWORD               m_dw08;             // +08
    DWORD               m_dw0C;             // +0C 1
    WORD                m_w10;              // +10
    WORD                m_w12;              // +12 not initialised
    DWORD               m_dwServerIndex;    // +14 the game server index (not initialised)
    ObjectMap           m_mapObject;        // +18 the guards / barricades (sub_620450 / sub_6203E0)
    StructMap           m_mapStruct;        // +24 by RefEventStructID (size +0x2C)
    ItemForgeList       m_listItemForge;    // +30
    RequestMap          m_mapRequest;       // +3C by guild ID
    std::list<void*>    m_list48;           // +48 loaded by sub_628EE0; asserted empty by Clear
    std::list<void*>    m_list54;           // +54 asserted empty by Clear
    BattleRecordMap     m_mapBattleRecord;  // +60
    StoneStateList      m_listStoneState;   // +6C
};

C_ASSERT(sizeof(CSiegeFortressCommon) == 0x78);

// ---------------------------------------------------------------------------------------------
// The dungeon parameters of a fortress (CSiegeFortress +0xBC, 0x44 bytes): ctor sub_62DEF0
// (WORD 0, the DWORD, the position, an empty sGameWorldCreateParam, two zero bytes), dtor
// sub_62DF70 (the parameter block).

struct SiegeFortressDungeon
{
    SiegeFortressDungeon(const DWORD* pdwValue, const Vector3* pPos);         // 0x62DEF0 (chunk 58)
    ~SiegeFortressDungeon();                                                // 0x62DF70 (chunk 58)

    WORD                    m_w00;          // +00
    DWORD                   m_dw04;         // +04
    Vector3                 m_vPos;         // +08
    sGameWorldCreateParam   m_Param;        // +14
    BYTE                    m_by40;         // +40 the dungeon is open (cleared by CloseDungeon)
    BYTE                    m_by41;         // +41 cleared by CloseDungeon on this server
};

C_ASSERT(FIELD_OFFSET(SiegeFortressDungeon, m_Param) == 0x14);

C_ASSERT(sizeof(SiegeFortressDungeon) == 0x44);

// ---------------------------------------------------------------------------------------------
// CSiegeFortress (vftable 0xB04520, 6 slots, 0x100 bytes: operator new in sub_62E680): ctor
// 0x62DFC0, dtor 0x62E0A0 (chunk 58).

class CSiegeFortress : public CSiegeFortressCommon
{
public:
    CSiegeFortress();                                                       // 0x62DFC0
    virtual ~CSiegeFortress();                                              // 0 (0x62E290 / 0x62E0A0)
    virtual int SetRecord(CInstanceSiegeFortress* pRecord);                 // 1 (0x61CBC0)
    // vf04 (0x62E160): the QWORD +0x80 (record asserted).
    virtual __int64 GetTaxIncome();                                         // 4
    // vf05 (0x62E180): sets the QWORD +0x80 (record asserted); eax: the low DWORD.
    virtual DWORD SetTaxIncome(__int64 nValue);                             // 5

    // sub_61E5A0 (fortress in eax): TRUE when the game server of the index +0x14 is this server
    // (the WORD at g_pThisServerID).
    BOOL IsOnThisServer();
    // sub_61E970 (fortress in esi, ratio pushed): the record's TaxRatio is set unless the
    // fortress is on this server; then 0x385F {7, FortressID, WORD ratio} to every player of
    // the game worlds. eax: the broadcast's; the caller ignores it.
    void SetTaxRatio(WORD wTaxRatio);
    // sub_61FA00 (fortress in eax): posts the AQ_Siege QUERY_SIEGE_7 of the fortress to the
    // overlap task 1. 1, 0 (asserted) on failure.
    int PostQuery7();
    // sub_62E1B0 (__thiscall, name pushed): a copy of the text goes to the record's
    // Introduction (sub_63C280, the column setter) when the fortress has a record.
    void SetIntroduction(const std::string* pText);
    SiegeFortressDungeon& GetDungeon() { return m_Dungeon; }
    // sub_61CBA0 (fortress in eax; sub_62F940, the answer 0xB05E kind 25): the introduction
    // text of the record, NULL without a record.
    const char* GetGuildIntroduction();
    // sub_61E000 (fortress in eax, message pushed; sub_634850, the answer 0xB05E kind 24): the
    // number of structures (BYTE), then per structure its RefEventStructID and the minutes left
    // of its build time (GetRefExcept3 minus the minutes since its MakeDate, at least 0). TRUE.
    BOOL WriteStructRemainTimes(CMsg* pMsg);
    // sub_61D280 (fortress in eax): the owner guild, NULL without one. Chunk 44.
    CGuild* GetOwnerGuild();
    // sub_61D2E0 (fortress in eax; chunk 19): the alliance ID of the owner guild
    // (GetOwnerGuild, CGuild::GetAllianceIDChecked), 0 without an owner.
    DWORD GetOwnerAllianceID();
    // sub_61D300 (fortress in eax, guild ID pushed): TRUE when the guild is in the alliance of
    // the owner guild.
    BOOL IsAllianceGuild(DWORD dwGuildID);
    // sub_61D350 (fortress in esi, player in edi, error out in ebx): TRUE when the player is of
    // the fortress's guild (TempGuildID of the record when set, else GuildID) and slot 71 of the
    // player is 4; else *pwError 0x7C07 (another guild) / 0x7C06.
    BOOL CheckGuildMember(CGObjPC* pPC, WORD* pwError);
    // sub_61D540 (chunk 27; the fortress info writer): the fortress for the guild into the
    // stream; *pdwOut collects a value of the guild's fortresses.
    void WriteGuildInfo(CMsgStream* pStream, DWORD dwGuildID, DWORD* pdwOut);
    // sub_61D980 (fortress in eax, message pushed): BYTE 1 when a request has the RequestType
    // 0, else 0. eax: the write's leftover.
    void WriteHasOpenRequest(CMsg* pMsg);
    // sub_61DA40 (message in edi, fortress in esi): the record's FortressID (4), TaxRatio (2)
    // and Tax (8).
    void WriteTaxInfo(CMsg* pMsg);
    // sub_6201A0 (flag in al, fortress in esi): saves the fortress (called with 0).
    void Save(BYTE byFlag);
    // sub_620270 (fortress in eax): TRUE when the guild may not ask for the upgrade.
    BOOL Sub620270(DWORD dwGuildID);
    // sub_620450 / sub_6203E0 (fortress in eax): the counts of the guards / of the barricades.
    BYTE CountGuards();
    BYTE CountBarricades();
    // Initialize_13 (0x621ED0; fortress in ecx, position in eax): spawns a guard.
    void SpawnGuard(const Vector3* pPos, CGObjPC* pPC, DWORD dwGuildID, DWORD dwRefObjID,
                    DWORD dwMaxHP, DWORD dwRegion, float fAngle, BYTE byLevel);
    // Initialize_20 (0x6226B0; fortress in eax): builds the structure of the spot.
    void BuildStruct(CGObjPC* pPC, DWORD dwGuildID, DWORD dwSpotID, DWORD dwRefObjID,
                     DWORD dwMaxHP);
    // Initialize_23 (0x6228F0; fortress in eax): queues the request of the player.
    void AddRequest(CGObjPC* pPC, BYTE* pRequest, int nZero);
    // sub_623280 (fortress in edi, job in esi): the answer of the job to the fortress.
    void OnQueryDone(AQ_Siege* pJob, BOOL bSuccess);
    // AQ_Siege statements of the fortress (every builder writes the statement into pstrQuery
    // and returns 0 when it cannot). DB_Update_SiegeFortress_2 (0x61E330, kind in ecx,
    // fortress in edx); sub_61E280 / sub_61E1D0 (query in ebx, fortress in esi).
    BOOL BuildQuery(int nKind, __int64 nValue, CGObjPC* pPC, std::string* pstrQuery);
    BOOL BuildTempFinished(std::string* pstrQuery);
    BOOL BuildFinished(std::string* pstrQuery);

protected:
    DWORD                   m_dw78;         // +78
    DWORD                   m_dw7C;         // +7C not initialised
    __int64                 m_nTaxIncome;   // +80
    std::map<DWORD, void*>  m_map88;        // +88
    std::map<DWORD, void*>  m_map94;        // +94
    std::string             m_str;          // +A0
    SiegeFortressDungeon    m_Dungeon;      // +BC
};

C_ASSERT(FIELD_OFFSET(CSiegeFortress, m_nTaxIncome) == 0x80);

C_ASSERT(FIELD_OFFSET(CSiegeFortress, m_str) == 0xA0);

C_ASSERT(FIELD_OFFSET(CSiegeFortress, m_Dungeon) == 0xBC);

C_ASSERT(sizeof(CSiegeFortress) == 0x100);

// ---------------------------------------------------------------------------------------------
// sSiegeQuestAccumulateDamage (CQue_sSiegeQuestAccumulateDamage; pool 0xD15810): the damage
// one guild accumulated for a siege quest. Only the fields sub_62E550 resets; the size comes
// with the pool's AllocItemBlock (later chunk).
struct sSiegeQuestAccumulateDamage
{
    DWORD   m_dw00;         // +00
    DWORD   m_dw04;         // +04
    DWORD   m_dw08;         // +08
    BYTE    m_by0C;         // +0C
    BYTE    m_bInUse;       // +0D
};

// 0xD15810: the pool (its dynamic initializer comes with a later chunk).
extern CChunkAllocatorST<sSiegeQuestAccumulateDamage> g_SiegeQuestAccumulateDamagePool;

// sub_62E550 (pointer in esi; sub_631D20): an entry in use is cleared and goes back to the pool;
// the pointer is set to NULL in any case. eax (the pointer or the pool's result) is ignored by
// the caller.
void SiegeQuestAccumulateDamage_Release(sSiegeQuestAccumulateDamage** ppEntry);

// sub_62E540 (__thiscall, ecx not used): an entry from the pool, the in-use byte set.
sSiegeQuestAccumulateDamage* SiegeQuestAccumulateDamage_New();
