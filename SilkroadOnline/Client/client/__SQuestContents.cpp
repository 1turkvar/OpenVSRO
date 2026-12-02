#include "__SQuestContents.h"

#include <stdlib.h>   // free (the +0x44 buffer is an ordinary-new/CRT-free allocation, not pooled)

// Allocate the +0x44 entry buffer for a given entry count: the 3 reserved header DWORDs plus one DWORD
// per entry. Ordinary operator new, as in the original (which then frees it with CRT free; operator new
// maps to malloc in this CRT, so the new/free pairing is the original's own).
static SQuestEntryBuffer* AllocEntryBuffer(unsigned int nEntries)
{
    const size_t nDwords = 3 + nEntries;
    return static_cast<SQuestEntryBuffer*>(::operator new(nDwords * sizeof(DWORD)));
}

// 0x008B71D0 (retn 4)
void __SQuestContents::Assign(const __SQuestContents& src)
{
    m_flag04 = src.m_flag04;
    // assign(src, 0, npos) == copy the whole source string into m_text1. m_text2 is intentionally skipped.
    m_text1.assign(src.m_text1, 0, LWString::npos);

    // The raw +0x44 entry buffer: free the old, then re-allocate and copy the entries when the count is
    // non-zero. The reserved header is left uninitialised, matching the original.
    m_entryCount40 = src.m_entryCount40;
    if ( m_buffer44 )
    {
        free(m_buffer44);
        m_buffer44 = 0;
    }
    if ( m_entryCount40 )
    {
        m_buffer44 = AllocEntryBuffer(m_entryCount40);
        for ( unsigned int i = 0; i < m_entryCount40; ++i )
            m_buffer44->entries[i] = src.m_buffer44->entries[i];
    }
}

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
        free(m_buffer44);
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
