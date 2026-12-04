#include "GFXFileManager/JArchiveFm.h"          // CJArchiveFm (winsock2.h before windows.h)
#include "Landscape/MapEngine/SEnvironmentRecord.h"

namespace
{
    // Writing: a DWORD length (lstrlenA), then the characters.
    void WriteText(CJArchiveFm& ar, const char* pszText)
    {
        int nLength = lstrlenA(pszText);
        ar.Write(reinterpret_cast<const char*>(&nLength), sizeof(nLength));
        ar.Write(pszText, nLength);
    }
}

// 0xA1B650
void SEnvironmentRecord::Serialize(CJArchiveFm& ar, DWORD dwVersion)
{
    if ( ar.m_bWrite )
    {
        WriteText(ar, strName.c_str());
        WriteText(ar, achText1C);
        WriteText(ar, achText44);
        trackV088.Serialize(ar);
        trackV0BC.Serialize(ar);
        trackV0F0.Serialize(ar);
        trackV124.Serialize(ar);
        trackV158.Serialize(ar);
        trackV18C.Serialize(ar);
        trackV1C0.Serialize(ar);
        trackS25C.Serialize(ar);
        trackS288.Serialize(ar);
        trackV2B4.Serialize(ar);
        trackS2E8.Serialize(ar);
        trackS314.Serialize(ar);
        trackS340.Serialize(ar);
        trackV1F4.Serialize(ar);
        trackV228.Serialize(ar);
        trackS36C.Serialize(ar);
        return;
    }

    // The default keys of the tracks older files lack.
    const float avOne[3]  = { 1.0f, 1.0f, 1.0f };
    const float avZero[3] = { 0.0f, 0.0f, 0.0f };
    const float fOne = 1.0f;

    ar.ReadString(strName);     // the out-of-line copy 0xA09210
    // BUG(CL-1069): the lengths are not checked against the 40-character texts, and the second text is
    // not terminated.
    UINT nLength;
    ar.ReadValue(nLength);
    ar.Read(achText1C, nLength);
    achText1C[nLength] = 0;
    ar.ReadValue(nLength);
    ar.Read(achText44, nLength);

    trackV088.Serialize(ar);
    trackV0BC.Serialize(ar);
    trackV0F0.Serialize(ar);
    trackV124.Serialize(ar);
    trackV158.Serialize(ar);
    trackV18C.Serialize(ar);
    if ( dwVersion < VERSION_1003 )
    {
        trackV1C0.InsertKey(0.0f, avZero);
        trackV1C0.InsertKey(1.0f, avZero);
    }
    else
    {
        trackV1C0.Serialize(ar);
    }
    trackS25C.Serialize(ar);
    trackS288.Serialize(ar);
    trackV2B4.Serialize(ar);
    trackS2E8.Serialize(ar);
    trackS314.Serialize(ar);
    if ( dwVersion < VERSION_1001 )
    {
        trackS340.InsertKey(0.0f, &fOne);
        trackS340.InsertKey(1.0f, &fOne);
    }
    else
    {
        trackS340.Serialize(ar);
    }
    if ( dwVersion >= VERSION_1002 )
    {
        trackV1F4.Serialize(ar);
        trackV228.Serialize(ar);
        trackS36C.Serialize(ar);
        return;
    }
    trackV1F4.InsertKey(0.0f, avOne);
    trackV1F4.InsertKey(1.0f, avOne);
    trackV228.InsertKey(0.0f, avOne);
    trackV228.InsertKey(1.0f, avOne);
    trackS36C.InsertKey(0.0f, &fOne);
    trackS36C.InsertKey(1.0f, &fOne);
}
