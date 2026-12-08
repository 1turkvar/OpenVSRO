#include "RefDataParser.h"

#include <stdlib.h>

// 0x10051770
char* RefData_LoadTextFile(const char* pszFile)
{
    HANDLE hFile = CreateFileA(pszFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return NULL;
    DWORD dwSize = GetFileSize(hFile, NULL);
    BYTE* pbyFile = new BYTE[dwSize + 1];
    pbyFile[dwSize] = 0;
    ReadFile(hFile, pbyFile, dwSize, &dwSize, NULL);
    CloseHandle(hFile);
    // El primer carácter UTF-16 es la BOM.
    const WCHAR* pwszText = reinterpret_cast<const WCHAR*>(pbyFile) + 1;
    // BUG(SMCUE-011): con menos de 2 bytes la longitud vale -1 (texto terminado en 0, que se lee
    // más allá del búfer) y, si la conversión da 0 caracteres, el búfer del archivo se pierde.
    int nChars = (int)(dwSize >> 1) - 1;
    int nLen = WideCharToMultiByte(CP_ACP, 0, pwszText, nChars, NULL, 0, NULL, NULL);
    if (nLen == 0)
        return NULL;
    char* pszText = new char[nLen + 1];
    pszText[nLen] = 0;
    WideCharToMultiByte(CP_ACP, 0, pwszText, nChars, pszText, nLen, NULL, NULL);
    delete[] pbyFile;
    return pszText;
}

// 0x10051980
char* RefData_ReadToken(char* pszSrc, char* pszToken)
{
    char ch = *pszSrc;
    if (ch == 0)
        return NULL;
    int nLen = 0;
    while (ch != '\t')
    {
        if (ch == '\r' && pszSrc[1] == '\n')
        {
            pszToken[nLen] = 0;
            return pszSrc[2] != 0 ? pszSrc + 2 : NULL;
        }
        // BUG(SMCUE-010): no se detiene en el 0 final ni en el tamaño del búfer de destino; una
        // última columna sin CRLF hace seguir leyendo y copiando más allá del texto.
        ++pszSrc;
        pszToken[nLen] = ch;
        ch = *pszSrc;
        ++nLen;
    }
    pszToken[nLen] = 0;
    return pszSrc[1] != 0 ? pszSrc + 1 : NULL;
}

// 0x10039350
CRefDataParser::CRefDataParser()
{
    m_pBuffer = NULL;
    m_pToken = new char[REFDATA_PARSER_BUFFER_SIZE];
}

// 0x10039390
CRefDataParser::~CRefDataParser()
{
    Close();
    if (m_pToken)
    {
        delete[] m_pToken;
        m_pToken = NULL;
    }
}

// 0x100393C0
bool CRefDataParser::Open(const char* pszFile)
{
    m_pBuffer = RefData_LoadTextFile(pszFile);
    if (!m_pBuffer)
        return false;
    m_pCursor = m_pBuffer;
    return true;
}

// 0x100393E0
void CRefDataParser::Close()
{
    if (m_pBuffer)
        delete[] m_pBuffer;
}

// 0x100393F0
bool CRefDataParser::Next()
{
    if (!m_pBuffer || !m_pCursor)
        return false;
    m_pCursor = RefData_ReadToken(m_pCursor, m_pToken);
    return true;
}

// 0x10039410
const char* CRefDataParser::GetString(bool* pbOk)
{
    if (!Next())
    {
        *pbOk = false;
        return "";
    }
    *pbOk = true;
    return m_pToken;
}

// 0x10039430
int CRefDataParser::GetInt(bool* pbOk)
{
    if (!Next())
    {
        *pbOk = false;
        return 0;
    }
    *pbOk = true;
    return atol(m_pToken);
}

// 0x10039460
__int64 CRefDataParser::GetInt64(bool* pbOk)
{
    if (!Next())
    {
        *pbOk = false;
        return 0;
    }
    *pbOk = true;
    return _atoi64(m_pToken);
}

// 0x10039490
float CRefDataParser::GetFloat(bool* pbOk)
{
    if (!Next())
    {
        *pbOk = false;
        return 0.0f;
    }
    *pbOk = true;
    return (float)atof(m_pToken);
}
