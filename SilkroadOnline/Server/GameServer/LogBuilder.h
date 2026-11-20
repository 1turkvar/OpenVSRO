#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "GameServer/GObj.h"

class CGObj;
class CGObjChar;
class CGObjPC;
class CGItem;
class _LogChar;
class _LogItem;
class _LogSiegeFortress;
class _LogServerEvent;
class openmarket_goods;
struct STORAGE_UPDATE;

// CLogBuilder (vftable 0xAE630C, the object 0xCC4CAC, pointer 0xD6A94C): fills the _LogChar /
// _LogItem records of the game events (the detail text and the position of the character) and
// hands each to an AQ_LogWriter on an overlap task (char logs task 2, item logs task 3).
// The object has no data; the original passes no "this" to most of its functions.
class CLogBuilder
{
public:
    // sub_466D90 (dynamic initializer): asserts that there is no builder yet.
    CLogBuilder();
    // sub_466E20 (deleting vf00 0x466e00): the pointer is cleared.
    virtual ~CLogBuilder();                                                 // 0

    // sub_466F90 (description in edi, player in esi; operation, two values pushed): an
    // _LogChar of a player (nothing without one).
    void LogChar(const char* pszDesc, CGObjPC* pPC, BYTE byOperation, DWORD dw10, DWORD dw14);
    // sub_467050 (description in edi, CharID in esi): the same for a CharID without a player
    // (nothing for CharID 0).
    void LogCharByID(const char* pszDesc, DWORD dwCharID, BYTE byOperation, DWORD dw10,
                     DWORD dw14);
    // sub_468A80 (character in ecx, other character in edx, the rest pushed): an _LogItem of a
    // player (nothing for others): the operation, the from / to slots, +64, the 64-bit value,
    // the item, a second object or value (its meaning depends on the operation, see
    // FillItemLog), the second 64-bit value (+70).
    void LogItem(CGObjChar* pChar, CGObjChar* pOther, BYTE byOperation, BYTE byFrom, BYTE byTo,
                 DWORD dw64, __int64 n68, CGItem* pItem, const void* pParam, __int64 n70);
    // sub_468BB0 (update in ecx): the _LogItem of an inventory / storage update (nothing
    // without both players +28 / +2C).
    void LogStorageUpdate(STORAGE_UPDATE* pUpdate);
    // sub_468D60 (operation in cl, player in edx, goods pushed): the _LogItem of open market
    // goods (0xA3 .. 0xA8; nothing for others than players).
    void LogOpenMarketGoods(BYTE byOperation, CGObjPC* pPC, openmarket_goods* pGoods);

    // sub_46B860 (fortress ID in edi, description in esi; operation, three values pushed): an
    // _LogSiegeFortress (nothing for fortress ID 0); overlap task 4.
    void LogSiegeFortress(DWORD dwFortressID, const char* pszDesc, BYTE byOperation, DWORD dw10,
                          DWORD dw14, DWORD dw18);
    // sub_46B980 (event ID in edi, description in esi; ProcessingNotifyMsg_CompletionAndReward):
    // an _LogServerEvent with the value 4 (nothing for event ID 0); overlap task 5.
    void LogServerEvent(DWORD dwEventID, const char* pszDesc);
    // sub_46BA90 (__stdcall, the strings by value; CGameSJ_* slots 5 / 7): an _LogSchedule;
    // overlap task 6. The job is taken from the pool before the record is built.
    void LogSchedule(std::string str08, DWORD dw24, std::string str28, DWORD dw44,
                     std::string str48);

    // sub_466E70 (character in ecx, string in esi): the trijob of slot 71.
    static void GetJobName(CGObjChar* pChar, std::string* pstrName);
    // sub_466EC0 (state in al, string in ecx): the murder state.
    static void GetMurderStateName(BYTE byState, std::string* pstrName);
    // sub_466F10 (player in edi, string in esi): the free battle team (+0x21EC).
    static void GetFreeBattleTeamName(CGObjPC* pPC, std::string* pstrName);
    // sub_468630 (string in ebx, object pushed): "region name(region ID) (x, z)" of the
    // object; nothing without its region (+0x128).
    static void FormatPosition(std::string* pstrPos, CGObj* pObj);
    // sub_468770 (operation out in eax, +1C out in ecx, kind in bl, operation pushed): the log
    // operation and the value of _LogItem +1C of a storage operation (both 0xFF when it has
    // none).
    static void GetStorageLogOperation(BYTE* pbyLogOp, BYTE* pby1C, BYTE byKind,
                                       BYTE byOperation);

private:
    // sub_468710 / sub_468A20 (__stdcall): a copy of the record goes to an AQ_LogWriter on
    // overlap task 2 / 3; the job goes back to its pool when the record has no ID or there is
    // no task.
    static bool PostCharLog(_LogChar* pLog);
    static bool PostItemLog(_LogItem* pLog);
    // sub_46B920 / sub_46BA30 (__stdcall): the same for the fortress (task 4) and server event
    // (task 5) records.
    static bool PostSiegeFortressLog(_LogSiegeFortress* pLog);
    static bool PostServerEventLog(_LogServerEvent* pLog);

