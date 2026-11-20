#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <set>
#include <vector>

#include "BSNet/Session.h"
#include "GameServer/AsyncJob.h"
#include "GameServer/GCharAbnormalStatusMgr.h"     // Provided by GS24 (branch wt/gs24)
#include "GameServer/GObjMobile.h"                 // Provided by GS20b (branch wt/gs20b)
#include "GameServer/ObjRelation.h"
#include "GameServer/ScheduledCallbackerM.h"

class CCmdSource;
class CGItem;
class CGStorageOP;
class CInstanceChar;
class CMsg;

// GObjChar.cpp: the character (CGObjChar), the base of the players, the NPCs, the monsters, the
// COS and the siege objects: HP / MP, the motion and body states, the scheduler, the command
// source, the class link, the share of the party and the helpers of its parts.
// GObjChar_Recover (GObjExtern.h), GObjPC_PumpNetMsg (GameExtern.h) and GObjChar_4AAB60 ..
// GObjChar_4AABD0 (GMsgFilter.h) are defined in GObjChar.cpp.

// The pointers to members of CGObjChar (scheduler callbacks) are 8 bytes (two bases).
class __multiple_inheritance CGObjChar;

// The characters are linked in CClassLink<CGObjChar> (0xC825F0 .. 0xC82604); its Unlink
// (sub_4AB4B0) asserts a list without a head.
template <>
struct CClassLinkTraits<CGObjChar>
{
    enum { bAssertHead = 1 };
};

// ---------------------------------------------------------------------------------------------
// The party data the share slots read (owned by the party part).

#pragma pack(push, 1)
// slot 76 (GetPartyInfo) of a character fills it (0x21 bytes, sub_4A7630 / sub_4A7680 are the
// constructor and destructor: only the vector is initialised).
struct GOBJ_PARTY_INFO
{
    BYTE                    ab00[0x0C];     // +00
    BYTE                    byFlags;        // +0C bit 0: a party, bit 1: shared
    BYTE                    ab0D[4];        // +0D
    std::vector<DWORD>      vecMemberJID;   // +11
};

// The share of a party (0x16 bytes, sub_4A65D0 / sub_4A7BB0): the members in turn (kind 0),
// or by the slots of the members.
struct GOBJ_PARTY_SHARE
{
    GOBJ_PARTY_SHARE()
    {
        byNext = 0;
        byKind = 0;
        dw02 = 0;
    }

    BYTE                    byNext;         // +00 the next member of kind 0
    BYTE                    byKind;         // +01 0 .. 5
    DWORD                   dw02;           // +02 passed to slot 424 of the member
    std::vector<DWORD>      vecMemberJID;   // +06
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(GOBJ_PARTY_INFO, byFlags) == 0x0C);
C_ASSERT(FIELD_OFFSET(GOBJ_PARTY_INFO, vecMemberJID) == 0x11);
C_ASSERT(sizeof(GOBJ_PARTY_INFO) == 0x21);
C_ASSERT(FIELD_OFFSET(GOBJ_PARTY_SHARE, vecMemberJID) == 0x06);
C_ASSERT(sizeof(GOBJ_PARTY_SHARE) == 0x16);

// ---------------------------------------------------------------------------------------------
// The parts of a character owned by other dumps (declared here with what this part calls).

// Provided by GS27: the parameter block of a character (+0x1EC, 0x814 bytes; ctor sub_4B33E0,
// Init sub_4B3450, Release sub_4B3460, Get sub_4B3740 = GObjChar_GetRefParam of GObjExtern.h,
// Set sub_4B3510 / Remove sub_4B3570 = ParamBlock_Set / ParamBlock_Remove of GS24, Reset
// sub_4B3780). Its destructor (sub_4A6640) is GS25's.
class CGCharParamBlock
{
public:
    CGCharParamBlock();                                     // sub_4B33E0 (block in eax)
    // sub_4A6640 (__stdcall): Release, then the list +0x804.
    ~CGCharParamBlock()
    {
        Release();
    }

    void Init(CGObjChar* pOwner);                           // sub_4B3450 (block in eax)
    void Release();                                         // sub_4B3460 (__stdcall)
    void Reset();                                           // sub_4B3780 (__stdcall)

public:
    BYTE                m_ab000[0x804];     // +000
    std::list<DWORD>    m_list804;          // +804 (element type: GS27)
    DWORD               m_dw810;            // +810
};

C_ASSERT(FIELD_OFFSET(CGCharParamBlock, m_list804) == 0x804);
C_ASSERT(sizeof(CGCharParamBlock) == 0x814);

// Provided by GS62: the skill block of a character (+0xA30, 0x300 bytes).
class CGCharSkillBlock
{
public:
    CGCharSkillBlock();                                     // sub_599F10
    ~CGCharSkillBlock();                                    // sub_59A420

    void UpdateCast();                                      // sub_59E840 (block in edi)
    void Update();                                          // sub_59BB80
    void Release();                                         // sub_59C820 (__stdcall)
    void WriteToStream(CByteStream* pStream, int nMode);    // sub_59CDC0 (block in eax, stream in esi)
    void StopAll();                                         // sub_5A0100 (__stdcall)
    void Stop(int nZero);                                   // sub_59FF80
    BOOL IsIncompatibleWith(CGObjChar* pChar);              // sub_59E130 (block, character)

