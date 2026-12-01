#include "IModData.h"

// Archive helpers that live in another batch (free functions, already mapped). 0x40EEC0 grows the
// write buffer when the next store would overflow; 0x40EBA0 signals a read underflow by the deficit.
extern void sub_40EEC0(SModDataArchive* ar);   // 0x40EEC0: grow write buffer
extern void sub_40EBA0(int deficit);           // 0x40EBA0: read-underflow handler

// 0xC02B30 (base destructor body; scalar deleting thunk is compiler-emitted for vftable slot 0)
IModData::~IModData()
{
    // vptr reset only; no fields freed, no base.
}

// vftable slot 1 (0xC02B40): empty hook.
void IModData::OnSlot1()
{
}

// 0xC5ACE0 (vslot 2)
char IModData::CopyPayload(const IModData* src)
{
    m_value = src->m_value;
    m_word1 = src->m_word1;
    m_word2 = src->m_word2;
    m_word3 = src->m_word3;
    m_word4 = src->m_word4;
    m_word5 = src->m_word5;
    m_byte1 = src->m_byte1;
    m_byte2 = src->m_byte2;
    m_byte3 = src->m_byte3;
    m_byte4 = src->m_byte4;
    return (char)m_byte4;   // original returns the last byte it copied
}

// 0xC5C130 (vslot 3): append the header then the 28-byte payload, growing the buffer before each store.
int IModData::Serialize(SModDataArchive* ar)
{
    if ( (unsigned int)(ar->cursor + 1) > (unsigned int)ar->end ) sub_40EEC0(ar);
    *ar->cursor = (int)m_header;              ar->cursor += 1;
    if ( (unsigned int)(ar->cursor + 1) > (unsigned int)ar->end ) sub_40EEC0(ar);
    *(float*)ar->cursor = m_value;            ar->cursor += 1;
    if ( (unsigned int)(ar->cursor + 1) > (unsigned int)ar->end ) sub_40EEC0(ar);
    *ar->cursor = (int)m_word1;               ar->cursor += 1;
    if ( (unsigned int)(ar->cursor + 1) > (unsigned int)ar->end ) sub_40EEC0(ar);
    *ar->cursor = (int)m_word2;               ar->cursor += 1;
    if ( (unsigned int)(ar->cursor + 1) > (unsigned int)ar->end ) sub_40EEC0(ar);
    *ar->cursor = (int)m_word3;               ar->cursor += 1;
    if ( (unsigned int)(ar->cursor + 1) > (unsigned int)ar->end ) sub_40EEC0(ar);
    *ar->cursor = (int)m_word4;               ar->cursor += 1;
    if ( (unsigned int)(ar->cursor + 1) > (unsigned int)ar->end ) sub_40EEC0(ar);
    *ar->cursor = (int)m_word5;               ar->cursor += 1;

    unsigned char* bytes = (unsigned char*)ar->cursor;
    bytes[0] = m_byte1;
    bytes[1] = m_byte2;
    bytes[2] = m_byte3;
    bytes[3] = m_byte4;
    ar->cursor = (int*)(bytes + 4);
    return (int)ar;
}

// 0xC5C2A0 (vslot 4): read the payload back (header is consumed by the caller, not here).
int IModData::DeserializePayload(SModDataArchive* ar)
{
    if ( (int)ar->cursor + 4 > (int)ar->end ) sub_40EBA0((int)ar->cursor - (int)ar->end + 4);
    m_value = *(float*)ar->cursor;            ar->cursor += 1;
    if ( (int)ar->cursor + 4 > (int)ar->end ) sub_40EBA0((int)ar->cursor - (int)ar->end + 4);
    m_word1 = (unsigned int)*ar->cursor;      ar->cursor += 1;
    if ( (int)ar->cursor + 4 > (int)ar->end ) sub_40EBA0((int)ar->cursor - (int)ar->end + 4);
    m_word2 = (unsigned int)*ar->cursor;      ar->cursor += 1;
    if ( (int)ar->cursor + 4 > (int)ar->end ) sub_40EBA0((int)ar->cursor - (int)ar->end + 4);
    m_word3 = (unsigned int)*ar->cursor;      ar->cursor += 1;
    if ( (int)ar->cursor + 4 > (int)ar->end ) sub_40EBA0((int)ar->cursor - (int)ar->end + 4);
    m_word4 = (unsigned int)*ar->cursor;      ar->cursor += 1;
    if ( (int)ar->cursor + 4 > (int)ar->end ) sub_40EBA0((int)ar->cursor - (int)ar->end + 4);
    m_word5 = (unsigned int)*ar->cursor;      ar->cursor += 1;

    unsigned char* bytes = (unsigned char*)ar->cursor;
    m_byte1 = bytes[0];
    m_byte2 = bytes[1];
    m_byte3 = bytes[2];
    m_byte4 = bytes[3];
    ar->cursor = (int*)(bytes + 4);
    return (int)ar;
}
