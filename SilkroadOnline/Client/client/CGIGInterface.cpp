#include "CGIGInterface.h"
#include "SGWndRuntimeClass.h"

// The CGIGInterface runtime-class record (registered at 0xD745A0 with the factories 0x8498D0 / 0x849680,
// which are not ported yet, so the record is not defined here yet).
extern SGWndRuntimeClass g_CGIGInterfaceRuntimeClass;   // 0x00EED82C

// 0x8496A0 — construct through CGWnd, then clear the game-DLL handle.
CGIGInterface::CGIGInterface()
    : CGWnd()
{
    m_hGameDll = 0;
}

// slot 2: 0x8496D0 — release and free the game DLL, then chain ~CGWnd (automatic base destruction).
CGIGInterface::~CGIGInterface()
{
    if (m_hGameDll)
    {
        typedef void (*ReleaseObjectFn)(void);
        // quirk: the GetProcAddress result is used without a null check, and m_hGameDll is not zeroed
        // after FreeLibrary (both preserved from the original).
        ReleaseObjectFn pReleaseObject =
            reinterpret_cast<ReleaseObjectFn>(GetProcAddress(m_hGameDll, "?ReleaseObject@@YAJXZ"));
        pReleaseObject();
        FreeLibrary(m_hGameDll);
    }
}

// slot 0: 0x8496C0 — return the address of the CGIGInterface class-metadata record.
void* CGIGInterface::GetClassMetadataAddress()
{
    return &g_CGIGInterfaceRuntimeClass;
}

// slot 1: 0x8498C0 — return the CGIGInterface class-metadata value dword.
int CGIGInterface::GetClassMetadataValue()
{
    return (int)g_CGIGInterfaceRuntimeClass.pParent;
}

// slot 12: 0x849750 — empty override.
void CGIGInterface::UpdateChildrenAndOrder()
{
}

// slot 13: 0x849760 — empty override (original nullsub leaves EAX untouched; return value unused).
int CGIGInterface::DispatchEnabledPhases()
{
    return 0;
}

// slot 17: 0x849770 — reject the input message.
char CGIGInterface::DispatchInputTree(MSG* pMsg)
{
    (void)pMsg;
    return 0;
}
