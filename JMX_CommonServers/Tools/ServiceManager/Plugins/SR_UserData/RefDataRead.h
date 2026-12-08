#pragma once

#include "CRefDataParser.h"

// The read-and-check step every Ref*::Parse repeats for each column: the column into the field
// and false out of Parse when the row has no more columns.
#define REFDATA_READ_LONG(field, type)                  \
    field = (type)parser.ReadLong(bFound);              \
    if (!bFound)                                        \
        return false

#define REFDATA_READ_FLOAT(field)                       \
    field = parser.ReadFloat(bFound);                   \
    if (!bFound)                                        \
        return false

#define REFDATA_READ_STRING(field)                      \
    field = parser.ReadString(bFound);                  \
    if (!bFound)                                        \
        return false

// A column that is read and dropped.
#define REFDATA_SKIP_LONG()                             \
    parser.ReadLong(bFound);                            \
    if (!bFound)                                        \
        return false

#define REFDATA_SKIP_STRING()                           \
    parser.ReadString(bFound);                          \
    if (!bFound)                                        \
        return false
