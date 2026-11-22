#include "NavMesh_new/MapLoader.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/StringCheck.h"             // CStringLineReader, CStringProcess
#include "GFXFileManager/GFXFileManager.h"
#include "GFXFileManager/JArchiveFm.h"

static const char s_szMapLoaderFile[] =
    "D:\\WORK2005\\Source\\JMX_Library\\NavMesh_new\\MapLoader.cpp";

CMapLoader* g_pMapLoader = NULL;

namespace
{

// The whole file into a new buffer (bTerminate: one byte more, set to 0); the position is set
// to the start first. The caller deletes the buffer.
char* ReadWholeFile(IGFXFileManager* pFileManager, HANDLE hFile, int* pnSize, bool bTerminate)
{
    int nSize = (int)pFileManager->GetFileSize(hFile, NULL);
    char* pBuffer;
    if (bTerminate)
    {
        pBuffer = (char*)::operator new(nSize + 1);
        pBuffer[nSize] = 0;
    }
    else
    {
        pBuffer = (char*)::operator new(nSize);
    }
    pFileManager->Seek(hFile, 0, FILE_BEGIN);
    DWORD dwRead;
    pFileManager->Read(hFile, pBuffer, nSize, &dwRead);
    *pnSize = nSize;
    return pBuffer;
}

// sub_989A60(reader, 1, 1) on the text after the 12-byte header of an .ifo file.
void AttachIfoText(CStringLineReader* pReader, char* pBuffer, int nSize)
{
    pReader->m_bSingleBreaks = TRUE;
    pReader->m_bSkipBlanks = TRUE;
    pReader->Attach(pBuffer + 12, nSize - 12);
}

// The separator set of the quoted names.
void InitQuoteSeparators(STRING_SEPARATORS* pSeparators)
{
    pSeparators->nCount = 0;
    pSeparators->chLast = 0;
    StringSeparators_Add(pSeparators, '"');
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The file headers (chunk 61)

namespace
{

// The 12-byte signature as one value (the single 12-byte read of the binary).
struct SFileSignature
{
    char    sz[12];
};

}  // namespace

// sub_9B27E0
CJArchiveFm& operator>>(CJArchiveFm& ar, SNavResHeader& header)
{
    ar.ReadValue(*reinterpret_cast<SFileSignature*>(header.szSignature));
    for (int i = 0; i < 13; ++i)
        ar.ReadValue(header.adwValue[i]);
    return ar;
}

// sub_9B29E0
CJArchiveFm& operator>>(CJArchiveFm& ar, SNavCpdHeader& header)
{
    ar.ReadValue(*reinterpret_cast<SFileSignature*>(header.szSignature));
    for (int i = 0; i < 7; ++i)
        ar.ReadValue(header.adwValue[i]);
    return ar;
}

// ---------------------------------------------------------------------------------------------
// CNavObjMeshCache

// sub_9ABFD0
CNavObjMeshCache::CNavObjMeshCache()
{
    m_nMaxUnused = 1024;
    m_pfnLoad = NULL;
    m_pfnUnload = NULL;
    m_pOwner = NULL;
}

CRTNavMesh* CNavObjMeshCache::Acquire(const std::string* pstrName)
{
    EntryMap::iterator it = m_mapMesh.find(*pstrName);
    if (it == m_mapMesh.end())
    {
        // The entry is built on the stack (nRef 1, the iterator cleared; the original leaves
        // pMesh to the load callback) and only inserted when the load succeeds.
        Entry entry;
        entry.nRef = 1;
        entry.pMesh = NULL;
        entry.itUnused = std::list<const std::string*>::iterator();
        if (!(m_pOwner->*m_pfnLoad)(pstrName, &entry.pMesh))
            return NULL;
        m_mapMesh.insert(EntryMap::value_type(*pstrName, entry));
        return entry.pMesh;
    }
    Entry& entry = it->second;
    if (!entry.nRef)
        m_listUnused.erase(entry.itUnused);
    ++entry.nRef;
    return entry.pMesh;
}

int CNavObjMeshCache::Release(const std::string* pstrName)
{
    EntryMap::iterator it = m_mapMesh.find(*pstrName);
    Entry& entry = it->second;
    if (m_nMaxUnused)
    {
        if (entry.nRef == 1)
        {
            // The list keeps the address of the key in the map.
            entry.itUnused = m_listUnused.insert(m_listUnused.end(), &it->first);
            while (m_listUnused.size() >= m_nMaxUnused)
            {
                std::list<const std::string*>::iterator itOldest = m_listUnused.begin();
                EntryMap::iterator itMesh = m_mapMesh.find(**itOldest);
                (m_pOwner->*m_pfnUnload)(itMesh->second.pMesh);
                m_mapMesh.erase(itMesh);
                m_listUnused.erase(itOldest);
            }
        }
        return --entry.nRef;
    }
    if (entry.nRef == 1)
    {
        (m_pOwner->*m_pfnUnload)(entry.pMesh);
        m_mapMesh.erase(it);
        return 0;
    }
    return --entry.nRef;
}

void CNavObjMeshCache::FlushUnused()
{
    while (m_listUnused.size())
    {
        const std::string* pstrName = m_listUnused.front();
        EntryMap::iterator it = m_mapMesh.find(*pstrName);
        (m_pOwner->*m_pfnUnload)(it->second.pMesh);
        m_mapMesh.erase(it);
        m_listUnused.pop_front();
    }
}

// ---------------------------------------------------------------------------------------------
// CMapLoader: the files of Initialize

void CMapLoader::LoadMapInfo(CJArchiveFm* pArchive)
{
    if (pArchive->m_hFile == INVALID_HANDLE_VALUE)
    {
        if (!BSAssertDialog(43, s_szMapLoaderFile, "ar.IsOpen()"))
            DebugBreak();
        if (pArchive->m_hFile == INVALID_HANDLE_VALUE)
            return;
    }
    // The file header ("JMXV" and the version) is read over a preset copy and not checked.
    DWORD adwHeader[3];
    adwHeader[0] = 0x56584D4A;
    adwHeader[1] = 0;
    adwHeader[2] = 0;
    pArchive->Read((char*)adwHeader, sizeof(adwHeader));
    pArchive->Read((char*)&m_MapInfo, sizeof(m_MapInfo));
    pArchive->Read((char*)m_abRegionBit, sizeof(m_abRegionBit));
}

void CMapLoader::LoadObjectInfo(HANDLE hSrc)
{
    if (hSrc == INVALID_HANDLE_VALUE
        && !BSAssertDialog(56, s_szMapLoaderFile, "hSrc(%s) != INVALID_HANDLE_VALUE", "ObjInfo"))
    {
        DebugBreak();
    }
    int nSize;
    char* pBuffer = ReadWholeFile(m_pFileManager, hSrc, &nSize, true);
    CStringLineReader reader;
    std::string strToken;
    STRING_SEPARATORS separators;
    InitQuoteSeparators(&separators);
    AttachIfoText(&reader, pBuffer, nSize);
    reader.NextNonEmptyLine()->ReadInt();       // the count (not used)
    for (CStringProcess* pLine = reader.NextNonEmptyLine(); pLine;
         pLine = reader.NextNonEmptyLine())
    {
        pLine->ReadInt();
        DWORD dwID = 0;
        sscanf_s(pLine->m_pszLine + pLine->m_nPos, "%x", &dwID);
        pLine->SkipPast('"');
        pLine->ReadToken(&strToken, &separators);
        SObjInfo info;
        info.dwID = dwID;
        info.strName.assign(strToken.c_str());
        m_vecObjInfo.push_back(info);
    }
    ::operator delete(pBuffer);
}

void CMapLoader::LoadObjectExtInfo(HANDLE hSrc)
{
    if (hSrc == INVALID_HANDLE_VALUE
        && !BSAssertDialog(101, s_szMapLoaderFile, "hSrc(%s) != INVALID_HANDLE_VALUE",
                           "ObjExtInfo"))
    {
        DebugBreak();
    }
    int nSize;
    char* pBuffer = ReadWholeFile(m_pFileManager, hSrc, &nSize, true);
    CStringLineReader reader;
    std::string strToken;
    STRING_SEPARATORS separators;
    InitQuoteSeparators(&separators);
    AttachIfoText(&reader, pBuffer, nSize);
    int nObjSize = reader.NextNonEmptyLine()->ReadInt();
    for (CStringProcess* pLine = reader.NextNonEmptyLine(); pLine;
         pLine = reader.NextNonEmptyLine())
    {
        DWORD dwID = 0;
        sscanf_s(pLine->m_pszLine + pLine->m_nPos, "%x", &dwID);
        SObjExtInfo info;
        pLine->SkipPast('"');
        pLine->ReadToken(&strToken, &separators);
        info.strName1.assign(strToken.c_str());
        pLine->SkipPast('"');
        pLine->SkipPast('"');
        pLine->ReadToken(&strToken, &separators);
        info.strName2.assign(strToken.c_str());
        SObjExtInfo& rInfo = m_sObjExtInfo[dwID];
        rInfo.strName1.assign(info.strName1, 0, std::string::npos);
        rInfo.strName2.assign(info.strName2, 0, std::string::npos);
    }
    if ((size_t)nObjSize != m_sObjExtInfo.size()
        && !BSAssertDialog(141, s_szMapLoaderFile, "lnObjSize == m_sObjExtInfo.size()"))
    {
        DebugBreak();
    }
    ::operator delete(pBuffer);
}

void CMapLoader::LoadTile2D(IGFXFileManager* pFileManager, HANDLE hSrc)
{
    if (hSrc == INVALID_HANDLE_VALUE
        && !BSAssertDialog(265, s_szMapLoaderFile, "h != INVALID_HANDLE_VALUE"))
    {
        DebugBreak();
    }
    int nSize;
    char* pBuffer = ReadWholeFile(pFileManager, hSrc, &nSize, false);
    CStringLineReader reader;
    std::string strToken;
    STRING_SEPARATORS separators;
    InitQuoteSeparators(&separators);
    AttachIfoText(&reader, pBuffer, nSize);
    reader.NextNonEmptyLine()->ReadInt();       // the count (not used)
    // The path is built for every tile and never used.
    std::string strPath;
    for (CStringProcess* pLine = reader.NextNonEmptyLine(); pLine;
         pLine = reader.NextNonEmptyLine())
    {
        pLine->ReadInt();
        DWORD dwID = 0;
        sscanf_s(pLine->m_pszLine + pLine->m_nPos, "%x", &dwID);
        pLine->SkipPast('"');
        pLine->ReadToken(&strToken, &separators);
        if (pLine->GetData() != '"'
            && !BSAssertDialog(299, s_szMapLoaderFile, "pStr->GetData() == '\"'"))
        {
            DebugBreak();
        }
        pLine->SkipPast('"');
        pLine->ReadToken(&strToken, &separators);
        STile2DInfo info;
        info.dwID = dwID;
        info.strName.assign(strToken.c_str());
        _strlwr_s(&info.strName[0], info.strName.size() + 1);
        m_vecTile2D.push_back(info);
        strPath.assign("tile2d\\", 7);
        strPath.append(strToken.c_str());
    }
    ::operator delete(pBuffer);
}

// ---------------------------------------------------------------------------------------------
// CMapLoader: the direction table

BOOL CMapLoader::InitDirectionTable()
{
    for (int i = 0; i < 256; ++i)
    {
        float fAngle = (float)((double)i * 0.02454360015690327);
        m_afDir[i][0] = (float)cos((double)fAngle);
        m_afDir[i][1] = (float)-sin((double)fAngle);
    }
    return TRUE;
}

void CMapLoader::GetDirection(BYTE byIndex, float* pOut)
{
    ((DWORD*)pOut)[0] = ((const DWORD*)m_afDir[byIndex])[0];
    ((DWORD*)pOut)[1] = ((const DWORD*)m_afDir[byIndex])[1];
}

BYTE CMapLoader::FindDirection(const float* pDir)
{
    // BUG(GS-1971): the index is a BYTE, so "< 256" always holds: a direction that is not in
    // the table loops for ever (the "not found" return is never reached).
    for (BYTE byIndex = 0; byIndex < 256; ++byIndex)
    {
        if (pDir[0] == m_afDir[byIndex][0] && pDir[1] == m_afDir[byIndex][1])
            return byIndex;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// CMapLoader: the regions, the object meshes and the dungeons

BOOL CMapLoader::IsRegionBitSet(WORD wIndex)
{
    return (m_abRegionBit[wIndex >> 3] & (BYTE)(0x80 >> (wIndex & 7))) != 0;
}

BOOL CMapLoader::IsRegionEnabled(WORD wRegionID)
{
    if (wRegionID & 0x8000)
        return FALSE;
    if ((short)LOBYTE(wRegionID) >= m_MapInfo.nWidth || HIBYTE(wRegionID) >= m_MapInfo.nHeight)
        return FALSE;
    return IsRegionBitSet((WORD)((HIBYTE(wRegionID) << 8) + LOBYTE(wRegionID))) != 0;
}

void CMapLoader::FlushUnusedMeshes()
{
    m_ObjMeshCache.FlushUnused();
}

SDungeonInfo* CMapLoader::GetDungeonInfo(WORD wDungeonID)
{
    DungeonInfoMap::iterator it = m_sDungeonInfo.find(wDungeonID);
    if (it == m_sDungeonInfo.end()
        && !BSAssertDialog(642, s_szMapLoaderFile, "it != m_sDungeonInfo.end()"))
    {
        DebugBreak();
    }
    return it->second;
}

SDungeonInfo* CMapLoader::GetDungeonInfo(const std::string* pstrName)
{
    DungeonInfoNameMap::iterator it = m_sDungeonInfoH.find(*pstrName);
    if (it == m_sDungeonInfoH.end()
        && !BSAssertDialog(648, s_szMapLoaderFile, "it != m_sDungeonInfoH.end()"))
    {
        DebugBreak();
    }
    return it->second;
}

// ---------------------------------------------------------------------------------------------

BOOL MakeDirectoryPath(std::string strPath)
{
    char szCurDir[MAX_PATH];
    GetCurrentDirectoryA(MAX_PATH, szCurDir);
    std::string strRest(strPath, 0, std::string::npos);
    while (strRest.size())
    {
        size_t nPos = strRest.find('\\', 0);
        std::string strDir = strRest.substr(0, nPos + 1);
        strRest.assign(strRest.substr(nPos + 1, strRest.size() - nPos), 0, std::string::npos);
        if (!SetCurrentDirectoryA(strDir.c_str()))
        {
            if (!CreateDirectoryA(strDir.c_str(), NULL) || !SetCurrentDirectoryA(strDir.c_str()))
            {
                SetCurrentDirectoryA(szCurDir);
                return FALSE;
            }
        }
    }
    SetCurrentDirectoryA(szCurDir);
    return TRUE;
}
