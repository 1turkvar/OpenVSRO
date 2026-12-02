#include "CDataManagerCore.h"

#include <stdio.h>     // sprintf_s
#include <stdlib.h>    // free
#include <new>         // ::operator new

#include "BSLib/BSDebug.h"                            // BS_ASSERT_DIALOG / BSAssertDialog
#include "GFXFileManager/FileManager.h"               // IFileManager (Open 11 / Read 18 / Close 17 / GetFileSize 35)
#include "gfx/gfxmainframe/StringLineReaderW.h"       // CStringLineReaderW
#include "gfx/gfxmainframe/StringProcessW.h"          // CStringProcessW
#include "gfx/gfxmainframe/StringSeparatorsW.h"       // STRING_SEPARATORS_W
#include "Data/RefShopLookups.h"                      // g_GlobalDataManager + GetItemData / SItemDataView

typedef CharacterVisualChange::CObject    CObject;
typedef CharacterVisualChange::Condition  Condition;

// --- foreign globals / factory (owned elsewhere; modelled here only as typed externs) --------------

// The game client's single file manager and media (base) path. The original reaches them through the
// accessors 0x4F9C70 (returns the global file-manager pointer at 0xEED344) and 0x4F9CA0 (returns
// &0xEED578; +0xA4 is the media-path LString at 0xEED61C). Both globals live in another translation
// unit; here they are externs with their origin addresses noted.
extern IFileManager* g_pFileManager;    // 0xEED344
extern LString       g_strMediaPath;    // 0xEED61C

// 0x4E9E50: the visual-change object factory (__cdecl free function). Switches on nType: 1 CObjItem,
// 2 CObjAvartar, 3 CObjSkill, 4 CObjAddAttach, 5 CObjOptimizeCloth, 6 CObjDefalutCloth, 7 CObjTime;
// NULL for any other value. The CObj* subclasses are unported, so this stays an extern.
extern CObject* CreateVisualChangeObject(int nType);   // 0x4E9E50

// --- query-condition stack temporaries used by CheckEquipItemVisualSlot -----------------------------
// Minimal typed views of two unported condition classes. The full RTTI hierarchy (Condition_Item :
// Condition_TID, Condition_Avartar : Condition_VisualSlot : Condition_TID; vftables 0x00D81B70 /
// 0x00D81B8C with their own MatchesCondition / LoadArguments overrides) ships in its own batch. Here
// only the data layout the match reads is needed: CheckEquipItemVisualSlot never calls these objects'
// own virtuals -- it passes them as the query to FindMatchingVisual, which dispatches on the STORED
// object's condition and reads the query's m_value (+0x04), dwTypeId (+0x0C) and dwVisualSlot (+0x10).
namespace {

struct Condition_Item : Condition        // sizeof 0x10, vftable 0x00D81B70
{
    DWORD dwTypeId;   // +0x0C
    Condition_Item() { m_value = 1; dwTypeId = 0; }   // m_value 1 = item kind
};
C_ASSERT(sizeof(Condition_Item) == 0x10);

struct Condition_Avartar : Condition     // sizeof 0x14, vftable 0x00D81B8C
{
    DWORD dwTypeId;      // +0x0C
    DWORD dwVisualSlot;  // +0x10
    Condition_Avartar() { m_value = 2; dwTypeId = 0; dwVisualSlot = 0; }   // m_value 2 = avatar kind
};
C_ASSERT(sizeof(Condition_Avartar) == 0x14);

// 0x4E8800 (inlined by the callers): true when both the query and the object's own condition are set
// and the object's condition matches the query. quirk: the ported Condition::MatchesCondition takes a
// Target*, but the original passes a Condition-derived object; Target and Condition share the +0x04
// layout, and the stored object's (derived) override also reads the query's +0x0C / +0x10 fields, so
// the query address is forwarded unchanged. The Condition.h owner should widen the parameter type.
bool MatchesObjectCondition(CObject* pObj, const Condition* pQuery)
{
    if (!pQuery || !pObj->m_pCondition)
        return false;
    return pObj->m_pCondition->MatchesCondition(
               reinterpret_cast<const CharacterVisualChange::Target*>(pQuery)) != 0;
}

} // namespace

