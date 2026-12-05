#include "AsyncTextureList.h"

#include "CFTPRuntimeTexture.h"

// The request queue of the download thread (0x00EE7604: counter +4, list +C, event +14, critical section
// +18; unported).
struct SAsyncRequestQueue;
extern SAsyncRequestQueue g_asyncRequestQueue;      // 0x00EE7604
// 0x4FEBC0 (thiscall, index Enqueue; unported): append pTexture under the queue's critical section and wake
// the thread. Returns 1.
extern int (__thiscall* AsyncRequestQueue_Enqueue)(SAsyncRequestQueue* pQueue, CFTPRuntimeTexture* pTexture);

namespace
{
    // The timeout of a texture whose request ran out.
    const DWORD kRetryTimeoutMs = 60000;
}

// 0x00EE7634
LSet<CFTPRuntimeTexture*>::Type g_setAsyncTextures;

// 0x4FFB50
void UpdateAsyncObjects(DWORD dwElapsedMs)
{
    if (g_setAsyncTextures.empty() || !dwElapsedMs)
        return;

    LSet<CFTPRuntimeTexture*>::Type::iterator it = g_setAsyncTextures.begin();
    while (it != g_setAsyncTextures.end())
    {
        CFTPRuntimeTexture* pTexture = *it;
        if (pTexture->GetTexture())
        {
            g_setAsyncTextures.erase(it++);
        }
        else
        {
            if (pTexture->m_dwTimeoutMs <= dwElapsedMs)
            {
                pTexture->m_dwTimeoutMs = kRetryTimeoutMs;
                AsyncRequestQueue_Enqueue(&g_asyncRequestQueue, pTexture);
            }
            else
            {
                pTexture->m_dwTimeoutMs -= dwElapsedMs;
            }
            ++it;
        }
    }
}
