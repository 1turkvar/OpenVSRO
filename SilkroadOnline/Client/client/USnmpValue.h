#pragma once

#include <windows.h>
#include "SSnmpObjectId.h"
#include "SSnmpOctetString.h"

// The value union at varbind+0x0C: an integer, an octet string or an object id (8 bytes).
union USnmpValue
{
    ULONG            number;    // integer-like types (INTEGER, COUNTER, GAUGE, TIMETICKS, ...)
    SSnmpOctetString string;    // OCTET STRING / IPADDRESS / OPAQUE
    SSnmpObjectId    object;    // OBJECT IDENTIFIER
};
