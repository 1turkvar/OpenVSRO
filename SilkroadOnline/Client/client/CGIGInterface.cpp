#include "CGIGInterface.h"

// CGIGInterface class-metadata globals, filled by the static-init runtime-class registration (owner of
// that registration is a separate batch). Declared extern so this class asserts no false ownership.
extern BYTE  g_cgigMetaRecord_EED82C;   // 0x00EED82C  CGIGInterface class-metadata record (slot 0)
extern DWORD g_cgigMetaValue_EED838;    // 0x00EED838  CGIGInterface class-metadata value  (slot 1)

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
    return &g_cgigMetaRecord_EED82C;
}

// slot 1: 0x8498C0 — return the CGIGInterface class-metadata value dword.
int CGIGInterface::GetClassMetadataValue()
{
    return (int)g_cgigMetaValue_EED838;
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
char CGIGInterface::DispatchInputTree(void* pMessage)
{
    (void)pMessage;
    return 0;
}