    BYTE                m_ab000[0x1D8];     // +000
    void*               m_pCasting;         // +1D8 (+0x18 -> +8 -> BYTE +0x65)
    BYTE                m_ab1DC[0x38];      // +1DC
    DWORD               m_dw214;            // +214 slot 360
    BYTE                m_ab218[0x300 - 0x218];
};

C_ASSERT(FIELD_OFFSET(CGCharSkillBlock, m_pCasting) == 0x1D8);
C_ASSERT(sizeof(CGCharSkillBlock) == 0x300);

// sub_5A1A20 (chance in eax, block in edx, flags in ecx; GS24's SkillBlock_Roll): TRUE when the
// roll succeeds.
BOOL SkillBlock_Roll(int nChance, void* pBlock, DWORD dwFlags);

// Provided by GS26: CGCharAutoCommandActor (+0x1BC0, 0x34 bytes) and CGCharAutoNavigator
// (+0x1BF4, 0x1C bytes) of a character.
class CGCharAutoCommandActor
{
public:
    CGCharAutoCommandActor();                               // sub_4AC9F0
    virtual ~CGCharAutoCommandActor();                      // sub_4ACB70

    void Init(CGObjChar* pOwner);                           // GetTickCount_wrap_6 (in esi, eax)
    void Release() {}                                       // NoOp_3
    void Update(DWORD* pOut);                               // sub_4AD7A0 (in esi, out in ebx)
    void Stop(BOOL bFlag);                                  // sub_4AD320 (in eax)

    BYTE                m_ab04[0x30];       // +04
};
C_ASSERT(sizeof(CGCharAutoCommandActor) == 0x34);

class CGCharAutoNavigator
{
public:
    CGCharAutoNavigator();                                  // sub_4B02D0
    virtual ~CGCharAutoNavigator();                         // sub_4B0310

    void SetOwner(CGObjChar* pOwner);                       // CGObjChar::SetField_0x4
    void Release();                                         // sub_4B0320 (in eax)
    void Update();                                          // sub_4B0490 (in ebx)
    void Stop(BOOL bFlag);                                  // sub_4B03F0 (in eax)

    BYTE                m_ab04[0x18];       // +04
};
C_ASSERT(sizeof(CGCharAutoNavigator) == 0x1C);

// Provided by GS27 / GS28: CGStorage (0x24 bytes in a character; +0x14 the owner).
class CGStorage
{
public:
    CGStorage();                                            // sub_4B74E0
    ~CGStorage();                                           // CGStorage::dtor

    void Clear();                                           // sub_4B75D0 (__stdcall)
    void* GetSlot(int nSlot);                               // sub_4B8000
    void* GetFirst(int nZero);                              // sub_4B8970
    void* FindItem(void* pArg, int nSlot);                  // sub_4B90D0

    BYTE                m_ab00[0x14];       // +00
    CGObjChar*          m_pOwner;           // +14
    BYTE                m_ab18[0x0C];       // +18
};
C_ASSERT(FIELD_OFFSET(CGStorage, m_pOwner) == 0x14);
C_ASSERT(sizeof(CGStorage) == 0x24);

// The bits of the dirty flags +0xA0E (sub_4A87D0 ORs its argument; slot 211 calls slot 313 while
// set, 0x100: the abnormal states changed).
enum
{
    GOBJCHAR_DIRTY_ABNORMAL = 0x100,
};

// ---------------------------------------------------------------------------------------------
// CGObjChar (vftable 0xAEC0A4, 397 slots; CBase at +4 with vftable 0xAEC6DC): runtime class
// 0xADEB7C ("CGObjChar", 0x1CA0 bytes, no factory, base CGObjMobile). Slots 310, 333, 346 and
// 362 are pure. The bodies of slots 306, 307, 317, 318, 356, 357, 394 .. 396 are of GS45, of
// slots 376 .. 385 of GS26.

class CGObjChar : public CGObjMobile
{
    BS_DECLARE_RUNTIME_CLASS(CGObjChar)                 // CBase slot 0 (0x4A6A40)

public:
    // sub_4A6AD0 (__stdcall; CGObjNPC::ctor, CGObjPC::ctor)
    CGObjChar();
    // sub_4A6C60 (CBase slot 1 0x4AC6E0, the deleting destructor; CGObjNPC / CGObjPC dtor)
    virtual ~CGObjChar();