    // The detail builders.
    // sub_467100 (record in ecx, description in edx, player pushed; 0x13cb bytes): the detail
    // text (+34) and the position (+18) of the operation (operations 9 .. 243).
    static void FillCharLog(_LogChar* pLog, const char* pszDesc, CGObjPC* pPC);
    // DB_Insert_Skill (0x469100, item in ecx, parameter in edx; record, character, object,
    // other character, value pushed; 0x1dce bytes): the item part of the record (operations
    // 10 .. 170); FALSE when nothing is to be logged. The parameter is an item, a value or a
    // record depending on the operation; the storage of the record (+1C) gives the items of
    // the from / to slots (+1E / +1F).
    static BOOL FillItemLog(CGItem* pItem, const void* pParam, _LogItem* pLog, CGObjChar* pChar,
                            CGObj* pObj, CGObjChar* pOther, DWORD dwValue);
    // sub_46B070 (record in ecx, goods in edx, player pushed): the goods text of the record.
    static BOOL FillOpenMarketLog(_LogItem* pLog, openmarket_goods* pGoods, CGObjPC* pPC);
    // The common end of sub_46B070: the text into +44 unless the record has one. TRUE.
    static BOOL FinishOpenMarketLog(_LogItem* pLog, const char* pszText);
    // sub_468F00 (item in eax, from slot item in ecx, to slot item in edi, parameter in ebx,
    // record pushed): the serial (+10 / +14) of the item the operation logs; both 0 for
    // operations without one.
    static void FillItemSerial(_LogItem* pLog, CGItem* pItem, CGItem* pFrom, CGItem* pTo,
                               CGItem* pParam);
    // sub_46B5C0 (from slot item in ecx, item in edx; text, operation, to slot item pushed): the
    // rent info of the logged item ("@...@") appended to the text; FALSE when it does not fit.
    static BOOL AppendRentInfo(CGItem* pFrom, CGItem* pItem, std::string* pstrText,
                               BYTE byOperation, CGItem* pTo);
};

C_ASSERT(sizeof(CLogBuilder) == 4);

extern CLogBuilder* g_pLogBuilder;

// 0x41CE40
inline CLogBuilder* GetSingleton_CLogBuilder()
{
    if (!g_pLogBuilder)
        BSAssertFail();
    return g_pLogBuilder;
}

// ---------------------------------------------------------------------------------------------
// Provided by GS19 / GS20 (CGObj): the position fields read by FormatPosition.

// +0x128: the region of the object; its +0x10 holds the region data with the name at +0x30.
inline void* GObj_GetRegion(CGObj* pObj)
{
    return *(void**)((BYTE*)pObj + 0x128);
}
inline const std::string& GObjRegion_GetName(void* pRegion)
{
    return *(const std::string*)(*(BYTE**)((BYTE*)pRegion + 0x10) + 0x30);
}
// +0x84 region ID, +0x88 / +0x8C / +0x90 position.
inline WORD GObj_GetRegionID(CGObj* pObj)
{
    return *(WORD*)((BYTE*)pObj + 0x84);
}
inline const float* GObj_GetPos(CGObj* pObj)
{
    return (const float*)((BYTE*)pObj + 0x88);
}

