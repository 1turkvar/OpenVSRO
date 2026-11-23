#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

class CGObjPC;

// The quest / event IDs registered at a reference object (key: the reference object ID; the
// vectors are allocated by CQuestBase::RegisterAtRefObj). The global 0xD25CF4 (C63 fix: not
// 0xD26274, a map CGetHaveQuestID::vf03 reads; 0xD25CF4 is read by CGetHaveQuestID::vf02, chunk
// 71; its static constructor / destructor are not identified yet).
typedef std::map<DWORD, std::vector<DWORD>*> RefObjQuestIDMap;
extern RefObjQuestIDMap g_mapRefObjQuestIDs;
// The events registered at a monster reference object (CSummonScrollEvent::RegisterAtMob; read
// by CGetHaveQuestID::vf00, chunk 71, and CMissionBase::vf20, chunk 68). The global 0xD24E84
// (its static constructor / destructor are not identified yet).
extern RefObjQuestIDMap g_mapRefObjEventIDs;

// QuestBase.h: CQuestBase (vftable 0xB2A7FC, 20 slots, 0x30 bytes), the base of the quest and
// event objects of the quest scripts (CBasicQuest / CQuestAType, CNormalEvent / CEventAType and
// the CQEV_* objects). The quest manager keeps them by ID (QuestManager.h). Slots 2, 3, 4 and 17
// are pure. The class has no virtual destructor; CNormalEvent adds one at slot 20.
//
// The slots with an "already" body are the folded one-line functions of the binary (slot 0
// 0x9856E0, 1 0x559000, 13 / 14 / 16 0x9371F0, 15 0x66B100, 18 0x677A00, 19 0x5ECFD0) and the
// getters 0x871B80 .. 0x871BE0.

class CQuestBase
{
public:
    // sub_871AE0 (chunk 88; the name in edx, the object pushed): the code name, +0x20 / +0x24
    // zero, +0x28 1, the four BYTEs zero.
    explicit CQuestBase(const char* pszCodeName);
    // The destructor (sub_88B0C0, the string only) is the compiler's; not virtual.

    // CBasicQuest::vf79 (0x926B20; BasicQuest.cpp). The same code is a slot of several
    // classes (CNormalEvent 27 0x92E9A0, CQNO_WC_SOLDIER_SO_1 24 0x89A3F0, CSummonScrollEvent
    // 25 0x934B20, CQSP_ALL_POTION_1 / 2 / 3 21 0x88B490 / 0x88CF70 / 0x88EAF0); those slots
    // call this. m_dwID is added to the IDs of the reference object of the code name in
    // g_mapRefObjQuestIDs (a new vector for its first ID); TRUE. Without such an object
    // BSAssertFail, FALSE.
    int RegisterAtRefObj(const char* pszCodeName);

    // 0 (mov eax, 1 / ret 8).
    virtual int Slot00(DWORD dwArg1, DWORD dwArg2)
    {
        return 1;
    }
    // 1 (xor eax, eax / ret 8): TRUE when the object takes the raise (item use: player, item).
    virtual int CheckRaise(DWORD dwArg1, DWORD dwArg2)
    {
        return 0;
    }
    // 2: the event raise: the first object of the event, the event ID, the kind and the player
    // (the quest manager pushes them; CNormalEvent::RaiseEvent dispatches on the event ID).
    virtual int RaiseEvent(DWORD dwArg1, DWORD dwEvent, DWORD dwKind, DWORD dwPlayer) = 0; // 2
    // 3: the object was accepted by the player.
    virtual int OnAccepted(CGObjPC* pPC) = 0;                               // 3
    // 4: the object is taken down (CNormalEvent::Uninitialize).
    virtual int Slot04() = 0;                                               // 4
    // 5 (0x871B80): the code name.
    virtual const char* GetName()
    {
        return m_strCodeName.c_str();
    }
    // 6 (0x871B90): +0x20.
    virtual DWORD GetID()
    {
        return m_dwID;
    }
    // 7 (Obj::GetField_0x9 0x871BA0): +0x24.
    virtual int IsAutoQuest()
    {
        return m_nAutoQuest;
    }
    // 8 (Obj::GetField_0xA 0x823DB0): +0x28.
    virtual int GetMinLevel()
    {
        return m_nMinLevel;
    }
    // 9 .. 12 (0x871BB0 .. 0x871BE0): the BYTEs +0x2C .. +0x2F.
    virtual BYTE IsEvent()
    {
        return m_byEvent;
    }
    virtual BYTE Slot10()
    {
        return m_by2D;
    }
    virtual BYTE Slot11()
    {
        return m_by2E;
    }
    // 12: 1 for an event every kill / pick is shared for (g_vecGlobalEventID).
    virtual BYTE IsGlobalEvent()
    {
        return m_byGlobalEvent;
    }
    // 13 / 14: the script data of the quest was reloaded (ID, code name).
    virtual void OnScriptReset13(DWORD dwID, const char* pszCodeName)
    {
    }
    virtual void OnScriptReset14(DWORD dwID, const char* pszCodeName)
    {
    }
    virtual void Slot15()
    {
    }
    // 16: a value for the slot of an object (CNormalEvent: the first NPC handler). The base
    // (0x9371F0, ret 8) does not set eax; 0 here.
    virtual int Slot16(DWORD dwValue, DWORD dwObj)
    {
        return 0;
    }
    // 17: the set-up of the object after its script ran (CNormalEvent::Initialize).
    virtual int Slot17() = 0;                                               // 17
    // 18 (mov eax, 1 / ret 4): the set-up from a script (CNormalEvent: chunk 74).
    virtual int Slot18(const char* pszArg)
    {
        return 1;
    }
    // 19 (mov eax, 1 / ret).
    virtual int Slot19()
    {
        return 1;
    }

    std::string m_strCodeName;      // +04
    DWORD       m_dwID;             // +20
    int         m_nAutoQuest;       // +24
    int         m_nMinLevel;        // +28 1
    BYTE        m_byEvent;          // +2C
    BYTE        m_by2D;             // +2D
    BYTE        m_by2E;             // +2E
    BYTE        m_byGlobalEvent;    // +2F
};

C_ASSERT(FIELD_OFFSET(CQuestBase, m_strCodeName) == 0x04);
C_ASSERT(FIELD_OFFSET(CQuestBase, m_dwID) == 0x20);
C_ASSERT(FIELD_OFFSET(CQuestBase, m_byGlobalEvent) == 0x2F);
C_ASSERT(sizeof(CQuestBase) == 0x30);