    // sub_4A6DC0 (slot 0): CGObjMobile::Reset, the four schedules, the fields.
    virtual void Reset();                                   // 0
    // CGObjChar::vf59 (0x4A66D0): the name of the record (slot 11).
    virtual const char* GetCharName();                      // 59
    // CGObjChar::vf63 / vf64 (0x4AA590 / 0x4AA5B0): bytes 2 / 3 of the life state block.
    virtual BYTE GetMotionState();                          // 63
    virtual BYTE GetBodyMode();                             // 64
    // CGObjChar::vf65 (0x4AA5C0): the parameter of the parameter block.
    virtual float GetParam(WORD wParam);                    // 65
    // CGObjChar::vf66 / vf67 (0x4AA5E0 / 0x4AA5F0): HP / MP of the record.
    virtual int GetCurHP();                                 // 66
    virtual int GetCurMP();                                 // 67
    // CGObjChar::vf68 / vf69 (0x4A6830 / 0x4A6850): parameters 3 / 4.
    virtual int GetMaxHP();                                 // 68
    virtual int GetMaxMP();                                 // 69
    // CGObjChar::vf73 (0x4A6870): parameter 0.
    virtual BYTE GetLevel();                                // 73
    virtual void OutputChatMsg(const char* pszFormat, ...) {} // 87 (nullsub 0x66B100)
    // CGObjChar::vf92 (0x4AABF0): asserts.
    virtual BOOL OffsetExpPoint(int nArg1, DWORD dwValue, int nArg3, int nArg4, int nArg5,
                                int nArg6);                 // 92
    // CGObjChar::vf124 (0x4A9C80)
    virtual BYTE SetLifeState(BYTE byState, BYTE byArg2, float fTime); // 124
    // CGObjChar::vf125 (0x4A81D0): event 15 to the command source of a non-player.
    virtual void SetChangeObjActiveState();                 // 125
    // CGObjChar::vf130 (0x4AA600): the roll of the skill block.
    virtual int Zoe(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4); // 130
    // CGObjChar::vf147 (0x4A66E0): CharGender of the reference.
    virtual BYTE GetGender();                               // 147
    // CGObjChar::vf149 (0x4AA680): drops a new item at the character.
    virtual int ForceDropItem(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4, DWORD dwArg5,
                              DWORD dwArg6, DWORD dwArg7, DWORD dwArg8); // 149
    // CGObjChar::vf156 (0x4A9550)
    virtual BOOL SetAvailableInteractionPerGObj(DWORD dwArg1); // 156
    // CGObjChar::vf172 (0x4A8260): CGObj::EnterWorld, then the last place.
    virtual BOOL EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2, float f,
                            DWORD dwFlag);                  // 172
    virtual int REH_OnTrapped(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3) { return 0; } // 184
    // CGObjChar::vf194 (0x4A8770)
    virtual BOOL ConsumeHpMp(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 194
    // CGObjChar::vf197 (0x4A9F40)
    virtual BOOL UpdateHwanLevel(DWORD dwArg1);             // 197
    // CGObjChar::vf198 (0x4A9FC0)
    virtual BOOL SetBodyMode(BYTE byArg1, BYTE byArg2, float fArg3, DWORD dwArg4); // 198
    // CGObjChar::vf211 (0x4A88F0)
    virtual void Update(float fElapsed);                    // 211
    // CGObjChar::vf212 (0x4A6F40)
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    // CGObjChar::vf214 (0x4A72E0)
    virtual void Release();                                 // 214
    // CGObjChar::vf215 (0x4A8310)
    virtual void vf215();                                   // 215
    // CGObjChar::vf219 (0x4A8680): slot 9 of the world context controller.
    virtual void vf219();                                   // 219
    // CGObjChar::vf227 (0x4A95A0)
    virtual void WriteAvailableInteractions(DWORD dwArg1, CMsg* pMsg); // 227
    // CGObjChar::vf291 / vf292 (0x4A9C70 / 0x4A9C60): CGObjMobile's.
    virtual BYTE vf291(CMsg* pMsg);                         // 291
    virtual void vf292(CMsg* pMsg, BYTE byValue);           // 292
    // CGObjChar::vf293 (0x4A9B70)
    virtual void vf293(CByteStream* pStream, int nMode);    // 293
    // CGObjChar::vf299 (0x4A9410): the link, then slot 323 with 1 (CGObj's is not called).
    virtual void SetRegionLink(void* pLink, DWORD dwArg2);  // 299
    // CGObjChar::vf300 (0x4A9430)
    virtual void StopMove(float fAngle, int nArg2);         // 300
    // CGObjChar::vf303 (0x4AA3C0)
    virtual void SetSpeedMode(BYTE byMode);                 // 303

    // The slots of CGObjChar
    virtual int vf306();                                    // 306 GS45 (0x529DE0)
    virtual int vf307();                                    // 307 GS45 (0x52D010)
    // CGObjChar::vf308 (0x4A72B0): the command source (asserted to be unset).
    virtual BOOL SetCmdSource(CCmdSource* pSource);         // 308
    // CGObjChar::vf309 (0x4AAC00)
    virtual int vf309(const DWORD* pTarget, int nFlag);     // 309
    // The mask and the levels of the abnormal states (GS24, CGCharAbnormalStatusMgr).
    virtual void WriteVitalInfo(BYTE byMode, CMsg* pMsg) = 0; // 310
    virtual void vf311(DWORD dwArg1) {}                     // 311 (nullsub 0x9BF500)
    // sub_4A66B0 (0x4A66B0): asserts.
    virtual void vf312(DWORD dwArg1, DWORD dwArg2);         // 312
    // CGObjChar::vf313 (0x4A8510): the HP / MP / abnormal change message (0x3057).
    virtual BYTE SendVitalChange();                         // 313
    // CGObjChar::vf314 (0x4AA410): the walk / run speeds (0x30D0).
    virtual void UpdateSpeed();                             // 314
    // CGObjChar::vf315 (0x4AA530): parameter 140 (0x3200).
    virtual void SendParam140();                            // 315
    // CGObjChar::vf316 (0x4A73F0)
    virtual void vf316(CGObjChar* pChar, DWORD dwFlags);    // 316
    virtual int vf317(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5); // 317 GS45
    virtual int vf318(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5); // 318 GS45
    // CGObjChar::vf319 (0x4A7500): slot 10 of the world context controller.
    virtual int vf319(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5); // 319
    // CGObjChar::vf320 (0x4A7180): the save of a player or a COS.
    virtual void BackupDB(int nArg1, int nArg2, DWORD dwGameID); // 320
    virtual int vf321() { return 1; }                       // 321 (0x5ECFD0)
    virtual void vf322(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3) {} // 322 (nullsub 0x934DA0)
    // CGObjChar::vf323 (0x4A8660): the relation manager notifies.
    virtual void NotifyRelations(DWORD dwFlags);            // 323
    // CGObjChar::vf324 / vf325 / vf326 (0x4A7540 / 0x4A76F0 / 0x4A7C20): the event of a
    // kill (4, 53) or a pick (6) for the target or the party.
    virtual void vf324(CGObjChar* pTarget, BYTE byKind);    // 324
    virtual void vf325(CGObjChar* pTarget, BYTE byKind);    // 325
    virtual void vf326(GOBJ_PARTY_SHARE* pShare, CGObjChar* pTarget, BYTE byKind, int nArg4); // 326
    // CGObjChar::vf327 (0x4A80B0): the two objects in one world and 1000 apart at most.
    virtual BOOL IsInShareRange(CGObj* pObj1, CGObj* pObj2); // 327
    // CGObjChar::vf328 (0x4A81B0): the next member, 0 after the last.
    virtual BYTE NextShareIndex(BYTE byIndex, BYTE byCount); // 328
    virtual int vf329(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3) { return 0; } // 329 (0x4A66C0)
    virtual int vf330(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3) { return 0; } // 330 (0x4A66C0)
    virtual void vf331(DWORD dwArg1, DWORD dwArg2) {}       // 331 (nullsub 0x9371F0)
    // CGObjChar::vf332 (0x4A68B0): slot 13 of the record.
    virtual int GetRefObjDword250();                        // 332
    virtual int vf333(DWORD dwArg1) = 0;                    // 333
    virtual void vf334() {}                                 // 334 (nullsub 0x66B100)
    virtual int vf335() { return 0; }                       // 335 (0x559C70)
    virtual int vf336() { return 0; }                       // 336 (0x559C70)
    virtual int vf337() { return 0; }                       // 337 (0x559C70)
    virtual int vf338() { return 0; }                       // 338 (0x559C70)
    virtual int vf339(DWORD dwArg1) { return 0; }           // 339 (0x537ED0)
    virtual int vf340(DWORD dwArg1) { return 0; }           // 340 (0x537ED0)
    virtual int vf341(DWORD dwArg1) { return 0; }           // 341 (0x537ED0)
    // CGObjChar::vf342 (0x4A9DF0): byte 4 of the life state block.
    virtual void vf342(BYTE byValue);                       // 342
    // CGObjChar::vf343 (0x4A9D00)
    virtual void SetMotionState(BYTE byState, BYTE byNext, float fTime); // 343
    // CGObjChar::vf344 (0x4A68C0): BCRadius of the reference.
    virtual WORD GetBCRadius();                             // 344
    // CGObjChar::vf345 (0x4A83F0)
    virtual void vf345();                                   // 345
    virtual void vf346(DWORD dwArg1) = 0;                   // 346
    virtual int vf347() { return 0; }                       // 347 (0x559C70)
    // CGObjChar::vf348 (0x4AA340)
    virtual void vf348(BYTE byValue);                       // 348
    virtual int vf349(DWORD dwArg1) { return 1; }           // 349 (0x677A00)
    // CGObjChar::vf350 .. vf354 (0x4A68E0 .. 0x4A6930): the two storages of the character.
    virtual void* GetStorage1Slot(int nSlot);               // 350
    virtual void* GetStorage1First();                       // 351
    virtual int vf352(DWORD dwArg1) { return 1; }           // 352 (0x677A00)
    virtual void* GetStorage2Slot(int nSlot);               // 353
    virtual void* GetStorage2First();                       // 354
    // CGObjChar::vf355 (0x4A98A0)
    virtual int vf355(int nArg, BYTE byValue);              // 355
    virtual int vf356(DWORD dwArg1);                        // 356 GS45 (0x5299E0)
    virtual int vf357(DWORD dwArg1);                        // 357 GS45 (0x52CAB0, jumps to 356)
    virtual void OnCmd(CMsg* pMsg) {}                       // 358 (nullsub 0x9BF500)
    virtual float vf359() { return 1.0f; }                  // 359 (0x9A7330)
    // CGObjChar::vf360 (0x4AAB40)
    virtual BOOL vf360();                                   // 360
    // CGObjChar::vf361 (0x4A8D20): the last place, then the position (0x3028).
    virtual void vf361();                                   // 361
    virtual void vf362() = 0;                               // 362
    virtual void vf363() {}                                 // 363 (nullsub 0x66B100)
    virtual void vf364() {}                                 // 364
    virtual void vf365() {}                                 // 365
    virtual void vf366() {}                                 // 366
    virtual void vf367() {}                                 // 367
    virtual void vf368() {}                                 // 368
    virtual void vf369(DWORD dwArg1, DWORD dwArg2) {}       // 369 (nullsub 0x9371F0)
    // CGObjChar::vf370 (0x4AAF00)
    virtual void vf370();                                   // 370
    virtual int vf371() { return 1; }                       // 371 (0x5ECFD0)
    virtual int vf372() { return 1; }                       // 372 (0x5ECFD0)
    virtual void vf373(DWORD dwArg1, DWORD dwArg2) {}       // 373 (nullsub 0x9371F0)
    virtual int vf374() { return 0; }                       // 374 (0x559C70)
    virtual int vf375(DWORD dwArg1) { return 0; }           // 375 (0x537ED0)
    // GS26 (0x4B0D70 .. 0x4B21E0)
    virtual int vf376(CMsg* pMsg);                          // 376
    virtual int vf377(CMsg* pMsg);                          // 377
    virtual int vf378(DWORD dwArg1);                        // 378
    virtual int vf379(DWORD dwArg1);                        // 379
    virtual int vf380(DWORD dwArg1);                        // 380
    virtual int vf381(DWORD dwArg1);                        // 381
    virtual int vf382(DWORD dwArg1);                        // 382
    virtual int vf383(DWORD dwArg1);                        // 383
    virtual int vf384(DWORD dwArg1);                        // 384
    virtual int vf385(DWORD dwArg1);                        // 385
    // sub_825E50 (0x825E50): asserts.
    virtual void vf386(DWORD dwArg1);                       // 386
    virtual WORD vf387(DWORD dwArg1) { return 2; }          // 387 (0x4A6980)
    // CGObjChar::vf388 (0x4AA310): the message filter.
    virtual int FilterMsg(CMsg* pMsg);                      // 388
    // CGObjChar::vf389 (0x4A69A0): linked in the class list.
    virtual void LinkClass();                               // 389
    // CGObjChar::vf390 (0x4AB3D0)
    virtual void OnRemoveRequested();                       // 390
    // CGObjChar::vf391 (0x4A73D0): linked in the class list; 1.
    virtual int OnTownGuardCreated();                       // 391
    virtual int vf392(DWORD dwArg1) { return 1; }           // 392 (0x677A00)
    // CGObjChar::vf393 (0x4AA640): slot 5 of the world context controller.
    virtual int vf393(int nArg1, int nArg2, int nArg3);     // 393
    virtual int vf394(int nArg1, int nArg2, int nArg3);     // 394 GS45 (0x5291D0)
    virtual int vf395(int nArg1, int nArg2, int nArg3);     // 395 GS45 (0x52BF80, jumps to 394)
    virtual int vf396(int nArg1, int nArg2, int nArg3);     // 396 GS45 (0x528D70)

    // Non-virtual helpers of GObjChar.cpp
    CInstanceChar* GetCharRecord()
    {
        return (CInstanceChar*)m_pRecord;
    }
    // sub_4A66F0 / sub_4A6790 (value in eax, character in esi): HP / MP clamped to 0 .. max
    // (a negative max logs the CLAMP line 364 / 369 of GObjChar.h).
    void SetCurHP(int nHP);
    void SetCurMP(int nMP);
    // sub_4A6940 (CGObjChar::vf377): the place becomes the last place.
    void SaveLastPlace();
    // sub_4A6990 (schedule 0.3 s): the asynchronous jobs.
    void UpdateAsyncJobs();
    // sub_4A8340 (character in eax, kind in ebx): the state change message (0x30BF).
    void SendStateChange(int nKind, BYTE byValue);
    // sub_4A8420 (schedule 5 s): a character away from its last place moves back (slot 361).
    void CheckLastPlace();
    // sub_4A87D0 (HP in eax, character in ecx): adds HP / MP and sets the dirty flags when they
    // changed.
    WORD OffsetHPMP(int nHP, int nMP, WORD wFlags);
    // sub_4A86A0 (__stdcall): HP / MP reduced by parameters 143 / 144, then OffsetHPMP.
    WORD Recover(int nHP, int nMP, WORD wFlags);
    // sub_4A8AD0 (__stdcall): the commands of the source.
    void PumpCmds();
    // sub_4A8C80: farther than fDist from the last place.
    BOOL IsAwayFromLastPlace(float fDist);
    // sub_4A98D0 (character in eax, argument in esi): slot 3 of the world context controller.
    int CallController3(int nArg);
    // sub_4A9900 (schedule 0.3 s): the skill block and the abnormal states.
    void UpdateStates();
    // sub_4A9A10 / sub_4A9A90 (character in edi): the rolls of the skill part on the
    // equipment slots 6 / 7 (slot 312).
    void RollStorageState(const int* pnArgs);
    void RollBeserkState(BYTE byKind, int nLevel);
    // sub_4A9E20 (character in esi): the hwan level of the record.
    void SetRecordHwanLevel(BYTE byLevel);
    // sub_4A9F70 (character in eax): the hwan level message (0x30DF).
    void SendHwanLevel(BYTE byLevel);
    // sub_4AAB60 (character in ecx) and its tests (character in eax).
    BYTE GetRestrictState();
    BOOL IsFrozenState();
    BOOL IsStatus14State();
    BOOL IsStatus6State();
    // sub_4AB030 / sub_4AB060 (character in esi / ebx): the parameters of a hwan bonus.
    void ApplyHwanBonus(DWORD dwKind, float fValue);
    void RemoveHwanBonus(DWORD dwKind);
    // sub_4AB240 (__stdcall): the mask and the highest level of the modifiers.
    void RecalcModifiers();
    // sub_4AB2F0 / sub_4AB350 / sub_4AB390: the binding option operators 1 .. 3.
    void CreateBindingOptionOP(BYTE byIndex);
    void ReleaseBindingOptionOP(BYTE byIndex);
    void* GetBindingOptionOP(int nIndex);

    // Provided by GS26: the scheduler callbacks (0x4AC6B0 .. 0x4AC710).
    void OnSchedule1s();                                    // sub_4AC6B0
    void OnSchedule30s();                                   // sub_4AC6C0
    void OnSchedule10s();                                   // sub_4AC6D0
    void OnSchedule4s();                                    // sub_4AC6F0
    void OnSchedule60s();                                   // sub_4AC700
    void OnSchedule600s();                                  // sub_4AC710

public:
    CClassLink<CGObjChar>               m_Link;             // +178 slots 389 / 391
    CCmdSource*                         m_pCmdSource;       // +188 slot 308
    CScheduledCallbackerM<CGObjChar>    m_Scheduler;        // +18C
    CGObjRelationMgr                    m_RelationMgr;      // +1A0
    CAsyncJobMgr                        m_AsyncJobMgr;      // +1D8
    CGCharParamBlock                    m_Param;            // +1EC
    int                                 m_nLastHP;          // +A00 slot 313
    int                                 m_nLastMP;          // +A04
    DWORD                               m_dwLastAbnormal;   // +A08
    BYTE                                m_bySendAbnormal;   // +A0C
    BYTE                                m_padA0D;           // +A0D
    WORD                                m_wDirty;           // +A0E slot 211 sends while set
    GOBJ_PLACE                          m_LastPlace;        // +A10
    DWORD                               m_dwA28;            // +A28
    BYTE                                m_byA2C;            // +A2C 1 after slot 0
    BYTE                                m_byA2D;            // +A2D 1 after slot 0
    BYTE                                m_padA2E[2];        // +A2E
    CGCharSkillBlock                    m_SkillBlock;       // +A30
    CGCharAbnormalStatusMgr             m_AbnormalStatus;   // +D30
    CGCharAutoCommandActor              m_AutoCommandActor; // +1BC0
    CGCharAutoNavigator                 m_AutoNavigator;    // +1BF4
    CGStorage                           m_Storage1;         // +1C10 slots 350 / 351
    CGStorage                           m_Storage2;         // +1C34 slots 353 / 354
    BYTE                                m_byHwanLevel;      // +1C58 slot 197
    BYTE                                m_pad1C59[3];       // +1C59
    void*                               m_apBindingOptionOP[4]; // +1C5C 1 .. 3 used
    BYTE                                m_byAllowFilter;    // +1C6C slot 355
    BYTE                                m_pad1C6D[3];       // +1C6D
    DWORD                               m_dw1C70;           // +1C70
    DWORD                               m_dw1C74;           // +1C74
    std::set<BYTE>                      m_setInteractionPerGObj; // +1C78 slots 156 / 227
    BOOL                                m_bModified;        // +1C84 sub_4AB100
    DWORD                               m_dwModifierMask;   // +1C88 OR of the modifiers
    DWORD                               m_dwModifierMax;    // +1C8C highest of the modifiers
    std::vector<void*>                  m_vecModifier;      // +1C90 (+0x304 of each: mask, level)
};

