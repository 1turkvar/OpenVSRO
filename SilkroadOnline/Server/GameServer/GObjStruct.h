#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "GameServer/GObj.h"

class CByteStream;

// GObjStruct.cpp: CGObjStruct, the structure objects of the world (TypeID 4-1; the event zones,
// CGObjEventZone, derive from it).

// ---------------------------------------------------------------------------------------------
// CGObjStruct (vftable 0xAF7A2C, 306 slots; CBase at +4 with vftable 0xAF7EF8, CGObj's
// GetRuntimeClass; 0x184 bytes). Provided by GS46: the constructor (sub_52EBC0), the destructor
// (sub_52EC90), the pool (CQue_CGObjStruct 0xAF7F0C, the class link) and the slots 0, 172, 212,
// 213, 214, 220, 221, 294, 298 and 305 (0x52ED40 ..); the owning part completes the class. The
// slots 300 .. 304 (0x52DAE0 .. 0x52DB60) and slot 224 (0x52DB70, folded: 0) are of GS45.

class CGObjStruct : public CGObj
{
public:
    CGObjStruct();                                          // Provided by GS46 (sub_52EBC0)
    virtual ~CGObjStruct();                                 // Provided by GS46 (sub_52EC90)

    virtual void Reset();                                   // 0 Provided by GS46 (0x52ED40)
    // 172 Provided by GS46
    virtual BOOL EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2, float f,
                            DWORD dwFlag);
    // 212 Provided by GS46
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);
    virtual void FreeToPool(CGObj** ppObj);                 // 213 Provided by GS46
    virtual void Release();                                 // 214 Provided by GS46
    // ReturnConst_0_3 (0x52DB70, folded with the siege classes and CGEventDaemon): xor eax, eax
    // (the high DWORD is what edx holds; 0 here).
    virtual __int64 GetID64() { return 0; }                 // 224
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294 Provided by GS46
    virtual void vf298(BYTE byValue);                       // 298 Provided by GS46 (0x52F0E0)

    // The slots of CGObjStruct
    // CGObjStruct::vf300 (0x52DAE0): the four values and the name.
    virtual void SetStructInfo(BYTE by15E, BYTE by15F, DWORD dw160, DWORD dw164,
                               const char* pszName);       // 300
    virtual BYTE GetByte15E();                              // 301 (0x52DB30)
    virtual BYTE GetByte15F();                              // 302 (0x52DB40)
    virtual DWORD GetDword160();                            // 303 (0x52DB50)
    virtual DWORD GetDword164();                            // 304 (0x52DB60)
    virtual void vf305();                                   // 305 Provided by GS46 (0x52F120)

public:
    BYTE                m_ab14C[0x12];      // +14C Provided by GS46
    BYTE                m_by15E;            // +15E slot 300
    BYTE                m_by15F;            // +15F
    DWORD               m_dw160;            // +160
    DWORD               m_dw164;            // +164
    std::string         m_strName;          // +168
};

C_ASSERT(FIELD_OFFSET(CGObjStruct, m_by15E) == 0x15E);
C_ASSERT(FIELD_OFFSET(CGObjStruct, m_strName) == 0x168);
C_ASSERT(sizeof(CGObjStruct) == 0x184);
