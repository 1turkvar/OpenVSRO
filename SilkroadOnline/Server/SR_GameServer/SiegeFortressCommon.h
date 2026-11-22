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
    SiegeFortressDungeon(const DWORD* pdwValue, const float* pPos);         // 0x62DEF0 (chunk 58)
    ~SiegeFortressDungeon();                                                // 0x62DF70 (chunk 58)

    WORD                    m_w00;          // +00
    DWORD                   m_dw04;         // +04
    float                   m_afPos[3];     // +08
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
    // (GetOwnerGuild, Guild_GetAllianceID), 0 without an owner.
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
    void SpawnGuard(const float* pPos, CGObjPC* pPC, DWORD dwGuildID, DWORD dwRefObjID,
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
// CSiegeFortressMgr (vftable 0xB0454C, 3 slots, 0x40 bytes; the global at 0xD158C8 built by
// sub_62E2B0, which asserts g_pSiegeFortressMgr was NULL and sets it; the dtor 0x62E380 clears
// it).

class CSiegeFortressMgr
{
public:
    typedef std::map<DWORD, CSiegeFortress*> FortressMap;

    CSiegeFortressMgr();                                                    // 0x62E2B0 (chunk 94)
    virtual ~CSiegeFortressMgr();                                           // 0 (0x62E430 / 0x62E380)
    // vf01 (0x62E960): loads the fortresses (sub_62E680), then sub_631D10; FALSE on failure.
    virtual BOOL Initialize();                                              // 1
    // vf02 (0x62EAB0, chunk 109): sub_631D20, then the fortresses are freed (sub_62E8A0).
    virtual DWORD* Clear();                                                 // 2

    FortressMap& GetFortresses() { return m_mapFortress; }

    // sub_456E20 (manager in eax): the fortress with the ID, NULL without one (MapFindValue).
    CSiegeFortress* FindFortress(DWORD dwFortressID);

    // sub_62EB50 / sub_62EB80 / sub_62EBB0 (the manager is only asserted by the callers): the
    // shard information's siege flags (+0x25 the siege runs, +0x24 the request period, +0x26
    // the tax period) are 1.
    BOOL IsSiegeRunning();
    BOOL IsRequestPeriod();
    BOOL IsTaxPeriod();
    // sub_62EBE0 (manager in ecx, stream in eax, guild ID pushed; sub_4E04D0): BYTE 0, the
    // count of the fortresses, every fortress (CSiegeFortress::WriteGuildInfo), the period
    // flags (1 siege, 2 request, 4 tax) and the collected DWORD. eax: the stream's write
    // position before the DWORD; the caller ignores it.
    void WriteGuildInfo(CMsgStream* pStream, DWORD dwGuildID);
    // sub_62ED60 (manager in eax, spot ID pushed; CGObjChar::UseTeleport): 1 when a fortress
    // has a structure on the spot, else 0.
    int HasStruct(DWORD dwSpotID);
    // sub_62EDF0 (manager in eax, spot ID in ebx; CGObjChar::UseTeleport, the game world): 1
    // when a fortress has a structure on the spot whose state (slot 405) is not 0, else 0.
    int HasActiveStruct(DWORD dwSpotID);

    // sub_62E980 (manager in eax; chunk 108): after the game worlds are created.
    void OnGameWorldsCreated();
    // sub_6351F0 (manager in eax): a server cord closed.
    void OnServerClosed();
    // sub_631FE0 (ID in eax, BYTE in bl, manager pushed; the 0x3542 notice): the record's
    // IntroductionModificationPermission of the fortress. Asserted without the fortress or its
    // record. eax: the record (or the assert's); the caller ignores it.
    void SetIntroductionPermission(DWORD dwID, BYTE byValue);
    // sub_631FB0 (ID in eax, manager and text pushed; the 0x3542 notice): the fortress's
    // SetIntroduction, asserted without the fortress.
    void SetIntroduction(DWORD dwID, const std::string* pText);
    // NoOp_11 (0x62ED40; the manager is only asserted by the caller): the packet to every player
    // of the game worlds (CGameWorldMgr::Broadcast). eax: the broadcast's.
    void Broadcast(CMsg* pMsg);
    // sub_630E50 (manager in eax, fortress ID in ecx; CGameWorldMgr for the worlds of the kind
    // 8): the open dungeon of the fortress is closed: the flag +0xFC is cleared; on this server
    // QUERY_SIEGE_7 is posted, +0xFD cleared and the log 13 written; then 0x385F {22} to the
    // owner guild's alliance, or to the guild's local members without one. Asserted and logged
    // without the guild. eax: the low byte of the last call's result; the callers ignore it.
    void CloseDungeon(DWORD dwFortressID);

    // The jobs of the NPC request 0x705E (the kind in the comment; GObjPC_Siege.cpp). They are
    // called with the manager pushed, the request in eax / ecx / edx, the player in ebx / edi /
    // pushed and the NPC in ecx / pushed as each needs them; the rewrite passes all three
    // (pNPC: the NPC of the request; the GM command passes NULL, or the player for
    // Sub634E30).
    int Sub62F4E0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 0
    int Sub62F640(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 1
    int Sub62F7C0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 2
    int Sub632020(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 3
    int Sub632100(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 4
    // Kind 5 (sub_6322A0; also the GM command 0x51A0F1): {5, 1, the month / day / day of week /
    // hour / minute bytes of the previous and of the next siege begin, WriteHasOpenRequest}
    // for a fortress, else {5, 2, WORD 3}. eax: the send's result.
    int Sub6322A0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 5
    int Sub633610(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 6
    int Sub633910(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 7
    int Sub633C40(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 8
    int Sub6341B0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 10
    int Sub634350(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 11
    int Sub634950(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 12
    int Sub6324A0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 13
    int Sub632660(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 14
    int Sub632E50(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 15
    int Sub633170(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 16
    int Sub632580(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 17
    int Sub632A50(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 18
    int Sub632FE0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 19
    int Sub6333C0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 20
    int Sub634C90(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 21
    int Sub634850(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 24
    int Sub62F940(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 25
    int Sub62FA80(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 26
    int Sub62FD50(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 27
    int Sub62FE70(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 28
    int Sub6301A0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 29
    int Sub630450(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 30
    int Sub630760(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 31
    int Sub630AC0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);     // 32
    // The GM command's kind 21 (the player pushed where the NPC job takes the NPC).
    int Sub634E30(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);
    // The kinds 22 / 23 (no NPC; the game ID of the request pushed).
    int Sub633EC0(CGObjPC* pPC, CMsg* pMsg, DWORD dwGameID);
    int Sub634020(CGObjPC* pPC, CMsg* pMsg, DWORD dwGameID);

    // sub_635370 (ID in eax, result in ebx, player in edi, manager pushed): the player may go
    // to the fortress of the ID; FALSE with the error in *pwResult.
    BOOL Sub635370(DWORD dwID, WORD* pwResult, CGObjPC* pPC);
    // sub_6353A0 (ID in eax, manager pushed): the WORD +0x10 of the fortress of the ID, 0
    // without one (ax; the upper half of eax is that of the fortress pointer).
    DWORD Sub6353A0(DWORD dwID);
    // sub_635340 (fortress ID in eax; manager, player, error pushed): the fortress of the ID
    // lets the player through its gate (FALSE without the fortress); the error goes to
    // *pwError.
    BOOL CanPassGate(DWORD dwFortressID, CGObjPC* pPC, WORD* pwError);
    // sub_6353F0 (__stdcall manager, fortress ID; guild in edi; sub_4C93D0): the fortress of the
    // ID and the guild (0: FALSE) pass the owner checks of sub_61D280.
    BOOL Sub6353F0(DWORD dwFortressID, DWORD dwGuildID);
    // sub_635440 (__stdcall manager, fortress ID; guild in esi; sub_4C93D0): IsAllianceGuild of
    // the fortress for the guild (0: FALSE).
    BOOL Sub635440(DWORD dwFortressID, DWORD dwGuildID);
    // sub_6353C0 (fortress ID in eax; __stdcall manager, kind; sub_4C93D0): sub_620310 of the
    // fortress with the kind (1, 2 or 4), FALSE without the fortress.
    BOOL Sub6353C0(DWORD dwFortressID, int nKind);
    // sub_635470 (manager in eax, guild ID in ebx): the guild may change its members while a
    // siege runs.
    BOOL Sub635470(DWORD dwGuildID);
    // sub_635190 (fortress in eax, player in edi; manager, stream pushed; sub_4E05A0): FALSE
    // when nothing was written.
    BOOL Sub635190(CMsgStream* pStream, DWORD dwFortress, CGObjPC* pPC);
    // sub_635170 (fortress in eax; manager, stream pushed; sub_4E0680).
    void Sub635170(CMsgStream* pStream, DWORD dwFortress);
    // sub_6351C0 (fortress in eax; manager, player, stream pushed; sub_4E0750): FALSE when
    // nothing was written.
    BOOL Sub6351C0(CGObjPC* pPC, CMsgStream* pStream, DWORD dwFortress);
    // Fortress ID in eax, the manager and the ID pushed: sub_635130 the siege object of the
    // fortress is saved (asserted without one); sub_635100 the siege object is removed;
    // sub_634F90 the structure of the RefEventStructID is saved.
    void SaveObject(DWORD dwFortressID, DWORD dwObjectID);
    void RemoveObject(DWORD dwFortressID, DWORD dwObjectID);
    void SaveStruct(DWORD dwFortressID, DWORD dwRefEventStructID);
    // The combat hooks (GObjCombat.cpp), the fortress ID in eax unless noted:
    // sub_634F60 (the manager and the RefEventStructID pushed): a structure of type 6 is
    // destroyed; sub_634FD0 (all pushed): a structure of type 5 is destroyed; sub_6352C0
    // (attacker in ecx, damage in ebx, manager pushed): a structure of type 1 is hit;
    // sub_6317D0 (attacker in eax; the manager, the character and the damage pushed);
    // sub_635290 (the manager, the attacker and the killed character pushed): a kill in a
    // siege; sub_631050 (all pushed): the kill of a character with a siege entry.
    void Sub634F60(DWORD dwFortressID, DWORD dwRefEventStructID);
    void Sub634FD0(DWORD dwFortressID, DWORD dwRefEventStructID);
    void Sub6352C0(DWORD dwFortressID, CGObjChar* pAttacker, int nDamage);
    void Sub6317D0(CGObjChar* pAttacker, CGObjChar* pChar, int nDamage);
    void Sub635290(DWORD dwFortressID, CGObjChar* pAttacker, CGObjChar* pChar);
    void Sub631050(DWORD dwFortressID, CGObjChar* pAttacker, CGObjChar* pChar, void* pEntry);

private:
    FortressMap             m_mapFortress;  // +04
    DWORD                   m_dw10;         // +10
    // +14: elements of 0x0C bytes destroyed by sub_6397A0 (a container; the element type comes
    // with the chunk that fills it).
    std::vector<std::list<DWORD> > m_vec14;
    std::map<DWORD, void*>  m_map24;        // +24
    std::map<DWORD, void*>  m_map30;        // +30 node 0x28 (the value type is open)
    DWORD                   m_dw3C;         // +3C 1
};

C_ASSERT(sizeof(CSiegeFortressMgr) == 0x40);

// The job table of GObjPC_Siege.cpp.
typedef int (CSiegeFortressMgr::*SIEGE_NPC_JOB)(CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);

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
