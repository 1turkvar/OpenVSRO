#include "GIG.h"
#include "CGWnd.h"   // CGWnd::CreateWnd / CGWnd::ScheduleWindowDelete (the gwnd.cpp factory / deferred destroy)

// --- foreign free helpers (owner "free" in the index; still sub_ names) ---

// 0xB9B6A0: look a name up in the global runtime-class registry map (head 0x0110F8CC) via a
// lower-bound walk; returns the node's record value (+0x24) or NULL.
extern SGWndRuntimeClass* __cdecl sub_B9B6A0(const LString* pName);

// GIG g_GIG @0xEC2644. Data-initialised in the original image; here an ordinary global whose vptr the
// compiler installs. The real ctor below therefore has no run-time callers.
GIG g_GIG;

GIG::GIG()
{
    // vptr store only (no data members). Dead at run time: g_GIG is the sole instance and is
    // pre-initialised in .data in the original.
}

SGWndRuntimeClass* GIG::FindRuntimeClass(const LString* pName)
{
    return sub_B9B6A0(pName);
}

void GIG::LinkRuntimeClassParent(SGWndRuntimeClass* pRecord)
{
    SGWndRuntimeClass* pClass = pRecord;
    SGWndRuntimeClass* pHost;
    // Climb the plug-in record's parent chain, resolving each ancestor's name against the host
    // registry, until a host record is found.
    do
    {
        pClass = pClass->pParent;      // quirk: unchecked; the original has no NULL / depth guard, so
                                       // an unresolvable chain loops forever (deref of a NULL parent).
        LString strName(pClass->pszName);
        pHost = FindRuntimeClass(&strName);   // slot 0 (virtual in the original)
    } while (pHost == 0);
    pRecord->pParent = pHost;
}

CGWnd* GIG::CreateObjectByCharName(CGWnd* pParent, const char* pszClass, RECT* pRect, int nControlId)
{
    LString strName(pszClass);
    SGWndRuntimeClass* pRecord = FindRuntimeClass(&strName);
    return CGWnd::CreateWnd(pParent, pRecord, pRect, nControlId, 0);
}

CGWnd* GIG::CreateObjectByStringName(CGWnd* pParent, const LString* pName, RECT* pRect, int nControlId)
{
    SGWndRuntimeClass* pRecord = FindRuntimeClass(pName);
    return CGWnd::CreateWnd(pParent, pRecord, pRect, nControlId, 0);
}

CGWnd* GIG::CreateObject(CGWnd* pParent, SGWndRuntimeClass* pRecord, RECT* pRect, int nControlId)
{
    LinkRuntimeClassParent(pRecord);   // slot 1 (virtual in the original)
    return CGWnd::CreateWnd(pParent, pRecord, pRect, nControlId, 0);
}

BOOL GIG::DestroyObject(CGWnd* pWnd)
{
    return CGWnd::ScheduleWindowDelete(pWnd);
}
