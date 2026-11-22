#pragma once

#include <windows.h>
#include <string>
#include <vector>

class CGObjPC;

// Up to 16 64-bit values of a storage update (0x88 bytes).
struct STORAGE_UPDATE_LIST
{
    // The constructor resets it (sub_42FAB0 inlined).
    STORAGE_UPDATE_LIST()
    {
        Reset();
    }
    // sub_42FAB0 (list in eax): the values, then the count, 0.
    void Reset();

    int         nCount;         // +00
    __int64     anValue[16];    // +08
};

C_ASSERT(FIELD_OFFSET(STORAGE_UPDATE_LIST, anValue) == 0x08);
C_ASSERT(sizeof(STORAGE_UPDATE_LIST) == 0x88);

// The description of an inventory / storage operation (0x138 bytes) that the AQ storage jobs
// (AQ_StorageUpdater, AQ_SlotUpdater, AQ_ItemXChanger, ...) and CGObjPC keep and copy
// (0x42CBF0 is the operator=, 0x42DAB0 the copy constructor; both member-wise). Operation
// 0x22 is the buy back (CBuyBackList::BuyBack), 0xFF a failed one. The fields the code of the
// later parts gives no meaning yet have neutral names.
struct STORAGE_UPDATE
{
    typedef std::vector<STORAGE_UPDATE> SubVector;

    // sub_42F9F0: the members, then Reset.
    STORAGE_UPDATE();
    // sub_42F910: the sub-operations are cleared before the members go.
    ~STORAGE_UPDATE();

    // sub_42FAE0: every field but +60, the two vectors +64 / +74 and the string +11C.
    void Reset();

    BYTE                m_byOperation;  // +00 0xFF after Reset
    BYTE                m_byMoveType;   // +01 6 after Reset
    BYTE                m_by02;         // +02
    BYTE                m_bySrcSlot;    // +03
    BYTE                m_bySlot;       // +04
    WORD                m_wCount;       // +06
    BYTE                m_by08;         // +08
    DWORD               m_dw0C;         // +0C
    BYTE                m_byIndex;      // +10
    WORD                m_w12;          // +12
    BYTE                m_by14;         // +14
    SubVector           m_vecSub;       // +18
    CGObjPC*            m_pPC;          // +28
    CGObjPC*            m_pPC2;         // +2C
    DWORD               m_dw30;         // +30
    DWORD               m_dwOwnerID;    // +34
    DWORD               m_adwParam[6];  // +38
    __int64             m_nValue;       // +50
    __int64             m_nItemSerial;  // +58
    DWORD               m_dwPackageOrder; // +60
    std::vector<BYTE>   m_vec64;        // +64
    std::vector<DWORD>  m_vec74;        // +74
    STORAGE_UPDATE_LIST m_List;         // +88
    DWORD               m_dwGuildID;    // +110
    DWORD               m_dw114;        // +114
    DWORD               m_dw118;        // +118
    std::string         m_str11C;       // +11C
};

C_ASSERT(FIELD_OFFSET(STORAGE_UPDATE, m_vecSub) == 0x18);
C_ASSERT(FIELD_OFFSET(STORAGE_UPDATE, m_pPC) == 0x28);
C_ASSERT(FIELD_OFFSET(STORAGE_UPDATE, m_nValue) == 0x50);
C_ASSERT(FIELD_OFFSET(STORAGE_UPDATE, m_vec64) == 0x64);
C_ASSERT(FIELD_OFFSET(STORAGE_UPDATE, m_vec74) == 0x74);
C_ASSERT(FIELD_OFFSET(STORAGE_UPDATE, m_List) == 0x88);
C_ASSERT(FIELD_OFFSET(STORAGE_UPDATE, m_dwGuildID) == 0x110);
C_ASSERT(FIELD_OFFSET(STORAGE_UPDATE, m_str11C) == 0x11C);
C_ASSERT(sizeof(STORAGE_UPDATE) == 0x138);
