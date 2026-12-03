#include "CICNonuser.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CCObjAnimation.h"

// The runtime-class record and class id of CICNonuser (data of the class registration).
extern BYTE  g_CICNonuserClassMeta;      // 0x00EF1AA4  (slot 0, 0x9D4310)
extern DWORD g_CICNonuserClassId;        // 0x00EF1AB0  (slot 1, 0x9D4320)

// 0x9D4280
CICNonuser::CICNonuser()
{
    // The non-user characters animate a plain model (characters with equipment use a CCObjCharacter).
    // CIObject's ctor left m_pAnimation NULL; CIObject's dtor deletes it.
    m_pAnimation = new CCObjAnimation();
}

// 0x9D4330; scalar deleting dtor 0x9D43D0.
CICNonuser::~CICNonuser()
{
    // m_nonuserLink unlinks itself (0x9D4170), then ~CICharactor (0x9D2900).
}

// 0x9D4360
CICNonuser* CICNonuser::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICNonuser));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICNonuser();
}

// 0x9D40E0
void CICNonuser::DestroyObject(CICNonuser* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICNonuser();
        MemCacheFree(pObject);
    }
}

// 0x9D4310 (slot 0)
void* CICNonuser::GetClassMetadataAddress()
{
    return &g_CICNonuserClassMeta;
}

// 0x9D4320 (slot 1)
int CICNonuser::GetClassMetadataValue()
{
    return (int)g_CICNonuserClassId;
}