C_ASSERT(FIELD_OFFSET(CGObjChar, m_Link) == 0x178);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_pCmdSource) == 0x188);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_Scheduler) == 0x18C);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_RelationMgr) == 0x1A0);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_AsyncJobMgr) == 0x1D8);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_Param) == 0x1EC);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_nLastHP) == 0xA00);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_wDirty) == 0xA0E);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_LastPlace) == 0xA10);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_SkillBlock) == 0xA30);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_AbnormalStatus) == 0xD30);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_AutoCommandActor) == 0x1BC0);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_AutoNavigator) == 0x1BF4);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_Storage1) == 0x1C10);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_byHwanLevel) == 0x1C58);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_apBindingOptionOP) == 0x1C5C);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_setInteractionPerGObj) == 0x1C78);
C_ASSERT(FIELD_OFFSET(CGObjChar, m_vecModifier) == 0x1C90);
C_ASSERT(sizeof(CGObjChar) == 0x1CA0);

// ---------------------------------------------------------------------------------------------
// Helpers of the other parts in GObjChar.cpp

// sub_4A69B0 (name in esi, __stdcall item): the CreaterName column of the item record.
void GItem_SetCreaterName(const char* pszName, CGItem* pItem);
// sub_4A6A50 (type in eax): the static storage operator of the type (-1 .. 6).
CGStorageOP* GStorageOP_Get(int nType);
// sub_4A8200 (player in edi, object in esi): the same object, or a player and its COS.
BOOL GObjChar_IsSelfOrOwnCOS(CGObjChar* pPC, CGObjChar* pObj);
// sub_4A8D90 (__cdecl): TypeID1 .. 4 of wFilter (0: any) match wTypeID.
BOOL TypeID_MatchFilter(DWORD dwTypeID, DWORD dwFilter);
// sub_4A8E10 (ID in eax; character, out, filter pushed): the object of the ID for a command of
// the character; 1 when it is in range, 0 no object (or a player of another party), 3 the type
// filter or the region, 4 too far.
WORD GObjChar_FindTarget(DWORD dwTargetID, CGObjChar* pChar, CGObjChar** ppTarget,
                         DWORD dwTypeFilter);
