#include "__SQuestContents.h"

// Wide-string assignment helper (0x0046EE40, __thiscall on the string): assigns a counted wide range
// to the receiver string; Clear uses it to reset the first string to empty with the shared empty-wide
// constant. The exact signature is (SQuestWString* self, const wchar_t* src, int count).
extern void(__thiscall* const g_pfnAssignWideStringRange)(SQuestWString*, const wchar_t*, int);
// Empty wide-string constant (0x00E17460): a single 0 code unit.
extern const wchar_t g_emptyWide_E17460;
// Sized pooled deallocation (CPoolAlloc::Deallocate 0x00402AE0) - frees the large strings' heap.
extern void* sub_402AE0(void* block, unsigned int nBytes);
// CRT free thunk (0x00B4388E) - frees the raw +0x44 buffer (distinct from the pool deallocator).
extern void j_j__free(void* block);

// 0x008B6E90
void __SQuestContents::Clear()
{
    m_flag04 = 0;
    // The original changes ECX to &m_text1 before this call (the first wide string is the receiver).
    g_pfnAssignWideStringRange(&m_text1, &g_emptyWide_E17460, 0);
    m_entryCount40 = 0;
    if ( m_buffer44 )
    {
        j_j__free(m_buffer44);
        m_buffer44 = 0;
    }
}

// 0x008B7550
__SQuestContents::__SQuestContents()
{
    m_text1.capacity   = 7;
    m_text1.length     = 0;
    m_text1.inlineBuf[0] = 0;
    m_text2.capacity   = 7;
    m_text2.length     = 0;
    m_text2.inlineBuf[0] = 0;
    m_buffer44 = 0;
    Clear();
    m_flag04 = 1;
}

// 0x008B75D0 (scalar deleting destructor 0x008B7760)
__SQuestContents::~__SQuestContents()
{
    // The vftable reinstall at entry is the compiler-emitted vptr reset. Clear runs first (it resets
    // only the first string and the buffer), then each large string's heap is freed - the second
    // string before the first - and each is reset to empty inline state.
    Clear();
    if ( m_text2.capacity >= 8 )
        sub_402AE0(m_text2.heap, 2 * m_text2.capacity + 2);
    m_text2.capacity   = 7;
    m_text2.length     = 0;
    m_text2.inlineBuf[0] = 0;
    if ( m_text1.capacity >= 8 )
        sub_402AE0(m_text1.heap, 2 * m_text1.capacity + 2);
    m_text1.capacity   = 7;
    m_text1.length     = 0;
    m_text1.inlineBuf[0] = 0;
}
