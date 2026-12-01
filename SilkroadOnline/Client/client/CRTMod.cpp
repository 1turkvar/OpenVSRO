#include "CRTMod.h"

// Sized deallocate through the shared pool (the string's heap buffer); resolved when its owner lands.
extern void DeallocatePooledBytes(void* block, unsigned n);   // 0x402AE0 free

// 0xC455B0
CRTMod::CRTMod()
{
    // vftable installed by the compiler. Clear the config words, set the -1 sentinel, empty the name
    // (inline, length 0, capacity 15) and the default threshold 0.5. The gap at +0x1C is left untouched,
    // exactly as the original.
    m_field04 = 0;
    m_field0C = 0;
    m_context08 = 0;
    m_field10 = 0;
    m_field14 = 0;
    m_field18 = 0xFFFFFFFF;
    m_name.length = 0;
    m_name.capacity = 15;
    m_name.inlineBuf[0] = 0;
    m_field38 = 0;
    m_threshold = 0.5f;
}

// 0xC456C0
CRTMod::~CRTMod()
{
    // vftable reinstalled by the compiler. Free the name's heap buffer only in large-string mode, then
    // reset it to the empty inline state. Returns 0 in the original; a direct destructor call discards it.
    if (m_name.capacity >= 0x10)
        DeallocatePooledBytes(m_name.heapPtr, m_name.capacity + 1);
    m_name.capacity = 15;
    m_name.length = 0;
    m_name.inlineBuf[0] = 0;
}

// 0xC43750
int CRTMod::Initialize(int param0C, int context08, int param10, int param04, int param14)
{
    m_field0C = param0C;
    m_field10 = param10;
    m_context08 = context08;
    m_field14 = param14;
    m_field04 = param04;
    return 1;
}

// 0xC43780
BOOL CRTMod::MeetsContextThreshold()
{
    // Compare this modifier's threshold against the context object's compareValue (+0x7C). The compare
    // is done in x87 double precision in the original; the result is the `>=` test.
    return m_threshold >= ((const SRTModContext*)m_context08)->compareValue;
}

// slots 2..14: empty reserved virtuals (bare `retn 4`).
void CRTMod::Reserved02(int) {}
void CRTMod::Reserved03(int) {}
void CRTMod::Reserved04(int) {}
void CRTMod::Reserved05(int) {}
void CRTMod::Reserved06(int) {}
void CRTMod::Reserved07(int) {}
void CRTMod::Reserved08(int) {}
void CRTMod::Reserved09(int) {}
void CRTMod::Reserved10(int) {}
void CRTMod::Reserved11(int) {}
void CRTMod::Reserved12(int) {}
void CRTMod::Reserved13(int) {}
void CRTMod::Reserved14(int) {}
