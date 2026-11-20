#pragma once

#include <windows.h>
#include <list>
#include <vector>

#include "BSLib/BSDebug.h"

// The character data a game object is created from (RTTI CharData, vftable 0xAE0830; PCData
// derives from it). The element types of the containers are 4-byte values; what they hold is
// fixed by the parts that fill them (PCData, the loaders), the names here are neutral.
class CharData
{
public:
    typedef std::vector<DWORD>  ValueVector;
    typedef std::list<DWORD>    ValueList;

    // sub_426690
    CharData();
    // CharData::dtor (0x426570): Release, then the members.
    virtual ~CharData();                                                    // 0
    // CharData::vf01 (0x426440): empties every container and the three counters.
    virtual void Clear();                                                   // 1
    // CharData::vf02 (0x430EB0, provided by GS7): releases the objects the data holds.
    virtual void Release();                                                 // 2
    // CharData::vf03 (0x424810): TRUE when +04, the vector +08 and the lists +18 / +54 are
    // empty.
    virtual BOOL IsEmpty();                                                 // 3

public:
    DWORD           m_dw04;         // +04
    ValueVector     m_vec08;        // +08
    ValueList       m_list18;       // +18
    ValueVector     m_vec24;        // +24
    ValueList       m_list34;       // +34
    ValueList       m_list40;       // +40
    DWORD           m_dw4C;         // +4C
    DWORD           m_dw50;         // +50
    ValueList       m_list54;       // +54
    ValueList       m_list60;       // +60
};

C_ASSERT(FIELD_OFFSET(CharData, m_dw04) == 0x04);
C_ASSERT(FIELD_OFFSET(CharData, m_vec08) == 0x08);
C_ASSERT(FIELD_OFFSET(CharData, m_list18) == 0x18);
C_ASSERT(FIELD_OFFSET(CharData, m_vec24) == 0x24);
C_ASSERT(FIELD_OFFSET(CharData, m_list34) == 0x34);
C_ASSERT(FIELD_OFFSET(CharData, m_list40) == 0x40);
C_ASSERT(FIELD_OFFSET(CharData, m_dw4C) == 0x4C);
C_ASSERT(FIELD_OFFSET(CharData, m_list54) == 0x54);
C_ASSERT(FIELD_OFFSET(CharData, m_list60) == 0x60);
C_ASSERT(sizeof(CharData) == 0x6C);
