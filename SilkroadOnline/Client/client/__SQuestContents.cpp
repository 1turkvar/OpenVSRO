#include "__SQuestContents.h"

// CRT free thunk (0x00B4388E) - frees the raw +0x44 buffer (distinct from the pooled string heaps).
extern void j_j__free(void* block);

// 0x008B6E90
void __SQuestContents::Clear()
{
    m_flag04 = 0;
    // The original changes ECX to &m_text1 before this call (the first wide string is the receiver) and
    // assigns the shared empty-wide constant; that is an assign-empty, i.e. clear() (capacity retained).
    m_text1.clear();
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
    // Both strings default-construct to the empty inline state.
    m_buffer44 = 0;
    Clear();
    m_flag04 = 1;
}

// 0x008B75D0 (scalar deleting destructor 0x008B7760)
__SQuestContents::~__SQuestContents()
{
    // The vftable reinstall at entry is the compiler-emitted vptr reset. Clear runs first (it resets
    // only the first string and the buffer); each string's heap is then freed by its implicit
    // destructor - the second string before the first, matching reverse member-declaration order.
    Clear();
}
