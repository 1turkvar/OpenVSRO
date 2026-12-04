#include "client/GlobalEffectManager.h"

#include <stdio.h>      // sprintf_s
#include <stdlib.h>     // atol

#include "BSLib/BSDebug.h"                         // BSAssertDialog (0x49E490)
#include "BSLib/Util/StringCheck.h"                // CStringLineReader, CStringProcess, STRING_SEPARATORS
#include "GFXFileManager/FileManager.h"            // IFileManager
#include "gfx/gfxmainframe/StringLineReaderW.h"    // CStringLineReaderW, CStringProcessW
#include "client/CGame.h"                          // g_Game (Media.pk2, the data root)
#include "client/CommaFloatParse.h"                // ParseFloatPair, ParseFloatTriple
#include "client/CTextureCache.h"                  // ReleaseParticleTextureNow
#include "client/SCharLodData.h"
#include "client/SItemOptionVariantRecord.h"
#include "client/SItemTypeNumberRecord.h"
#include "client/SSkillEffectDef.h"
#include "client/SSkillEffectPhaseGroup.h"
#include "client/SSkillLight.h"
#include "client/StringConvert.h"                  // MultiToLWString
#include "client/Data/CItemData.h"                 // CItemData::GetRecord
#include "client/Data/RefShopLookups.h"            // g_GlobalDataManager (the item records)

// ---------------------------------------------------------------------------------------------
// The effect tables (file-scope objects of GlobalEffectManager.cpp, in address order). Only the
// tables the ported members touch are defined here; the rest of the block (the hit-count texture
// arrays 0x0110AB38..0x0110AB40, the two skill name registries 0x0110AB28 / 0x0110AB2C) belongs to
// the unported readers.

typedef LVector<SItemTypeNumberRecord>::Type     ItemTypeNumberRecords;
typedef LVector<SItemOptionVariantRecord>::Type  ItemOptionVariantRecords;

// 0x0110AB30: the line of skilleffect.txt being read (-1 outside LoadSkillEffectTables); the
// assert message shows it.
static int s_nSkillEffectLine;
// 0x0110AB34: the character effect record used when neither the object nor its original object
// has one (FindCharLodData); 0 = none. Set by the characterInfo reader (unported).
static DWORD s_dwDefaultCharLodId;
// 0x0110AB94: the character effect records ("#section characterInfo") by ref object id.
static LHashMap<DWORD, SCharLodData*>::Type s_mapCharLodData;
// 0x0110ABBC: the same records in reading order; this list owns them.
static LList<SCharLodData*>::Type s_listCharLodData;
// 0x0110ABE0: effect names to effect ids (the skill-effect readers).
static LHashMap<LWString, DWORD>::Type s_mapEffectIdByName;
// 0x0110AC08: a DWORD -> DWORD table of the skill-effect readers (role not recovered).
static LHashMap<DWORD, DWORD>::Type s_mapSkillEffectLink;
// 0x0110AC30: the skill effect definitions by effect id; this table owns them.
static LHashMap<DWORD, SSkillEffectDef*>::Type s_mapSkillEffectDef;
// 0x0110AC58: the skill lights by name (the original's name, from its assert text).
static LHashMap<LWString, SSkillLight*>::Type g_sSkillLightMap;
// 0x0110AC80: the option number of each weapon / shield (resinfo\itemoption.txt).
static LMap<DWORD, DWORD>::Type s_mapItemOption;
// 0x0110AC8C: the rows of each type number (resinfo\itemtypenumber.txt); owns the vectors.
static LMap<DWORD, ItemTypeNumberRecords*>::Type s_mapItemTypeNumber;
// 0x0110AC98: the option variant rows of each weapon / shield, the items sharing an
// OrgObjCodeName pointing at the same vector.
static LMap<DWORD, ItemOptionVariantRecords*>::Type s_mapItemOptionVariant;
// 0x0110ACA4: the same vectors once each, under the item of their row; owns the vectors.
static LMap<DWORD, ItemOptionVariantRecords*>::Type s_mapItemOptionVariantOwned;

// 0x00EC7550: the name of the effect being read (written by the unported readers; the assert
// message shows it).
static LWString s_strCurrentEffectName;

CGlobalEffectManager g_GlobalEffectManager;   // 0x0110AF80

// ---------------------------------------------------------------------------------------------
// Foreign functions (unported; free functions of GlobalEffectManager.cpp and its neighbours).

