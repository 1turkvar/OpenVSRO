#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LMap<K,V>::Type, LString

// CShaderBlock (vftable 0xE0DE78, 1 slot; heap object, operator new(0x2C)) — the parsed "#ifdef … #endif"
// parameter block of one shader source file. Each parameter is a preprocessor macro: a name mapped to a
// freshly-allocated C-string value. Owned by CShaderBlockManager (keyed by file path).
class IFileManager;   // GFXFileManager/FileManager.h

class CShaderBlock
{
public:
    // The macro table: name -> value text. The value is a raw operator-new'd C string, owned by the block
    // and released with free() (see Clear); hence char*, not LString.
    typedef LMap<LString, char*>::Type ParamMap;

    // 0xC59570: install the vptr; the map and string default-construct empty.
    CShaderBlock();

    // 0xC593A0 (slot 0, scalar deleting dtor 0xC595C0): Clear(), then the members tear down.
    virtual ~CShaderBlock();

    // 0xC57A00: free every parameter value, then empty the map and the string.
    void Clear();

    // 0xC56F40: look a parameter up by name; return its value string, or NULL when absent (tree lookup).
    const char* FindParameter(const LString& name);

    // 0xC58010: the section of the shader source (m_str) that follows the marker "##<name>" and is
    // delimited by the next '{' and '}'; its defines are resolved into *pOut. FALSE (with *pOut cleared)
    // when the name is empty or the marker or a delimiter is missing.
    BOOL ExtractSectionByName(const LString* pName, LString* pOut);
    // 0xC57B50 (open unit L15, not ported yet): scans the section text for "#define" lines and appends the
    // matching parameter values to *pOut.
    BOOL ResolveDefines(const LString* pText, LString* pOut);
    // 0xC58C70 (open unit, not ported yet): read the shader file pPath through pFileManager into m_str and
    // its parameter blocks into m_params. FALSE when the file cannot be read.
    BOOL LoadBlocksFromFile(IFileManager* pFileManager, const LString* pPath);

public:
    ParamMap m_params;   // +0x04
    LString  m_str;      // +0x10  the shader source text ExtractSectionByName searches
};

C_ASSERT(offsetof(CShaderBlock, m_params) == 0x04);
C_ASSERT(offsetof(CShaderBlock, m_str)    == 0x10);
C_ASSERT(sizeof(CShaderBlock)             == 0x2C);