// sub_4A9050 (ID in eax, character in ecx; result, range, out pushed): the item on the ground a
// character (or a pet for its owner) may pick up; the callers read *pwResult (1: yes).
BOOL GObjChar_CanPickItem(DWORD dwItemID, CGObjChar* pChar, WORD* pwResult, float fRange,
                          CGObj** ppItem);
// sub_4AB370 (character in edx, argument in ecx, slot in eax): sub_4B90D0 of the first storage.
void* GObjChar_FindStorage1Item(CGObjChar* pChar, void* pArg, int nSlot);
// sub_4AB100 (flag in eax, __stdcall character and object; sub_5829D0, sub_5830B0): adds or
// removes an object that changes the character (its +0x304: mask, level).
void GObjChar_SetModifier(BOOL bAdd, CGObjChar* pChar, void* pObj);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjChar.cpp calls. Raw offsets are fields of the derived
// classes (CGObjPC, CGObjCOS, CGObjNPC) until those are declared.

class CGameReferenceData;
class CFlagWorldManager;
class CBattleArenaManager;
class CSiegeFortressMgr;
class CDBTable;
class CDBRecord;

// CGObjCOS +0x1CD8 (also read through a player in sub_4A8200): the owner of a COS.
inline CGObjChar* GObjCOS_GetOwner(CGObjChar* pCOS)
{
    return *(CGObjChar**)((BYTE*)pCOS + 0x1CD8);
}
// CGObjPC::vf424 / vf425 (0x4ED120 / 0x4ED160), the share slots of a player: 425 fills the
// share of the party for the event ID (TRUE: shared), 424 gets the next member index of kind 0.
void GObjPC_Slot424(CGObjChar* pPC, DWORD dwEventID, BYTE byNext, DWORD dwShare02);
BOOL GObjPC_Slot425(CGObjChar* pPC, GOBJ_PARTY_SHARE* pShare, DWORD dwEventID);
// sub_4EA200 (player in esi; GS35): BYTE +0x10 of the party (+0x1CB8, asserted); bit 1 lets the
// members pick up the items of each other.
BYTE GObjPC_GetPartyFlags(CGObjChar* pPC);
// GS59: sub_580110 / sub_580120 (manager in eax) jump to slot 1 / slot 4 of the object +0x3C of
// the quest manager with the arguments of the caller: the event IDs of the object / the IDs
// of kind 53.
namespace Quest { class CQuestManager; }
BOOL QuestManager_GetObjEventIDs(Quest::CQuestManager* pMgr, CGObjChar* pObj,
                                 std::vector<DWORD>* pvecID);