// The skilleffect.txt section readers: one row from *ppLine (the line is rewound to its start).
extern void ReadCharacterEffectRecord(CStringProcessW** ppLine);     // 0xA9AE80
extern void ReadSkillLightRecord(CStringProcessW** ppLine);          // 0xA9BA20
extern void ReadSkillEffectRecord(CStringProcessW** ppLine);         // 0xA9C470
extern void ReadSkillObjectEffectRecord(CStringProcessW** ppLine);   // 0xA9D0F0
extern void ReadEnvironmentEffectRecord(CStringProcessW** ppLine);   // 0xA98F90
// The two skill name registries (0x0110AB28 / 0x0110AB2C): built once / deleted.
extern void InitializeSkillNameRegistries();                         // 0xA9BDF0
extern void DestroyGlobalNameHashMaps();                             // 0xA990F0
// The post-load pass over the skill effect definitions.
extern void FinalizeSkillEffectTables();                             // 0xA95310
// The damage-number textures (0x0110AB38..0x0110AB40).
extern void LoadHitCountResources();                                 // 0xA92F70
extern void ReleaseHitCountResources();                              // 0xA934A0

// ---------------------------------------------------------------------------------------------
// Helpers (inline in the original's loaders).

namespace
{
    typedef LMap<LWString, DWORD>::Type                 ItemIdByName;
    typedef LMap<LWString, LVector<DWORD>::Type>::Type  ItemIdsByOrgName;

    enum ESkillEffectSection
    {
        SECTION_NONE             = 0,
        SECTION_CHARACTER_INFO   = 1,
        SECTION_LIGHT            = 2,
        SECTION_SKILL_ANI_SET    = 3,   // skillaniset / skillaniset2
        SECTION_SKILL_EFFECT_SET = 4,
        SECTION_ENV              = 6
    };

    // A weapon (equipment TypeID3 6) or a shield (equipment TypeID3 4, TypeID4 1 or 2).
    bool IsWeaponOrShield(const SObjectDefinition* pRecord)
    {
        if ( pRecord->IsWeapon() )
            return true;
        return pRecord->IsEquipment() && pRecord->GetTID3() == 4
            && (pRecord->GetTID4() == 1 || pRecord->GetTID4() == 2);
    }

    // Every item by code name; every weapon / shield with an OrgObjCodeName under that name.
    void BuildItemNameIndexes(ItemIdByName& mapIdByName, ItemIdsByOrgName& mapIdsByOrgName)
    {
        LMap<DWORD, CItemData*>::Type* pItems = g_GlobalDataManager.GetItemDataMap();
        for ( LMap<DWORD, CItemData*>::Type::iterator it = pItems->begin(); it != pItems->end(); ++it )
        {
            DWORD dwItemId = it->first;
            CItemData* pItem = it->second;
            mapIdByName.insert(ItemIdByName::value_type(pItem->GetRecord()->strCodeName, dwItemId));
            if ( IsWeaponOrShield(pItem->GetRecord()) && pItem->GetRecord()->strOrgObjCodeName.size() )
                mapIdsByOrgName[pItem->GetRecord()->strOrgObjCodeName].push_back(dwItemId);
        }
    }

    // The value of the item named like each OrgObjCodeName group also goes to the members of the
    // group that have none yet.
    template <class TMap>
    void ShareWithOrgNameGroups(TMap& map, const ItemIdByName& mapIdByName, const ItemIdsByOrgName& mapIdsByOrgName)
    {
        for ( ItemIdsByOrgName::const_iterator itGroup = mapIdsByOrgName.begin(); itGroup != mapIdsByOrgName.end();
              ++itGroup )
        {
            ItemIdByName::const_iterator itName = mapIdByName.find(itGroup->first);
            if ( itName == mapIdByName.end() )
                continue;
            typename TMap::iterator itValue = map.find(itName->second);
            if ( itValue == map.end() )
                continue;
            typename TMap::mapped_type value = itValue->second;
            const LVector<DWORD>::Type& vecMember = itGroup->second;
            for ( LVector<DWORD>::Type::const_iterator itMember = vecMember.begin(); itMember != vecMember.end();
                  ++itMember )
            {
                if ( map.find(*itMember) == map.end() )
                    map.insert(typename TMap::value_type(*itMember, value));
            }
        }
    }