// 0x4EDB00
CharacterVisualChange::CDataManagerCore::CDataManagerCore()
{
    // The vptr install and both containers' default construction are compiler-emitted.
}

// 0x4ED9D0 (vftable slot 0; scalar deleting thunk 0x4EDB70 frees via the CRT free when its flag bit 0
// is set -- compiler-emitted, not hand-written).
CharacterVisualChange::CDataManagerCore::~CDataManagerCore()
{
    ClearVisualObjects();
    // ~m_vecItemIds then ~m_mapObjects run next (compiler-emitted, reverse member order).
}

// 0x4EC1F0 (vftable slot 1)
int CharacterVisualChange::CDataManagerCore::ApplyVisualChanges(int nParam)
{
    for (ObjectMap::iterator it = m_mapObjects.begin(); it != m_mapObjects.end(); ++it)
    {
        CObject* pObj = it->second;
        if (pObj)
            pObj->RejectRequest(nParam);   // CObject vftable slot 1; the result is discarded
    }
    return 1;
}

// 0x4EC120
void CharacterVisualChange::CDataManagerCore::ClearVisualObjects()
{
    for (ObjectMap::iterator it = m_mapObjects.begin(); it != m_mapObjects.end(); ++it)
    {
        delete it->second;   // virtual scalar deleting destructor (CObject vftable slot 0)
        it->second = NULL;
    }
    m_mapObjects.clear();
}

// 0x4EC170
DWORD CharacterVisualChange::CDataManagerCore::FindMatchingVisual(const Condition* pCondition)
{
    for (ObjectMap::iterator it = m_mapObjects.begin(); it != m_mapObjects.end(); ++it)
    {
        CObject* pObj = it->second;
        if (pObj && MatchesObjectCondition(pObj, pCondition))
            return (DWORD)pObj->m_dwID;
    }
    return 0;
}

// 0x4EC9D0
BOOL CharacterVisualChange::CDataManagerCore::CheckEquipItemVisualSlot()
{
    Condition_Item    condItem;      // kind 1 (ordinary item)
    Condition_Avartar condAvatar;    // kind 2 (avatar item)

    for (ItemIdVector::iterator it = m_vecItemIds.begin(); it != m_vecItemIds.end(); ++it)
    {
        SItemDataView* pItem = g_GlobalDataManager.GetItemData(*it);
        BS_ASSERT_DIALOG(pItem != NULL);   // quirk: release continues and dereferences NULL below

        WORD wTypeId = pItem->wPackedTypeId;

        const Condition* pCond;
        // tid1 == 3, tid2 == 1, tid3 == 13 -> an avatar item (matched on type id + visual slot).
        if (!(wTypeId & 0x02) && (wTypeId & 0x1C) == 0x0C &&
            (wTypeId & 0x60) == 0x20 && (wTypeId & 0x780) == 0x680)
        {
            condAvatar.dwTypeId     = wTypeId;
            condAvatar.dwVisualSlot = pItem->dwAvatarVisualSlot;
            pCond = &condAvatar;
        }
        else
        {
            condItem.dwTypeId = wTypeId;
            pCond = &condItem;
        }

        if (!FindMatchingVisual(pCond))
            return FALSE;   // this item id has no matching visual object
    }
    return TRUE;            // also TRUE for an empty list
}

// 0x4ECC50
void CharacterVisualChange::CDataManagerCore::AddValidObjectId(DWORD dwItemId, int nObjectId)
{
    // quirk: the decompiler's (char, int) signature is a misread -- the first stack arg (the item id)
    // is pushed only when the second (the paired visual-change object id) is a real id.
    if (nObjectId != 0 && nObjectId != -1)
        m_vecItemIds.push_back(dwItemId);
}