BOOL QuestManager_GetKind53EventIDs(Quest::CQuestManager* pMgr, std::vector<DWORD>* pvecID);
// GS56 / GS59: the event IDs every kill / pick is shared for (0xCE25FC; RegisterQuest,
// sub_57FFE0, adds to it).
extern std::vector<DWORD> g_vecGlobalEventID;
// CGObjPC +0x1D18: the ridden object (slot 336 set).
inline CGObjChar* GObjPC_GetRide(CGObjChar* pPC)
{
    return *(CGObjChar**)((BYTE*)pPC + 0x1D18);
}
// CGObjPC +0x21A4 / +0x21A8 / +0x21AC: the fixed walk and run speeds.
inline BYTE GObjPC_HasFixedSpeed(CGObjChar* pPC)
{
    return *((BYTE*)pPC + 0x21A4);
}
inline float GObjPC_GetFixedWalkSpeed(CGObjChar* pPC)
{
    return *(float*)((BYTE*)pPC + 0x21A8);
}
inline float GObjPC_GetFixedRunSpeed(CGObjChar* pPC)
{
    return *(float*)((BYTE*)pPC + 0x21AC);
}
// CGObjPC +0x1CA0: set when a talk starts (slot 227).
inline void GObjPC_SetTalking(CGObjChar* pPC)
{
    *(DWORD*)((BYTE*)pPC + 0x1CA0) = 1;
}
// GS34 .. GS36 (CGObjPC): j_STL_tree_Xiter_56 on +0x1CE8 (the exchange of the player, NULL
// without one) and its slot 219 (+0x36C); sub_4DF050 (player in ecx, 4 pushed).
void* GObjPC_GetExchange(CGObjChar* pPC);
void GObjPCExchange_Cancel(void* pExchange);
void GObjPC_Sub4DF050(CGObjChar* pPC, int nReason);
// sub_4F0420 (count in eax, player in ecx, the items pushed): the talk menu to the player.
struct GOBJ_TALK_MENU_ITEM
{
    DWORD   adw[3];
};
void GObjPC_ShowTalkMenu(DWORD dwCount, CGObjChar* pPC, GOBJ_TALK_MENU_ITEM* pItems);
// CGObjNPC (GS37 ..): +0x1D24 the talk menu items, sub_4C93D0 (__stdcall NPC, player),
// sub_4C95C0 (NPC in eax, out pushed), slot 400 (+0x640).
inline std::vector<GOBJ_TALK_MENU_ITEM>& GObjNPC_GetTalkMenu(CGObjChar* pNPC)
{
    return *(std::vector<GOBJ_TALK_MENU_ITEM>*)((BYTE*)pNPC + 0x1D24);
}
void GObjNPC_PrepareTalk(CGObjChar* pNPC, CGObjChar* pPC);
BOOL GObjNPC_Sub4C95C0(CGObjChar* pNPC, WORD* pwOut);
void GObjNPC_Slot400(CGObjChar* pNPC, CGObjChar* pPC);
// CGObjMob (GS3x): sub_4C2700 (__thiscall) / sub_4C2730 (in eax).
BOOL GObjMob_Sub4C2700(CGObjChar* pMob);
void GObjMob_Sub4C2730(CGObjChar* pMob);
// GS90 / GS96: sub_645790 (NPC in ecx, player in edx, manager pushed), sub_669DD0 (player in
// eax, NPC in edi, manager pushed).
BYTE FlagWorldManager_Sub645790(CGObjChar* pNPC, CGObjChar* pPC, CFlagWorldManager* pMgr);
WORD BattleArenaManager_Sub669DD0(CGObjChar* pPC, CGObjChar* pNPC, CBattleArenaManager* pMgr);
// GS85: sub_62ED60 (manager in eax, ID pushed) / sub_62EDF0 (manager in eax, ID in ebx).
int SiegeFortressMgr_Sub62ED60(CSiegeFortressMgr* pMgr, DWORD dwID);
int SiegeFortressMgr_Sub62EDF0(CSiegeFortressMgr* pMgr, DWORD dwID);
// GS76 / GS77: the slots of the world context controller (GameWorldContextEX +0x64).
int WorldContextController_Slot3(void* pController, CGObjChar* pChar, int nArg);
int WorldContextController_Slot5(void* pController, CGObjChar* pChar, int nArg1, int nArg2,
                                 int nArg3);
