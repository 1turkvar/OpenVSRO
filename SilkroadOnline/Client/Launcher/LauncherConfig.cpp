#include <windows.h>

#include "Launcher/LauncherConfig.h"

#include <stdlib.h>
#include <string.h>

#include "Launcher/GFXFileManager.h"
#include "Launcher/TextParser.h"

int g_nServiceType;
int g_nLanguage;
LString g_strServiceName("Silkroad");

namespace
{
    struct NAME_VALUE
    {
        const char* pszName;
        int         nValue;
    };

    const NAME_VALUE LANGUAGES[] =
    {
        { "Korean",     0 },
        { "Chinese",    1 },
        { "Taiwan",     2 },
        { "Japan",      3 },
        { "English",    4 },
        { "Vietnam",    5 },
    };

    const NAME_VALUE COUNTRIES[] =
    {
        { "Korea",      SERVICE_KOREA },
        { "Chinese",    SERVICE_CHINESE },
        { "Taiwan",     SERVICE_TAIWAN },
        { "Japan",      SERVICE_JAPAN },
        { "Global",     SERVICE_GLOBAL },
        { "Vietnam",    SERVICE_VIETNAM },
    };

    const char* const SERVICE_NAMES[] =
    {
        "Silkroad",
        "Silkroad_TestIn",
        "Silkroad_TestExt",
    };

    // Every entry is compared (case-sensitive); the last match wins.
    void SetFromTable(const LString& strValue, const NAME_VALUE* pTable, size_t nCount, int& nOut)
    {
        for (size_t i = 0; i < nCount; ++i)
        {
            if (!strcmp(pTable[i].pszName, strValue.c_str()))
                nOut = pTable[i].nValue;
        }
    }

    // Moves the line past the next '"' (stops at a 0 byte or the end of the line).
    void SkipPastQuote(CTextLine* pLine)
    {
        while (pLine->m_nPos < pLine->m_nLength)
        {
            char ch = pLine->m_pszText[pLine->m_nPos];
            if (ch == 0)
                break;
            if (ch == '"')
            {
                if (pLine->m_nPos < pLine->m_nLength)
                    ++pLine->m_nPos;
                break;
            }
            ++pLine->m_nPos;
        }
    }
}

BOOL LoadServiceType(IGFXFileManager* pMedia)
{
    int hFile = pMedia->Open("type.txt", GENERIC_READ, 0);
    if (hFile == -1)
        return FALSE;
    DWORD dwSize = pMedia->GetFileSize(hFile, NULL);
    char* pszText = (char*)operator new(dwSize + 1);
    pszText[dwSize] = 0;
    DWORD dwRead;
    pMedia->Read(hFile, pszText, dwSize, &dwRead);
    pMedia->Close(hFile);

    // Key = "Value"
    CTextParser parser(pszText, (int)dwSize);
    LString strToken;
    TEXT_SEPARATORS separators;
    separators.Add('=', 1);
    separators.Add('"', 0);
    separators.Add(',', 0);
    separators.Add(' ', 0);
    for (CTextLine* pLine = parser.NextLine(); pLine; pLine = parser.NextLine())
    {
        pLine->GetToken(&strToken, &separators, true, false);
        if (!_stricmp("Language", strToken.c_str()))
        {
            SkipPastQuote(pLine);
            pLine->GetToken(&strToken, &separators, true, false);
            SetFromTable(strToken, LANGUAGES, _countof(LANGUAGES), g_nLanguage);
        }
        if (!_stricmp("GameType", strToken.c_str()))
        {
            SkipPastQuote(pLine);
            pLine->GetToken(&strToken, &separators, true, false);
            for (size_t i = 0; i < _countof(SERVICE_NAMES); ++i)
            {
                if (!strcmp(SERVICE_NAMES[i], strToken.c_str()))
                    g_strServiceName.assign(SERVICE_NAMES[i], strlen(SERVICE_NAMES[i]));
            }
        }
        if (!_stricmp("Country", strToken.c_str()))
        {
            SkipPastQuote(pLine);
            pLine->GetToken(&strToken, &separators, true, false);
            SetFromTable(strToken, COUNTRIES, _countof(COUNTRIES), g_nServiceType);
        }
    }

    operator delete(pszText);
    return TRUE;
}
