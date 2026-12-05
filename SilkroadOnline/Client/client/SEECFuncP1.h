#pragma once

#include <windows.h>

#include "IEECommand.h"
#include "IEEParameter.h"

// SEECFuncP1<T, P> (RTTI .?AV?$SEECFuncP1@VCEFUpdater@@USEFStaticEmit@@@@; vftable 0xE0EEEC, 5 slots:
// BindParameter0 0xC90BA0, the IEECommand BindParameter1 / GetParameter1, GetParameter0 0xC90BC0 and
// Execute 0xC92700; sizeof 0x14). A command that calls a member function of its target with its bound
// parameter value: the "StaticEmit" command (factory 0xC93170) runs CEFUpdater::StaticEmit with the
// SEFStaticEmit of its source.
template <class T, class P>
class SEECFuncP1 : public IEECommand
{
public:
    typedef void (T::*PFN)(const P*);

    explicit SEECFuncP1(PFN pfn)
        : m_pValue(NULL), m_pfn(pfn)
    {
    }

    // 0xC90BA0 (vslot 0): bind the value of the parameter.
    virtual void BindParameter0(IEEParameter* pParam)
    {
        m_pValue = static_cast<const P*>(pParam->GetValueConst());
    }

    // 0xC90BC0 (vslot 2)
    virtual void* GetParameter0()
    {
        return const_cast<P*>(m_pValue);
    }

    // 0xC92700 (vslot 4): (target->*m_pfn)(the bound value).
    virtual void Execute(void* pTarget)
    {
        (static_cast<T*>(pTarget)->*m_pfn)(m_pValue);
    }

public:
    const P*    m_pValue;   // +0x0C
    PFN         m_pfn;      // +0x10
};