void WorldContextController_Slot9(void* pController, CGObjChar* pChar);
int WorldContextController_Slot10(void* pController, CGObjChar* pChar, int nArg1, int nArg2,
                                  int nArg3, int nArg4, int nArg5);
// GS95: the binding option operators (sub_66B110 / sub_66BED0 / sub_66E150, slot 2 releases).
void* BindingOptionOP_New1();
void* BindingOptionOP_New2();
void* BindingOptionOP_New3();
void BindingOptionOP_Release(void* pOP);
// GS121: the hwan levels of the reference data (vector +0x8CC) and sub_4AC7D0 (GS26; data in
// edx, level pushed): the bonuses of a level.
inline BYTE GameReferenceData_GetHwanLevelCount(CGameReferenceData* pRef)
{
    const std::vector<void*>& vec = *(const std::vector<void*>*)((BYTE*)pRef + 0x8CC);
    return (BYTE)vec.size();
}
struct GOBJ_HWAN_BONUS
{
    DWORD   dwKind;         // +0 'DABR' / 'UDPS' (HWAN_BONUS_*)
    BYTE    byValue;        // +4
    BYTE    pad5[3];
};
const std::vector<GOBJ_HWAN_BONUS>* GameReferenceData_GetHwanBonus(CGameReferenceData* pRef,
                                                                   BYTE byLevel);
