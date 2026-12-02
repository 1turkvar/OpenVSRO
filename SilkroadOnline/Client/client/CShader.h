#pragma once
#include <windows.h>
#include <stddef.h>

// CShader (vftable 0xE0DE94, 3 slots: virtual dtor + 2 pure) — abstract base of the shader wrappers
// (CVertexShader derives it: CVertexShader::~ calls CShader::~ at 0xC5A6D0). It carries no data of its
// own beyond the vptr (object extent 4); the concrete shader classes add their fields after it.
class CShader
{
public:
    // 0xC5A6C0: install the vptr only.
    CShader();

    // 0xC5A6D0 (slot 0, scalar deleting dtor 0xC5A6E0): reset the vptr; the thunk frees via CRT free when
    // its flags bit 0 is set.
    virtual ~CShader();

    // Slots 1 and 2 are pure in the base and implemented by the concrete shaders (e.g. CVertexShader's
    // bind / release). Their exact signatures are not proven from the base alone; declared here as no-arg
    // void placeholders purely to hold the vtable slot order until the derived shaders are ported.
    virtual void ShaderSlot1() = 0;   // slot 1 (__purecall in the base)
    virtual void ShaderSlot2() = 0;   // slot 2 (__purecall in the base)
};

C_ASSERT(sizeof(CShader) == 4);