    // The two indexes are emptied (the groups first) before the loader goes on.
    void ClearItemNameIndexes(ItemIdByName& mapIdByName, ItemIdsByOrgName& mapIdsByOrgName)
    {
        for ( ItemIdsByOrgName::iterator itGroup = mapIdsByOrgName.begin(); itGroup != mapIdsByOrgName.end(); ++itGroup )
            itGroup->second.clear();
        mapIdsByOrgName.clear();
        mapIdByName.clear();
    }

    // The text file pszPath of Media.pk2 into a new buffer (nul-terminated); *pnSize = its size.
    // A missing file only asserts (the read then fails on the invalid handle).
    char* ReadMediaTextFile(const char* pszPath, int* pnSize)
    {
        IFileManager* pFM = g_Game.m_pMediaFM;
        HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);
        if ( hFile == INVALID_HANDLE_VALUE )
            GlobalEffectAssert("hf != INVALID_HANDLE_VALUE");
        int nSize = (int)pFM->GetFileSize(hFile, NULL);
        char* pszText = new char[nSize + 1];
        pszText[nSize] = 0;
        DWORD dwRead;
        pFM->Read(hFile, pszText, nSize, &dwRead);
        pFM->Close(hFile);
        *pnSize = nSize;
        return pszText;
    }
}

// ---------------------------------------------------------------------------------------------

// 0xA7B2F0
void GlobalEffectAssert(const char* pszExpression)
{
    // The effect name is a wide string printed with %s (only its first character shows).
    if ( !BSAssertDialog(58, "D:\\vss-od\\Silkroad\\Client\\client\\GlobalEffectManager.cpp", "LINE:%d <%s> <%s>",
                         s_nSkillEffectLine, pszExpression, s_strCurrentEffectName.c_str()) )
        __debugbreak();
}

// 0xA7B330 (the light / skill effect readers): "a,r,g,b" as one ARGB value (the first number in
// the high byte; the other three are cut to a byte each).
DWORD ReadPackedEffectColor(CStringProcessW* pStr)
{
    pStr->SkipBlanks();
    int nFirst = pStr->ReadInt(NULL, true);
    if ( pStr->GetData() != L',' )
        GlobalEffectAssert("pStr->GetData() == ','");
    BYTE bySecond = (BYTE)pStr->ReadInt(NULL, true);
    if ( pStr->GetData() != L',' )
        GlobalEffectAssert("pStr->GetData() == ','");
    BYTE byThird = (BYTE)pStr->ReadInt(NULL, true);
    if ( pStr->GetData() != L',' )
        GlobalEffectAssert("pStr->GetData() == ','");
    BYTE byFourth = (BYTE)pStr->ReadInt(NULL, true);
    return (((((DWORD)nFirst << 8) | bySecond) << 8 | byThird) << 8) | byFourth;
}

// 0xA7F5A0 (the environment / character / skill object effect readers): "none" (vOut zeroed,
// FALSE) or "x,y,z" (TRUE).
BOOL ReadOptionalEffectVector(CStringProcessW* pStr, D3DXVECTOR3* pvOut)
{
    pStr->SkipBlanks();
    if ( pStr->m_nPos < pStr->m_nLen && pStr->m_pszLine[pStr->m_nPos] == L'n' )
    {
        STRING_SEPARATORS_W separators;
        separators.Add(L'\t', 0);
        LWString str;
        pStr->ReadToken(&str, &separators, true, false);
        if ( str.compare(0, str.size(), L"none", 4) != 0
          && !BSAssertDialog(602, "D:\\vss-od\\Silkroad\\Client\\client\\GlobalEffectManager.cpp", "str == L\"none\"") )
            __debugbreak();
        pvOut->x = 0.0f;
        pvOut->y = 0.0f;
        pvOut->z = 0.0f;
        return FALSE;
    }
    pvOut->x = pStr->ReadFloat(NULL, true);
    if ( pStr->GetData() != L',' )
        GlobalEffectAssert("pStr->GetData() == ','");
    pvOut->y = pStr->ReadFloat(NULL, true);
    if ( pStr->GetData() != L',' )
        GlobalEffectAssert("pStr->GetData() == ','");
    pvOut->z = pStr->ReadFloat(NULL, true);
    return TRUE;
}

// 0xA9F220.The two values are stored after the containers are built (in the body).
CGlobalEffectManager::CGlobalEffectManager()
{
    m_bAniSet2 = false;
    m_fValue = -2.0f;
}