// Provided by GS36 (CGObjPC): sub_4F2B10 (player in eax), the days added to open market goods
// paid with cash (0xA3 / 0xA4 / 0xA8 logs).
int GObjPC_4F2B10(CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// The calls of FillCharLog / FillItemLog into the game objects. Provided by GS34 / GS36 (CGObj,
// CGObjChar, CGObjPC, CGObjCOS); the owners turn them into the class's virtuals.

class CGameReferenceData;
struct RefSiegeFortress;

// GObj_IsChar (slot 6): GameWorldExtern.h.
// slot 15 (+0x3C): 1 for an object whose owner (+0x1CD8) is logged ("[His(%s) guild:[%s]").
inline int GObj_IsMercenary(CGObj* pObj)
{
    return GObj_Cast(pObj)->IsMercenary();
}
// slot 1 (+0x04), RefObjID
inline DWORD GObj_GetRefObjID(CGObj* pObj)
{
    return GObj_Cast(pObj)->GetRefObjID();
}
// slot 59 (+0xEC)
inline const char* GObj_GetName(CGObj* pObj)
{
    return GObj_Cast(pObj)->GetCharName();
}
// slot 94 (+0x178): the guild name into the string (left as it is without a guild).
inline void GObjChar_GetGuildName(CGObjChar* pChar, std::string* pstrName)
{
    GObj_Cast(pChar)->GetGuildName(pstrName);
}
// The owner of a pet / mercenary (+0x1CD8).
inline CGObjChar* GObjCOS_GetOwner(CGObj* pObj)
{
    return *(CGObjChar**)((BYTE*)pObj + 0x1CD8);
}
// The murder state of a character: the state block (+0x30), BYTE +0x0C.
inline BYTE GObjChar_GetMurderState(CGObjChar* pChar)
{
    return *(*(BYTE**)((BYTE*)pChar + 0x30) + 0x0C);
}
// Provided by GS32: sub_4D4B80 (pet in eax), the HGP of the pet record (+0x34, WORD +0x68).
WORD GObjCOS_GetHGP(CGObj* pObj);

// sub_46C3E0 (reference data in ecx, fortress ID in edi; FillCharLog, sub_62A520): the
// fortress of the ID in the fortress vector (+0x9FC), NULL when there is none.
RefSiegeFortress* GameReferenceData_FindSiegeFortress(CGameReferenceData* pRef,
                                                      int nFortressID);

// sub_466D70 (storage in eax; FillItemLog, sub_4E73D0): +0x14 is set and +0x18 is not -1.
class CGStorage;
BOOL GStorage_IsValid(CGStorage* pStorage);

// ---------------------------------------------------------------------------------------------
// Provided by GS21 / GS34 / GS36 / GS80 (CGItem, CGObjPC): the calls of FillItemLog. The
// operations 100 .. 127 and 169 / 170 pass other objects as the item / parameter; their slots
// are declared as item slots here.

// Item slots 27 .. 30 (+0x6C .. +0x78) and 37 (+0x94, 64-bit).
inline DWORD GItem_IsBolt(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsBolt();
}
inline DWORD GItem_IsHPPotion(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsHPPotion();
}
inline DWORD GItem_IsMPPotion(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsMPPotion();
}
inline DWORD GItem_IsElixir(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsElixir();
}
// slot 37 (+0x94, IsTeleportGate): a BOOL, although FillItemSerial stores edx:eax (GS-382).
inline BOOL GItem_IsTeleportGate(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsTeleportGate();
}
// sub_4909F0 (item in ecx; kind, string pushed): the text of the item into the string (cleared
// first; kinds 8 and 12 here).
void GItem_GetText(CGItem* pItem, BYTE byKind, std::string* pstrText);
// sub_491BD0 (string in ecx, item pushed): appends the text of the item to the string.
void GItem_AppendText(std::string* pstrText, CGItem* pItem);
// sub_4925D0 (item in eax): +8 of the binding option 1 of the record, 0 without one.
DWORD GItem_GetBindingOption1(CGItem* pItem);
// Item fields: two 64-bit values (+0x160 / +0x168), a string (+0x170) and a WORD (+0x194).
inline __int64 GItem_ReadID64(CGItem* pItem)
{
    return *(const __int64*)((BYTE*)pItem + 0x160);
}
inline __int64 GItem_GetSerial64(CGItem* pItem)
{
    return *(const __int64*)((BYTE*)pItem + 0x168);
}
inline const std::string& GItem_GetDropper(CGItem* pItem)
{
    return *(const std::string*)((BYTE*)pItem + 0x170);
}
inline WORD GItem_GetMaxDurability(CGItem* pItem)
{
    return *(const WORD*)((BYTE*)pItem + 0x194);
}
// sub_60E060 (block in esi; GS80): the trijob level of the trijob block of a player (+0x1FB4;
// asserts its record +4, BYTE +0x1D of it).
BYTE TrijobBlock_GetLevel(void* pBlock);
// Player fields: two 64-bit values (+0x1CA8 / +0x2000) and three DWORDs (+0x2188 .. +0x2190).
inline __int64 GObjPC_ReadChestGold(CGObjChar* pChar)
{
    return *(const __int64*)((BYTE*)pChar + 0x1CA8);
}
inline __int64 GObjPC_ReadGuildChestGold(CGObjChar* pChar)
{
    return *(const __int64*)((BYTE*)pChar + 0x2000);
}
inline const DWORD* GObjPC_Field2188(CGObjChar* pChar)
{
    return (const DWORD*)((BYTE*)pChar + 0x2188);
}
// The tokens of a player (+0x22A4): by token kind (6 brass .. 10 medal), 12-byte entries with
// the count at +8.
struct GOBJPC_TOKEN
{
    DWORD   dw00;   // +0
    DWORD   dw04;   // +4
    int     nCount; // +8
};
typedef std::map<DWORD, std::vector<GOBJPC_TOKEN> > GObjPCTokenMap;
inline const GObjPCTokenMap& GObjPC_GetTokens(CGObjChar* pChar)
{
    return *(const GObjPCTokenMap*)((BYTE*)pChar + 0x22A4);
}
