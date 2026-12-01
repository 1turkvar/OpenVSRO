#pragma once
#include <windows.h>
#include <stddef.h>

// CEEProgramBase (RTTI .?AVCEEProgramBase@@, vftable 0xE0F4CC, 3 slots). Polymorphic root, no base,
// object extent 0x0C. It is the base ABI prefix shared by CEESource / CEESourceList (separate classes,
// their own batches). Slot 0 is the destructor, slot 1 an empty virtual hook, slot 2 a pure virtual.
struct SEEProgramSource;  // the constructor's argument object; only its +0x08 word is read here

class CEEProgramBase
{
public:
    // 0xCA19E0: install the vptr, copy the source's +0x08 word into m_context, and retain the source.
    // (IDA marks this body dead because its callers inline it, but it is the real constructor.)
    explicit CEEProgramBase(const SEEProgramSource* source);

    // 0xCA1A00 (vftable slot 0): reinstall the vptr only; no field teardown.
    virtual ~CEEProgramBase();

    // 0xCA1A10 (vftable slot 1): empty hook (nullsub), returns nothing, preserves EAX.
    virtual void OnReserved();

    // vftable slot 2: __purecall in the base; the derived class supplies the body.
    virtual int Execute() = 0;

public:
    const void* m_context;  // +0x04  borrowed context copied from source->+0x08 (pointee type unresolved)
    const void* m_source;   // +0x08  the constructor argument, retained verbatim (pointee type unresolved)
};

C_ASSERT(sizeof(CEEProgramBase) == 0x0C);
C_ASSERT(offsetof(CEEProgramBase, m_context) == 0x04);
C_ASSERT(offsetof(CEEProgramBase, m_source)  == 0x08);

// The constructor reads only source->+0x08; the rest of the source object is other classes' state.
struct SEEProgramSource
{
    char        reserved_00[0x08];  // +0x00  not touched by CEEProgramBase
    const void* contextAt08;        // +0x08  copied into CEEProgramBase::m_context
};
C_ASSERT(offsetof(SEEProgramSource, contextAt08) == 0x08);
