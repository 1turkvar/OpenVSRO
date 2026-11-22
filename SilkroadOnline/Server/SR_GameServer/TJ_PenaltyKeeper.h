#pragma once

#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <map>
#include <set>

#include "BSLib/ChunkAllocator.h"

class CGObjPC;
class CInstanceTimedJob;
class CSkillData;
struct PC_BLOCK_1F40;

// CoolTime.cpp: the cool times of a player (CGObjPC +0x1F40). The running cool times of the
// item reference objects (by RefObjID), of the skills (by skill ID) and of the cool time groups
// (the bytes of an item's CoolTimeID, a skill's byte +0x8F) are sCoolTimeInfo entries; the long
// ones (5 minutes and more, sub_64C320) are kept in a CInstanceTimedJob record with JobID 100
// whose TimeToKeep holds one bit per used slot (the Data columns).

// sCoolTimeInfo (0x14 bytes; free list CQue<sCoolTimeInfo*>, vftable of the CQue 0xB04ADC).
struct sCoolTimeInfo
{
    // sub_64B7C0 (__thiscall; block pushed): the item cool time leaves its record slot (kind 1:
    // Data1 .. Data5, kind 2: Data6 .. Data8 and Serial64); a record with slots left is written
    // back (AQ_BrutalQuery), an empty one leaves the record set of the block. The record
    // pointer is kept.
    void ReleaseItemRecord(PC_BLOCK_1F40* pBlock);
    // sub_64B930 (__thiscall; block pushed): the same for a skill cool time (kinds 1, 2, 4, 8
    // with two Data columns each, 0x10 Serial64); the record pointer becomes NULL.
    void ReleaseSkillRecord(PC_BLOCK_1F40* pBlock);

    DWORD               dwKind;             // +00 the record slot (0: none)
    DWORD               dwDuration;         // +04 ms, 0: over
    DWORD               dwStartTick;        // +08
    BYTE                byGroup;            // +0C the low byte of the cool time ID
    BYTE                ab0D[3];            // +0D
    CInstanceTimedJob*  pRecord;            // +10
};

C_ASSERT(sizeof(sCoolTimeInfo) == 0x14);

// The cool time block of a player (0x60; ctor sub_64B140, dtor sub_64B2C0). Its class name is not
// known.
struct PC_BLOCK_1F40
{
    typedef std::map<DWORD, sCoolTimeInfo*>             CoolTimeMap;
    typedef stdext::hash_map<BYTE, sCoolTimeInfo*>      GroupMap;

    PC_BLOCK_1F40();                            // sub_64B140
    ~PC_BLOCK_1F40();                           // sub_64B2C0

    // sub_64C040 (CoolTimeID in eax; block, RefObjID pushed): TRUE when the cool time of the
    // first group byte of the ID that has a running entry is over (the entry is ended and the
    // group's slot set to NULL), or of the RefObjID without a CoolTimeID; FALSE while it runs.
    BOOL IsCoolTimeOver(int nCoolTimeID, DWORD dwRefObjID);
    // sub_64C1A0 (skill in eax; block, flag, bAnySkill pushed): TRUE when the skill may be used
    // as far as the cool times go: not a usable skill of the player (unless bAnySkill) or no
    // reuse delay; FALSE during the common delay (+0x50 / +0x54), with nFlag for a chain start
    // skill (activity 2, duration, no chain code) during +0x58 / +0x5C, or while the cool time
    // of the skill's group (+0x8F) or of the skill runs.
    BOOL IsSkillReady(const CSkillData* pSkill, int nFlag, BYTE bAnySkill);

    // sub_64B340 (__stdcall; CGObjPC::vf214): back to the empty state: the owner and the four
    // delay values cleared, every item / skill cool time back to its pool, the record set and
    // the three maps emptied. Returns 1 (the caller ignores it).
    void Clear();
    // sub_64BAE0 (__stdcall; CGObjPC::vf391): 0x3077 to the owner: the item cool times (count
    // BYTE, then RefObjID / duration of every entry with a record), the same for the skill cool
    // times. eax: the owner's SendMsgToPeer result (the caller ignores it).
    // BUG(GS-2050): the counts are the map sizes, the entries without a record are not written.
    void OnEnterWorld();
    // sub_64CC40 (block in eax; sub_59A680 with the owner +0x1F40): the common and chain delays
    // (+0x50 .. +0x5C) cleared. Returns the block.
    PC_BLOCK_1F40* ResetDelays();
    // Provided by later chunks: sub_64C320 (in ecx; chunk 83) starts the cool time of an item,
    // sub_64C700 (in ecx, skill in edx; chunk 19) the reuse delay of a skill.
    void StartItemCoolTime(DWORD dwRefObjID, int nCoolTimeID, int nCoolTime, __int64 nSerial);
    void StartSkillCoolTime(const CSkillData* pSkill);

    CGObjPC*                        m_pOwner;           // +00
    std::set<CInstanceTimedJob*>    m_setRecord;        // +04 the JobID 100 records
    CoolTimeMap                     m_mapItem;          // +10 by RefObjID
    CoolTimeMap                     m_mapSkill;         // +1C by skill ID
    GroupMap                        m_mapGroup;         // +28 by group byte
    DWORD                           m_dwCommonTick;     // +50
    DWORD                           m_dwCommonDelay;    // +54
    DWORD                           m_dwChainTick;      // +58
    DWORD                           m_dwChainDelay;     // +5C
};

C_ASSERT(FIELD_OFFSET(PC_BLOCK_1F40, m_mapItem) == 0x10);
C_ASSERT(FIELD_OFFSET(PC_BLOCK_1F40, m_mapGroup) == 0x28);
C_ASSERT(FIELD_OFFSET(PC_BLOCK_1F40, m_dwCommonTick) == 0x50);
C_ASSERT(sizeof(PC_BLOCK_1F40) == 0x60);

// The pool of the cool time entries (0xD159F8; its free list is the CQue<sCoolTimeInfo> of
// 0xD15A04). Provided by a later chunk with its initializer.
extern CChunkAllocatorST<sCoolTimeInfo> g_CoolTimeInfoPool;
