#include "client/CIFTControl.h"

// SIFTVariable value setter (thiscall; its body lives in SIFTVariable's TU and is not fully analysed
// yet, so it is wired as a typed extern rather than re-derived). value NULL -> empty value.
extern void (__thiscall* SIFTVariable_SetFromString)(SIFTVariable*, const char* pszValue);  // 0xB367B0

// 0xB3C020
CIFTControl::CIFTControl()
    : m_pNext(NULL)
    , m_pPrev(NULL)
{
    // The two base strings and the variable map construct themselves. The three fixed variables are
    // defined and cached. m_pParent is left uninitialised (AddControl sets it; quirk 2).
    m_pRect       = SetVariable("Rect", IFT_VECTOR4, NULL);
    m_pColor      = SetVariable("Color", IFT_DWORD, NULL);
    m_pSubSection = SetVariable("SubSection", IFT_STRING, NULL);
}

// 0xB3BE60: unlink from the sibling list, then the map and base strings tear themselves down.
// (quirk 1: the owning section's first/last child pointers are not updated here.)
CIFTControl::~CIFTControl()
{
    if (m_pNext)
        m_pNext->m_pPrev = m_pPrev;
    if (m_pPrev)
        m_pPrev->m_pNext = m_pNext;
}

// slot 0 (0xB3BF00)
Vector4* CIFTControl::GetRect()
{
    return m_pRect->GetVector4();
}

// slot 1 (0xB3BF10)
unsigned long* CIFTControl::GetColor()
{
    return m_pColor->GetColor();
}

// slot 2 (0xB3BF20)
LString* CIFTControl::GetSubSection()
{
    return m_pSubSection->GetString();
}

// slot 3 (0xB3B920)
void CIFTControl::GetVariableNames(LList<LString>::Type* pOut)
{
    pOut->clear();
    for (LMap<LString, SIFTVariable>::Type::iterator it = m_mapVariables.begin();
         it != m_mapVariables.end(); ++it)
    {
        pOut->push_back(it->first);
    }
}

// slot 4 (0xB3B750)
IInterfaceVariable* CIFTControl::FindVariable(const LString& strName)
{
    LMap<LString, SIFTVariable>::Type::iterator it = m_mapVariables.find(strName);
    if (it == m_mapVariables.end())
        return NULL;
    return &it->second;
}

// 0xB3BF30
SIFTVariable* CIFTControl::SetVariable(const char* pszName, int nType, const char* pszValue)
{
    LString strKey(pszName);
    SIFTVariable* pVar = &m_mapVariables[strKey];       // creates SIFTVariable(-1,0) if absent
    pVar->SetType(nType);                               // 0xB36380 (quirk 3: retypes/resets)
    SIFTVariable_SetFromString(pVar, pszValue);         // 0xB367B0
    return pVar;
}

// 0xB3B640
SIFTVariable* CIFTControl::FindVariableByName(const char* pszName)
{
    if (!pszName)
        return NULL;
    LString strKey(pszName);
    LMap<LString, SIFTVariable>::Type::iterator it = m_mapVariables.find(strKey);
    if (it == m_mapVariables.end())
        return NULL;
    return &it->second;
}

// 0xB3C110 / 0xB3B270: the .ift text serialisers. DEFERRED. Both method bodies exist in the binary,
// but a faithful port needs (a) SIFTVariable::SetFromString / ParseValue / QuoteInterfaceValue,
// whose bodies are not in the available analysis, (b) the interface-type-name lookup and line
// reader free functions, and (c) the file-manager write slot (vtbl+0x4C, slot 19) whose exact
// IFileManager type is unresolved. Left as a documented defer per PORTING_RULES; wire up once those
// helpers and the file-manager interface are dumped. The data model above is complete.
int CIFTControl::ReadFromFile(void* /*pFileManager*/, HANDLE /*hFile*/)
{
    return 0;
}

int CIFTControl::WriteToFile(void* /*pFileManager*/, HANDLE /*hFile*/)
{
    return 0;
}
