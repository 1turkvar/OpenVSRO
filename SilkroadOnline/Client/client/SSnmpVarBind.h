#pragma once

#include <stddef.h>           // offsetof
#include "SSnmpObjectId.h"
#include "SSnmpValue.h"

struct SSnmpVarBind
{
    SSnmpObjectId name;      // +0x00
    SSnmpValue    value;     // +0x08
};

C_ASSERT(sizeof(SSnmpVarBind) == 0x18);
C_ASSERT(offsetof(SSnmpVarBind, value) == 0x08);
