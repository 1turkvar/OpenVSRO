#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "BSLib/BSDebug.h"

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
    // the item and its description, the second 64-bit value (+70).
    void LogItem(CGObjChar* pChar, CGObjChar* pOther, BYTE byOperation, BYTE byFrom, BYTE byTo,
                 DWORD dw64, __int64 n68, CGItem* pItem, const char* pszDesc, __int64 n70);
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

    // The detail builders. Pending (GS15b, not defined yet): FillCharLog and FillItemLog.
    // sub_467100 (record in ecx, description in edx, player pushed; 0x13cb bytes): the detail
    // text (+34) and the position (+18) of the operation.
    static void FillCharLog(_LogChar* pLog, const char* pszDesc, CGObjPC* pPC);
    // DB_Insert_Skill (0x469100, item in ecx, description in edx; record, character, object,
    // other character, value pushed; 0x1dce bytes): the item part of the record; FALSE when
    // nothing is to be logged.
    static BOOL FillItemLog(CGItem* pItem, const char* pszDesc, _LogItem* pLog, CGObjChar* pChar,
                            CGObj* pObj, CGObjChar* pOther, DWORD dwValue);
    // sub_46B070 (record in ecx, goods in edx, player pushed): the goods text of the record.
    static BOOL FillOpenMarketLog(_LogItem* pLog, openmarket_goods* pGoods, CGObjPC* pPC);
    // The common end of sub_46B070: the text into +44 unless the record has one. TRUE.
    static BOOL FinishOpenMarketLog(_LogItem* pLog, const char* pszText);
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
