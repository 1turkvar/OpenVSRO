#include "CGEffSoundBody.h"
#include "SGWndRuntimeClass.h"

// The CGEffSoundBody runtime-class record (registered at 0xD77FC0 with the factories 0xA76A70 /
// 0xA63520, which are not ported yet, so the record is not defined here yet).
extern SGWndRuntimeClass g_CGEffSoundBodyRuntimeClass;   // 0x0110AB04
// Globals the self-contained members read. Real types/owners unresolved (G14); declared extern so this
// class asserts no false ownership. Resolved when their owning batches land.
extern DWORD g_musicFacade;               // 0x011114A8  (music backend presence flag)
extern BYTE  g_soundManager;              // 0x011123CC  (sound-manager facade receiver)

// Deferred foreign callees (bodies live in other, unported batches). VC8 forbids __thiscall on a free
// function, so each __thiscall callee is a function pointer of its exact type (first param = ECX).
extern void* (__thiscall* SetGlobalValue1113120)(void* pSoundManager, int variant);   // 0xBBDB30 free - push level to the global at 0x1113120, return the facade variant
extern void* (__thiscall* ForEachTreeNodeValue)(void* pCache, void* pCallback, int variant); // 0xA6E6C0 lib:stl - walk the resource-cache tree, re-bind each value by variant
extern void  (__thiscall* StringTidy)(void* pMusicPath);                              // 0x401E60 lib:stl - std::string _Tidy on the cached music path
extern void  __cdecl RequestStateUnlessStopping(int code);                            // 0xBB6970 - DirectSound/Vorbis streaming host (unported class) backend notify
extern void  __cdecl InvokeVirtualSlot7(int, int);                                    // 0xA63580 free - per-entry variant callback

// slot 0  0xA76870: return the address of the class metadata record. No object access.
void* CGEffSoundBody::GetClassMetadataAddress()
{
    return &g_CGEffSoundBodyRuntimeClass;
}

// slot 1  0xA76890: return the class metadata value dword. No object access.
int CGEffSoundBody::GetClassMetadataValue()
{
    return (int)g_CGEffSoundBodyRuntimeClass.pParent;
}

// slot 16  0xA73290: set the master/effect volume. If the new value is a real level (not the -10000
// mute sentinel) it is pushed to the sound manager first; then, only when it differs from the stored
// value, the cache is re-bound per environment variant.
// BUG(CL-0981): when volume == -10000 AND it already equals m_masterVolume, the function returns an
// uninitialized pointer (the `pLookup` path never ran). Preserved exactly.
void* CGEffSoundBody::SetMasterVolume(int volume)
{
    void* pLookup;   // intentionally uninitialized: original returns it on the no-change path
    if (volume != -10000)
        pLookup = SetGlobalValue1113120(&g_soundManager, volume);
    if (m_masterVolume != volume)
    {
        m_masterVolume = volume;
        return ForEachTreeNodeValue(&m_resourceCache, (void*)&InvokeVirtualSlot7, volume);
    }
    return pLookup;
}

// slot 19  0xA768A0: stop the current music. Clears the handle, stops the cached path, and notifies the
// backend when present.
// BUG(CL-0981): when m_musicHandle is already 0 the function returns an uninitialized value. Preserved.
int CGEffSoundBody::StopMusic()
{
    int result;   // intentionally uninitialized: original returns it when nothing was playing
    if (m_musicHandle)
    {
        m_musicHandle = 0;
        StringTidy(&m_musicPath);
        if (g_musicFacade)
        {
            RequestStateUnlessStopping(4);
            return 1;
        }
        return 0;
    }
    return result;
}

// slot 20  0xA76880: return the current music priority (override priority).
int CGEffSoundBody::GetMusicPriority()
{
    return m_musicPriority;
}

// slot 24  0xA63640: return the address of priority-queue entry `index` (16-byte stride at +0x110).
void* CGEffSoundBody::GetPriorityQueue(int index)
{
    return m_stringVectors + 16 * index;
}

// slot 27  0xA63650: store the requested environment variant verbatim (no range validation) and return it.
int CGEffSoundBody::SetEnvironmentVariant(int variant)
{
    m_requestedVariant = variant;
    return variant;
}