// GS6 / DB: sub_42FC40 (the CreaterName column of the item record +0x34), sub_845D00 (list in
// eax, table in ecx, record pushed: the binding options of a new item), sub_972210 (table in
// ecx, record pushed: the record back to its table).
void GItemRecord_SetCreaterName(CGItem* pItem, std::string strName);
BOOL BindingOptionList_Apply(void* pList, CDBTable* pTable, CDBRecord* pRecord);
void DBTable_ReleaseRecord(CDBTable* pTable, CDBRecord* pRecord);
// GS27: the static storage operators (0xC66A98 .. 0xC66AE8).
class CGPCInventoryOP;
class CGNPCInventoryOP;
class CGCOSInventoryOP;
class CGAvatarInventoryOP;
class CGChestOP;
class CGGuildChestOP;
class CGMagicCubeStorageOP;
extern CGStorageOP          g_StorageOP;                // 0xC66A98
extern CGPCInventoryOP      g_PCInventoryOP;            // 0xC66AA0
extern CGNPCInventoryOP     g_NPCInventoryOP;           // 0xC66AAC
extern CGCOSInventoryOP     g_COSInventoryOP;           // 0xC66AB8
extern CGAvatarInventoryOP  g_AvatarInventoryOP;        // 0xC66AC4
extern CGChestOP            g_ChestOP;                  // 0xC66AD0
extern CGGuildChestOP       g_GuildChestOP;             // 0xC66ADC
extern CGMagicCubeStorageOP g_MagicCubeStorageOP;       // 0xC66AE8