// 0xA9EA70
CGlobalEffectManager::~CGlobalEffectManager()
{
    m_setID.clear();
}

// 0xA9EB60
void CGlobalEffectManager::LoadSkillEffectTables()
{
    InitializeSkillNameRegistries();

    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), "%stextdata\\skilleffect.txt", g_Game.m_settings.strMediaPath.c_str());
    IFileManager* pFM = g_Game.m_pMediaFM;
    HANDLE hFile = pFM->Open(szPath, GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE )
        GlobalEffectAssert("hf != INVALID_HANDLE_VALUE");
    int nChars = (int)(pFM->GetFileSize(hFile, NULL) >> 1);
    wchar_t* pwszText = new wchar_t[nChars + 1];
    pwszText[nChars] = 0;
    DWORD dwRead;
    pFM->Read(hFile, pwszText, nChars * sizeof(wchar_t), &dwRead);
    pFM->Close(hFile);
    pwszText[nChars] = 0;

    // UTF-16 after the byte order mark; tab-separated columns.
    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pwszText + 1, nChars - 1);
    LWString strToken;
    STRING_SEPARATORS_W separators;
    separators.Add(L'\t', 0);

    int nSection = SECTION_NONE;
    CStringProcessW* pLine = reader.NextNonEmptyLine();
    while ( pLine )
    {
        s_nSkillEffectLine = reader.m_nLine;
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( strToken == L"#section" )
        {
            pLine->ReadToken(&strToken, &separators, true, false);
            if ( strToken == L"characterInfo" )
                nSection = SECTION_CHARACTER_INFO;
            else if ( strToken == L"light" )
                nSection = SECTION_LIGHT;
            else if ( strToken == L"skillaniset" )
            {
                m_bAniSet2 = false;
                nSection = SECTION_SKILL_ANI_SET;
            }
            else if ( strToken == L"skillaniset2" )
            {
                m_bAniSet2 = true;
                nSection = SECTION_SKILL_ANI_SET;
            }
            else if ( strToken == L"skilleffectset" )
                nSection = SECTION_SKILL_EFFECT_SET;
            else if ( strToken == L"env" )
                nSection = SECTION_ENV;
        }
        else
        {
            // A row of the current section: the reader starts at the first column again.
            pLine->m_nPos = 0;
            switch ( nSection )
            {
            case SECTION_CHARACTER_INFO:
                ReadCharacterEffectRecord(&pLine);
                break;
            case SECTION_LIGHT:
                ReadSkillLightRecord(&pLine);
                break;
            case SECTION_SKILL_ANI_SET:
                ReadSkillEffectRecord(&pLine);
                break;
            case SECTION_SKILL_EFFECT_SET:
                ReadSkillObjectEffectRecord(&pLine);
                break;
            case SECTION_ENV:
                ReadEnvironmentEffectRecord(&pLine);
                break;
            }
        }
        pLine = reader.NextNonEmptyLine();
    }
    delete[] pwszText;

    FinalizeSkillEffectTables();
    LoadHitCountResources();
    s_strCurrentEffectName.erase();
    s_nSkillEffectLine = -1;
}