// 0x4ECC70
void CharacterVisualChange::CDataManagerCore::CollectMatchingObjectIds(const Condition* pCondition,
                                                                       ItemIdVector* pOut)
{
    pOut->clear();
    for (ObjectMap::iterator it = m_mapObjects.begin(); it != m_mapObjects.end(); ++it)
    {
        CObject* pObj = it->second;
        if (pObj && MatchesObjectCondition(pObj, pCondition))
            pOut->push_back((DWORD)pObj->m_dwID);
    }
}

// 0x4EC960
CharacterVisualChange::CObject* CharacterVisualChange::CDataManagerCore::GetObject(DWORD dwID) const
{
    ObjectMap::const_iterator it = m_mapObjects.find(dwID);
    return it != m_mapObjects.end() ? it->second : NULL;
}

// 0x4ED530
int CharacterVisualChange::CDataManagerCore::LoadData()
{
    char szPath[512];
    sprintf_s(szPath, 512, "%stextdata\\charactervisualchange.txt", g_strMediaPath.c_str());

    IFileManager* pFM = g_pFileManager;
    HANDLE hFile = pFM->Open(szPath, GENERIC_READ, 0);                 // slot 11
    if (hFile == INVALID_HANDLE_VALUE)
    {
        // quirk: the file-open failure path returns the assert dialog's result (not a clean 0) and
        // allocates no buffer. BSAssertDialog returns FALSE when the caller should break.
        bool bContinue = BSAssertDialog(__LINE__, __FILE__,
                                        "File Not Find. (LoadData) : \"%s\"", szPath);
        if (!bContinue)
            __debugbreak();
        return bContinue;
    }

    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                      // slot 35
    DWORD nChars = dwSize >> 1;                                        // UTF-16LE: byte count / 2

    // operator new maps to the CRT malloc in this build, so the matching release below is free().
    wchar_t* pBuf = (wchar_t*)::operator new(2 * (nChars + 1));
    pBuf[nChars] = 0;
    DWORD dwRead = 0;
    pFM->Read(hFile, pBuf, dwSize, &dwRead);                           // slot 18

    CStringLineReaderW reader(FALSE, TRUE);                            // keep CR/LF, skip blank lines
    reader.Attach(pBuf + 1, (int)nChars - 1);                         // skip the one UTF-16 BOM wchar

    STRING_SEPARATORS_W seps;
    seps.Add(L'\t', 0);   // tab ends a token (not included)
    seps.Add(L'\r', 0);   // CR ends a token (not included)

    while (CStringProcessW* pLine = reader.NextNonEmptyLine())
    {
        if (!pLine->ReadInt(NULL, true))                  // column 0: enable flag (0 => skip the row)
            continue;
        DWORD dwID = (DWORD)pLine->ReadInt(NULL, true);   // column 1: visual-object id

        LWString strName;                                 // column 2: name token, read and discarded
        pLine->ReadToken(&strName, &seps, true, false);

        int nType = pLine->ReadInt(NULL, true);           // column 3: object class (1..7)

        CObject* pObj = CreateVisualChangeObject(nType);
        if (!pObj || pObj->LoadFromTokens(dwID, pLine, &seps))
        {
            // quirk: an unknown type gives pObj == NULL, which is still inserted (a dead id). quirk: a
            // duplicate id trips this debug assert; in release map::insert silently fails and leaks pObj.
            BS_ASSERT_DIALOG(GetObject(dwID) == NULL);
            m_mapObjects.insert(ObjectMap::value_type(dwID, pObj));
        }
        else
        {
            delete pObj;   // LoadFromTokens failed -> drop the object (CObject vftable slot 0)
        }
    }

    free(pBuf);                                                        // paired with the operator new above
    pFM->Close(hFile);                                                 // slot 17

    int nRet = CheckEquipItemVisualSlot();
    BS_ASSERT_DIALOG(nRet == 1);   // every registered item id must resolve to a visual object
    return nRet;
}
