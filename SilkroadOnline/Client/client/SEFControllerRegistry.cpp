#include "SEFControllerRegistry.h"

// 0x01119E28
SEFControllerRegistry g_EFControllerRegistry;

// 0x01119EAC (set by the EasyFx start-up 0xCA0500)
BOOL g_bEFControllerMode = FALSE;