// 0xA9F2E0
void CGlobalEffectManager::LoadItemOptionAndTypeNumberTables()
{
    ItemIdByName mapIdByName;
    ItemIdsByOrgName mapIdsByOrgName;
    BuildItemNameIndexes(mapIdByName, mapIdsByOrgName);

    // itemoption.txt: <item code name> <option number>.
    int nSize;
    char* pszText = ReadMediaTextFile("resinfo\\itemoption.txt", &nSize);
    CStringLineReader reader(TRUE, TRUE);
    reader.Attach(pszText, nSize);
    STRING_SEPARATORS separators;
    separators.Add('\t', 0);
    LString strToken;
    while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        ItemIdByName::iterator itName = mapIdByName.find(MultiToLWString(strToken));
        pLine->ReadToken(&strToken, &separators, true, false);
        DWORD dwOption = (DWORD)atol(strToken.c_str());
        if ( itName != mapIdByName.end() )
            s_mapItemOption.insert(LMap<DWORD, DWORD>::Type::value_type(itName->second, dwOption));
    }
    ShareWithOrgNameGroups(s_mapItemOption, mapIdByName, mapIdsByOrgName);
    ClearItemNameIndexes(mapIdByName, mapIdsByOrgName);
    delete[] pszText;

    // itemtypenumber.txt: <type number> and the record columns; the rows of a number are appended
    // to its vector. The record is not reset between rows (a float column without its commas keeps
    // the previous row's values).
    pszText = ReadMediaTextFile("resinfo\\itemtypenumber.txt", &nSize);
    CStringLineReader typeReader(TRUE, TRUE);
    typeReader.Attach(pszText, nSize);
    SItemTypeNumberRecord record;
    while ( CStringProcess* pLine = typeReader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        DWORD dwTypeNumber = (DWORD)atol(strToken.c_str());
        ItemTypeNumberRecords* pRecords;
        LMap<DWORD, ItemTypeNumberRecords*>::Type::iterator it = s_mapItemTypeNumber.find(dwTypeNumber);
        if ( it == s_mapItemTypeNumber.end() )
        {
            pRecords = new ItemTypeNumberRecords;
            s_mapItemTypeNumber.insert(LMap<DWORD, ItemTypeNumberRecords*>::Type::value_type(dwTypeNumber, pRecords));
        }
        else
        {
            pRecords = it->second;
        }

        pLine->ReadToken(&strToken, &separators, true, false);
        record.byColumn2 = (BYTE)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        ParseFloatPair(strToken.c_str(), record.afColumn3);
        pLine->ReadToken(&strToken, &separators, true, false);
        record.strColumn4.assign(strToken, 0, LString::npos);
        pLine->ReadToken(&strToken, &separators, true, false);
        record.byColumn5 = (BYTE)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        record.byColumn6 = (BYTE)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        ParseFloatTriple(strToken.c_str(), record.afColumn7);
        pLine->ReadToken(&strToken, &separators, true, false);
        ParseFloatTriple(strToken.c_str(), record.afColumn8);
        pLine->ReadToken(&strToken, &separators, true, false);
        record.dwColumn9 = (DWORD)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        record.bColumn10 = atol(strToken.c_str()) != 0;
        pRecords->push_back(record);
    }
    delete[] pszText;
}

// 0xAA0270
void CGlobalEffectManager::LoadItemOptionVariantTable(const char* pszPath)
{
    typedef LMap<DWORD, ItemOptionVariantRecords*>::Type VariantMap;

    ItemIdByName mapIdByName;
    ItemIdsByOrgName mapIdsByOrgName;
    BuildItemNameIndexes(mapIdByName, mapIdsByOrgName);

    // <item code name> <column 2> <percent> <column 4> <x,y,z> [<column 6> [<column 7>]]; a row of
    // an unknown item is skipped.
    int nSize;
    char* pszText = ReadMediaTextFile(pszPath, &nSize);
    CStringLineReader reader(TRUE, TRUE);
    reader.Attach(pszText, nSize);
    STRING_SEPARATORS separators;
    separators.Add('\t', 0);
    LString strToken;
    SItemOptionVariantRecord record;
    record.fColumn3Percent = 1.0f;
    record.byColumn6 = 0;
    record.chColumn7 = -1;
    while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        ItemIdByName::iterator itName = mapIdByName.find(MultiToLWString(strToken));
        if ( itName == mapIdByName.end() )
            continue;

        DWORD dwItemId = itName->second;
        ItemOptionVariantRecords* pRecords;
        VariantMap::iterator it = s_mapItemOptionVariant.find(dwItemId);
        if ( it == s_mapItemOptionVariant.end() )
        {
            pRecords = new ItemOptionVariantRecords;
            s_mapItemOptionVariant.insert(VariantMap::value_type(dwItemId, pRecords));
            s_mapItemOptionVariantOwned.insert(VariantMap::value_type(dwItemId, pRecords));
        }
        else
        {
            pRecords = it->second;
        }

        pLine->ReadToken(&strToken, &separators, true, false);
        record.strColumn2.assign(strToken, 0, LString::npos);
        pLine->ReadToken(&strToken, &separators, true, false);
        record.fColumn3Percent = (float)((double)atol(strToken.c_str()) / 100.0);
        pLine->ReadToken(&strToken, &separators, true, false);
        record.strColumn4.assign(strToken, 0, LString::npos);
        record.afColumn5[0] = 0.0f;
        record.afColumn5[1] = 0.0f;
        record.afColumn5[2] = 0.0f;
        pLine->ReadToken(&strToken, &separators, true, false);
        ParseFloatTriple(strToken.c_str(), record.afColumn5);
        if ( pLine->ReadToken(&strToken, &separators, true, false) && strToken.size() )
            record.byColumn6 = (BYTE)atol(strToken.c_str());
        else
            record.byColumn6 = 0;
        if ( pLine->ReadToken(&strToken, &separators, true, false) && strToken.size() )
            record.chColumn7 = (char)atol(strToken.c_str());
        else
            record.chColumn7 = -1;
        pRecords->push_back(record);
    }
    ShareWithOrgNameGroups(s_mapItemOptionVariant, mapIdByName, mapIdsByOrgName);
    ClearItemNameIndexes(mapIdByName, mapIdsByOrgName);
    // BUG(CL-1409): the text buffer is never freed (LoadItemOptionAndTypeNumberTables frees its own).
}

