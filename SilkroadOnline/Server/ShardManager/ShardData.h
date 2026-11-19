#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "BSLib/BSDebug.h"

class CMsg;

// The character create request of the 0x7007 lobby (0x34 bytes, CUser + 4 while the name is
// checked).
struct sCharCreateData
{
    // sCharCreateData_ctor (0x41b4e0): the name and every value cleared.
    sCharCreateData()
    {
        dwRefObjID = 0;
        byScale = 0;
        adwItem[0] = 0;
        adwItem[1] = 0;
        adwItem[2] = 0;
        adwItem[3] = 0;
    }

    // sCharCreateData_Read (0x41a470): name, model, scale and the four start items.
    void Read(CMsg* pMsg);

    std::string strName;        // +00
    DWORD       dwRefObjID;     // +1C
    BYTE        byScale;        // +20
    DWORD       adwItem[4];     // +24 chest, legs, shoes, weapon
};

C_ASSERT(FIELD_OFFSET(sCharCreateData, dwRefObjID) == 0x1C);
C_ASSERT(FIELD_OFFSET(sCharCreateData, adwItem) == 0x24);
C_ASSERT(sizeof(sCharCreateData) == 0x34);
