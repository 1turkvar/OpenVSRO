#include "client/SIFTVariable.h"

#include "EngineCommon/MemPool.h"       // CMemPool<tag,T,count,flag>

// The seven shared IFT variant pools (owned elsewhere; declared here for New()/Delete()). Tag bytes
// spell "IFT001".."IFT007"; each is CMemPool<tag, T, 100, 1>.
extern CMemPool<0x4946543030310000ui64, int,           100, 1> g_poolIFTInt;      // 0x110D3C8
extern CMemPool<0x4946543030320000ui64, float,         100, 1> g_poolIFTFloat;    // 0x110D420
extern CMemPool<0x4946543030330000ui64, Vector2,       100, 1> g_poolIFTVector2;  // 0x110D478
extern CMemPool<0x4946543030340000ui64, Vector3,       100, 1> g_poolIFTVector;   // 0x110D4D0
extern CMemPool<0x4946543030350000ui64, Vector4,       100, 1> g_poolIFTVector4;  // 0x110D528
extern CMemPool<0x4946543030360000ui64, unsigned long, 100, 1> g_poolIFTDword;    // 0x110D580
extern CMemPool<0x4946543030370000ui64, LString,       100, 1> g_poolIFTString;   // 0x110D5D8

// 0xB364F0
SIFTVariable::SIFTVariable(int nType, char bFlag)
    : m_bFlag(bFlag)
    , m_pValue(NULL)
{
    m_nType = IFT_NONE;     // base leaves it uninitialised; start at "none" before SetType
    SetType(nType);
}

// 0xB36560
SIFTVariable::~SIFTVariable()
{
    SetType(IFT_NONE);      // frees the pooled element; the name tears itself down
}

int*           SIFTVariable::GetInt()     { return (int*)m_pValue; }            // slot 0, 0xB35360
float*         SIFTVariable::GetFloat()   { return (float*)m_pValue; }          // slot 1, 0xB35370
Vector2*       SIFTVariable::GetVector2() { return (Vector2*)m_pValue; }        // slot 2, 0xB35380
Vector4*       SIFTVariable::GetVector4() { return (Vector4*)m_pValue; }        // slot 3, 0xB353A0
unsigned long* SIFTVariable::GetColor()   { return (unsigned long*)m_pValue; }  // slot 4, 0xB353B0
LString*       SIFTVariable::GetString()  { return (LString*)m_pValue; }        // slot 5, 0xB353C0
Vector3*       SIFTVariable::GetVector3() { return (Vector3*)m_pValue; }        // slot 7, 0xB35390

// 0xB36380
void SIFTVariable::SetType(int nType)
{
    switch (m_nType)
    {
    case IFT_INT:     g_poolIFTInt.Delete((int*)m_pValue); break;
    case IFT_FLOAT:   g_poolIFTFloat.Delete((float*)m_pValue); break;
    case IFT_VECTOR2: g_poolIFTVector2.Delete((Vector2*)m_pValue); break;
    case IFT_VECTOR:  g_poolIFTVector.Delete((Vector3*)m_pValue); break;
    case IFT_VECTOR4: g_poolIFTVector4.Delete((Vector4*)m_pValue); break;
    case IFT_DWORD:   g_poolIFTDword.Delete((unsigned long*)m_pValue); break;
    case IFT_STRING:  g_poolIFTString.Delete((LString*)m_pValue); break;    // runs the LString dtor
    default: break;
    }
    m_pValue = NULL;
    m_nType = nType;
    switch (nType)
    {
    case IFT_INT:     m_pValue = g_poolIFTInt.New(); break;
    case IFT_FLOAT:   m_pValue = g_poolIFTFloat.New(); break;
    case IFT_VECTOR2: m_pValue = g_poolIFTVector2.New(); break;
    case IFT_VECTOR:  m_pValue = g_poolIFTVector.New(); break;
    case IFT_VECTOR4: m_pValue = g_poolIFTVector4.New(); break;
    case IFT_DWORD:   m_pValue = g_poolIFTDword.New(); break;
    case IFT_STRING:  m_pValue = g_poolIFTString.New(); break;   // default-constructs the LString
    default: break;     // IFT_NONE or an out-of-range tag leaves m_pValue NULL (quirk 4)
    }
}