// 0xA95D30
SCharLodData* CGlobalEffectManager::FindCharLodData(DWORD dwRefObjId, const SObjectDefinition* pFallback)
{
    DWORD dwKey = dwRefObjId;
    for ( ;; )
    {
        LHashMap<DWORD, SCharLodData*>::Type::iterator it = s_mapCharLodData.find(dwKey);
        if ( it != s_mapCharLodData.end() )
            return it->second;
        if ( pFallback )
        {
            dwKey = pFallback->dwOrgObjID;
            pFallback = NULL;
        }
        else
        {
            // BUG(CL-1408): a default id without a record makes this loop forever.
            if ( !s_dwDefaultCharLodId )
                return NULL;
            dwKey = s_dwDefaultCharLodId;
        }
    }
}

// 0xA95A70
void CGlobalEffectManager::ClearItemOptionTables()
{
    s_mapItemOption.clear();
    for ( LMap<DWORD, ItemTypeNumberRecords*>::Type::iterator it = s_mapItemTypeNumber.begin();
          it != s_mapItemTypeNumber.end(); ++it )
    {
        delete it->second;
    }
    s_mapItemTypeNumber.clear();
}

// 0xA95BB0
void CGlobalEffectManager::ClearItemOptionVariantTables()
{
    for ( LMap<DWORD, ItemOptionVariantRecords*>::Type::iterator it = s_mapItemOptionVariantOwned.begin();
          it != s_mapItemOptionVariantOwned.end(); ++it )
    {
        it->second->clear();
        delete it->second;
    }
    // The owning map keeps its (now dangling) entries; only the lookup map is emptied.
    s_mapItemOptionVariant.clear();
}

// 0xA991C0
void CGlobalEffectManager::ClearSkillEffectTables()
{
    for ( LHashMap<DWORD, SSkillEffectDef*>::Type::iterator it = s_mapSkillEffectDef.begin();
          it != s_mapSkillEffectDef.end(); ++it )
    {
        SSkillEffectDef* pDef = it->second;
        if ( pDef->pTextureName && pDef->pTexture )
            ReleaseParticleTextureNow(*pDef->pTextureName);
        for ( int nPhase = 0; nPhase < SSkillEffectDef::PHASE_COUNT; ++nPhase )
        {
            LVector<SSkillEffectPhaseGroup*>::Type* pGroups = pDef->apPhaseGroups[nPhase];
            if ( !pGroups )
                continue;
            for ( LVector<SSkillEffectPhaseGroup*>::Type::iterator itGroup = pGroups->begin();
                  itGroup != pGroups->end(); ++itGroup )
            {
                delete *itGroup;
            }
            delete pGroups;
            pDef->apPhaseGroups[nPhase] = NULL;
        }
        delete pDef;
    }
    s_mapSkillEffectDef.clear();
    s_mapSkillEffectLink.clear();
    s_mapEffectIdByName.clear();

    for ( LList<SCharLodData*>::Type::iterator it = s_listCharLodData.begin(); it != s_listCharLodData.end(); ++it )
        delete *it;
    s_listCharLodData.clear();
    s_mapCharLodData.clear();

    for ( LHashMap<LWString, SSkillLight*>::Type::iterator it = g_sSkillLightMap.begin(); it != g_sSkillLightMap.end();
          ++it )
    {
        delete it->second;
    }
    g_sSkillLightMap.clear();

    ReleaseHitCountResources();
    DestroyGlobalNameHashMaps();
}
