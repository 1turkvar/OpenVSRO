#include "SR_GameServer/GItem.h"

#include <string.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/LogBuilder.h"

// The texts of an item for the logs (LogBuilder): GItem_GetText (sub_4909F0) and
// GItem_AppendText (sub_491BD0). The magic parameters are named by the parameter code of their
// option descriptor (a multi-character constant: 'str' is 0x737472).

namespace
{

// The argument of the text of a magic parameter.
enum
{
    MAGTEXT_VALUE,              // the high DWORD of the parameter
    MAGTEXT_VALUE_MINUS_1,      // the high DWORD - 1
    MAGTEXT_VALUE_OR_MLEVEL,    // the high DWORD, the MLevel of the option when it is 0
    MAGTEXT_DESC10,             // the DWORD +0x10 of the descriptor
    MAGTEXT_DESC14_VALUE,       // the DWORD +0x14 of the descriptor, then the high DWORD
    MAGTEXT_NONE,
};

struct ITEM_MAGTEXT
{
    DWORD       dwCode;
    const char* pszFormat;
    BYTE        byArg;          // MAGTEXT_*
    BYTE        bCheck;         // a failed format is asserted
};

// sub_4909F0 (StringCchPrintfA results not checked).
const ITEM_MAGTEXT s_aGetText[] =
{
    { 0x7265696E, "reinforce +%d%%",        MAGTEXT_DESC10,             0 },    // 'rein'
    { 0x73747261, "AVT str +%d",            MAGTEXT_VALUE,              0 },    // 'stra'
    { 0x7374726A, "3job str +%d",           MAGTEXT_VALUE,              0 },    // 'strj'
    { 0x6E726570, "unreparable",            MAGTEXT_NONE,               0 },    // 'nrep'
    { 0x6D707267, "AVT mprg +%d%%",         MAGTEXT_VALUE,              0 },    // 'mprg'
    { 0x6D646961, "AVT mdia +%d%%",         MAGTEXT_VALUE,              0 },    // 'mdia'
    { 0x696E746A, "3job int +%d",           MAGTEXT_VALUE,              0 },    // 'intj'
    { 0x6C756361, "AVT luck +%d%%",         MAGTEXT_VALUE,              0 },    // 'luca'
    { 0x696E7461, "AVT int +%d",            MAGTEXT_VALUE,              0 },    // 'inta'
    { 0x68707267, "AVT hprg +%d%%",         MAGTEXT_VALUE,              0 },    // 'hprg'
    { 0x64727561, "AVT drua +%d%%",         MAGTEXT_VALUE,              0 },    // 'drua'
    { 0x00737472, "str +%d",                MAGTEXT_VALUE_OR_MLEVEL,    0 },    // 'str'
    { 0x64617261, "AVT dara +%d%%",         MAGTEXT_VALUE,              0 },    // 'dara'
    { 0x006D7061, "AVT mp +%d",             MAGTEXT_VALUE,              0 },    // 'mpa'
    { 0x00696E74, "int +%d",                MAGTEXT_VALUE_OR_MLEVEL,    0 },    // 'int'
    { 0x00687261, "AVT hr +%d%%",           MAGTEXT_VALUE,              0 },    // 'hra'
    { 0x00657261, "AVT er +%d%%",           MAGTEXT_VALUE,              0 },    // 'era'
    { 0x00687061, "AVT hp +%d",             MAGTEXT_VALUE,              0 },    // 'hpa'
    { 0x64757261, "dec-dura %d%%",          MAGTEXT_VALUE,              0 },    // 'dura'
    { 0x00726570, "rep: %d",                MAGTEXT_VALUE_MINUS_1,      0 },    // 'rep'
    { 0x61737472, "astr +%d",               MAGTEXT_VALUE,              0 },    // 'astr'
    { 0x61746861, "atha: %d",               MAGTEXT_VALUE,              0 },    // 'atha'
    { 0x00637269, "critical +%d",           MAGTEXT_VALUE,              0 },    // 'cri'
    { 0x00007A62, "anti-zombie +%d%%",      MAGTEXT_VALUE,              0 },    // 'zb'
    { 0x00617065, "ape: %d",                MAGTEXT_VALUE,              0 },    // 'ape'
    { 0x00627269, "block rate +%d",         MAGTEXT_VALUE,              0 },    // 'bri'
    { 0x00007073, "anti-toxin +%d%%",       MAGTEXT_VALUE,              0 },    // 'ps'
    { 0x00006870, "hp +%d%%",               MAGTEXT_VALUE,              0 },    // 'hp'
    { 0x00006872, "hr +%d%%",               MAGTEXT_VALUE,              0 },    // 'hr'
    { 0x00006D70, "mp +%d",                 MAGTEXT_VALUE,              0 },    // 'mp'
    { 0x0000667A, "anti-frost +%d%%",       MAGTEXT_VALUE,              0 },    // 'fz'
    { 0x00006275, "anti-burn +%d%%",        MAGTEXT_VALUE,              0 },    // 'bu'
    { 0x00006572, "er +%d%%",               MAGTEXT_VALUE,              0 },    // 'er'
    { 0x00006573, "anti-eshock +%d%%",      MAGTEXT_VALUE,              0 },    // 'es'
    { 0x72646969, "resist disease +%d%%",   MAGTEXT_VALUE,              0 },    // 'rdii'
    { 0x696E7476, "avatar int +%d",         MAGTEXT_VALUE,              0 },    // 'intv'
    { 0x6C75636B, "luck: %d",               MAGTEXT_VALUE,              0 },    // 'luck'
    { 0x72637369, "resist csmp +%d%%",      MAGTEXT_VALUE,              0 },    // 'rcsi'
    { 0x68706D70, "regen hpmp +%d%%",       MAGTEXT_VALUE,              0 },    // 'hpmp'
    { 0x64757275, "duru +%d%%",             MAGTEXT_VALUE,              0 },    // 'duru'
    { 0x6576626C, "evbl +%d%%",             MAGTEXT_VALUE,              0 },    // 'evbl'
    { 0x65766372, "evcr +%d%%",             MAGTEXT_VALUE,              0 },    // 'evcr'
    { 0x736F6C69, "solid: %d",              MAGTEXT_VALUE,              0 },    // 'soli'
    { 0x72666569, "resist fear +%d%%",      MAGTEXT_VALUE,              0 },    // 'rfei'
    { 0x72736C69, "resist sleep +%d%%",     MAGTEXT_VALUE,              0 },    // 'rsli'
    { 0x72737469, "resist stun +%d%%",      MAGTEXT_VALUE,              0 },    // 'rsti'
    { 0x73747276, "avatar str +%d",         MAGTEXT_VALUE,              0 },    // 'strv'
    { 0x756D7075, "NASRUN umpc +%d%%",      MAGTEXT_VALUE,              0 },    // 'umpu'
};

// sub_491BD0 (the entries with bCheck assert a failed format).
const ITEM_MAGTEXT s_aAppendText[] =
{
    { 0x72736C69, "resist sleep +%d%%",     MAGTEXT_VALUE,              1 },    // 'rsli'
    { 0x7265696E, "reinforce +%d%%",        MAGTEXT_DESC10,             1 },    // 'rein'
    { 0x72666569, "resist fear +%d%%",      MAGTEXT_VALUE,              1 },    // 'rfei'
    { 0x72646969, "resist disease +%d%%",   MAGTEXT_VALUE,              1 },    // 'rdii'
    { 0x6E726570, "unreparable",            MAGTEXT_NONE,               1 },    // 'nrep'
    { 0x72637369, "resist csmp +%d%%",      MAGTEXT_VALUE,              1 },    // 'rcsi'
    { 0x756D7075, "NASRUN umdc +%d%%",      MAGTEXT_VALUE,              1 },    // 'umpu'
    { 0x73747261, "Ava str +%d",            MAGTEXT_VALUE,              1 },    // 'stra'
    { 0x72737469, "resist stun +%d%%",      MAGTEXT_VALUE,              1 },    // 'rsti'
    { 0x736F6C69, "solid(%d%%): %d",        MAGTEXT_DESC14_VALUE,       0 },    // 'soli'
    { 0x6D707267, "Ava mprg +%d%%",         MAGTEXT_VALUE,              1 },    // 'mprg'
    { 0x68706D70, "regen hpmp +%d%%",       MAGTEXT_VALUE,              1 },    // 'hpmp'
    { 0x6576626C, "evbl +%d%%",             MAGTEXT_VALUE,              1 },    // 'evbl'
    { 0x65766372, "evcr +%d%%",             MAGTEXT_VALUE,              1 },    // 'evcr'
    { 0x64757275, "duru +%d%%",             MAGTEXT_VALUE,              1 },    // 'duru'
    { 0x64727561, "Ava daru +%d%%",         MAGTEXT_VALUE,              1 },    // 'drua'
    { 0x64757261, "flaw -%d%%",             MAGTEXT_VALUE,              1 },    // 'dura'
    { 0x6D646961, "Ava mdia +%d%%",         MAGTEXT_VALUE,              1 },    // 'mdia'
    { 0x6C75636B, "luck(%d%%): %d",         MAGTEXT_DESC14_VALUE,       0 },    // 'luck'
    { 0x68707267, "Ava hprg +%d%%",         MAGTEXT_VALUE,              1 },    // 'hprg'
    { 0x696E7461, "Ava int +%d",            MAGTEXT_VALUE,              1 },    // 'inta'
    { 0x64617261, "Ava dara +%d%%",         MAGTEXT_VALUE,              1 },    // 'dara'
    { 0x006D7061, "Ava mp +%d",             MAGTEXT_VALUE,              1 },    // 'mpa'
    { 0x00687261, "Ava hr +%d%%",           MAGTEXT_VALUE,              1 },    // 'hra'
    { 0x00696E74, "int +%d",                MAGTEXT_VALUE_OR_MLEVEL,    0 },    // 'int'
    { 0x00687061, "Ava hp +%d",             MAGTEXT_VALUE,              1 },    // 'hpa'
    { 0x00637269, "critical +%d",           MAGTEXT_VALUE,              1 },    // 'cri'
    { 0x00657261, "Ava er +%d%%",           MAGTEXT_VALUE,              1 },    // 'era'
    { 0x61746861, "atha(%d%%): %d",         MAGTEXT_DESC14_VALUE,       0 },    // 'atha'
    { 0x61737472, "astr +%d",               MAGTEXT_VALUE,              1 },    // 'astr'
    { 0x00726570, "rep: %d,",               MAGTEXT_VALUE_MINUS_1,      0 },    // 'rep'
    { 0x00737472, "str +%d",                MAGTEXT_VALUE_OR_MLEVEL,    0 },    // 'str'
    { 0x00627269, "block rate +%d",         MAGTEXT_VALUE,              1 },    // 'bri'
    { 0x00006872, "hr +%d%%",               MAGTEXT_VALUE,              1 },    // 'hr'
    { 0x0000667A, "anti-frostbite +%d%%",   MAGTEXT_VALUE,              1 },    // 'fz'
    { 0x00006870, "hp +%d",                 MAGTEXT_VALUE,              1 },    // 'hp'
    { 0x00006573, "anti-eshock +%d%%",      MAGTEXT_VALUE,              1 },    // 'es'
    { 0x00006275, "anti-burn +%d%%",        MAGTEXT_VALUE,              1 },    // 'bu'
    { 0x00006572, "er +%d%%",               MAGTEXT_VALUE,              1 },    // 'er'
    { 0x00007A62, "anti-zombie +%d%%",      MAGTEXT_VALUE,              1 },    // 'zb'
    { 0x00006D70, "mp +%d",                 MAGTEXT_VALUE,              1 },    // 'mp'
    { 0x00007073, "anti-toxin +%d%%",       MAGTEXT_VALUE,              1 },    // 'ps'
    { 0x00617065, "ape(%d%%): %d,",         MAGTEXT_DESC14_VALUE,       0 },    // 'ape'
};

const ITEM_MAGTEXT* MagText_Find(const ITEM_MAGTEXT* pTable, int nCount, DWORD dwCode)
{
    for (int i = 0; i < nCount; ++i)
    {
        if (pTable[i].dwCode == dwCode)
            return &pTable[i];
    }
    return NULL;
}

// The text of the entry into the buffer; the StringCchPrintfA result.
HRESULT MagText_Format(char* pszBuffer, size_t cchBuffer, const ITEM_MAGTEXT* pText,
                       const mfunc_desc* pDesc, DWORD dwValue, DWORD dwMLevel)
{
    const DWORD* pdwDesc = (const DWORD*)pDesc;
    switch (pText->byArg)
    {
    case MAGTEXT_VALUE_MINUS_1:
        return StringCchPrintfA(pszBuffer, cchBuffer, pText->pszFormat, dwValue - 1);
    case MAGTEXT_VALUE_OR_MLEVEL:
        return StringCchPrintfA(pszBuffer, cchBuffer, pText->pszFormat,
                                dwValue ? dwValue : dwMLevel);
    case MAGTEXT_DESC10:
        return StringCchPrintfA(pszBuffer, cchBuffer, pText->pszFormat, pdwDesc[4]);
    case MAGTEXT_DESC14_VALUE:
        return StringCchPrintfA(pszBuffer, cchBuffer, pText->pszFormat, pdwDesc[5], dwValue);
    case MAGTEXT_NONE:
        return StringCchPrintfA(pszBuffer, cchBuffer, pText->pszFormat);
    default:
        return StringCchPrintfA(pszBuffer, cchBuffer, pText->pszFormat, dwValue);
    }
}

// The bracketed list of the magic parameters ("[a, b]"); a parameter without an option is left
// out (and gets no separator). bGetText: the texts of sub_4909F0 (an unknown code is asserted),
// otherwise the ones of sub_491BD0.
void MagText_Build(CInstanceItem* pRecord, BOOL bGetText, char* pszBuffer, size_t cchBuffer,
                   std::string& strParams)
{
    strParams.assign("[");
    int nNum = pRecord->MagParamNum;
    for (int i = 0; i < nNum; ++i)
    {
        unsigned __int64 nParam = pRecord->MagParam[i];
        pszBuffer[0] = 0;
        DWORD dwValue = (DWORD)(nParam >> 32);
        DWORD dwMLevel = 0;
        mfunc_desc* pDesc = reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())
                                ->m_MagicOpt.FindMagicOption((WORD)nParam, &dwMLevel);
        if (!pDesc)
            continue;
        DWORD dwCode = pDesc->m_dwCode;
        if (bGetText)
        {
            const ITEM_MAGTEXT* pText =
                MagText_Find(s_aGetText, sizeof(s_aGetText) / sizeof(s_aGetText[0]), dwCode);
            if (pText)
            {
                MagText_Format(pszBuffer, cchBuffer, pText, pDesc, dwValue, dwMLevel);
            }
            else
            {
                StringCchPrintfA(pszBuffer, cchBuffer, "unknown magic opt!!![%d]", dwCode);
                BSAssertFail();
            }
        }
        else
        {
            const ITEM_MAGTEXT* pText = MagText_Find(
                s_aAppendText, sizeof(s_aAppendText) / sizeof(s_aAppendText[0]), dwCode);
            if (pText)
            {
                if (MagText_Format(pszBuffer, cchBuffer, pText, pDesc, dwValue, dwMLevel) &&
                    pText->bCheck)
                {
                    BSAssertFail();
                }
            }
            else
            {
                StringCchPrintfA(pszBuffer, cchBuffer, "unknown bless[%d]", dwCode);
            }
        }
        strParams.append(pszBuffer, strlen(pszBuffer));
        if (i < nNum - 1)
            strParams.append(", ", 2);
    }
    strParams.append("]", 1);
}

void String_AppendIfAny(std::string* pstrTo, const std::string& str)
{
    if (str.size())
        pstrTo->append(str, 0, std::string::npos);
}

} // namespace

// sub_4909F0 (item in ecx; kind, string pushed; DB_Insert_Skill, sub_4781C0). byKind: 1 the
// name, 2 the IDs, 4 the count, 8 the options.
void GItem_GetText(CGItem* pItem, BYTE byKind, std::string* pstrText)
{
    pstrText->clear();
    const RefObjCommonRow* pRef = pItem->m_pRecord->m_pRefObj;
    if (!pRef)
        return;
    char szText[0x800];
    memset(szText, 0, sizeof(szText));
    std::string strName;
    std::string strIDs;
    std::string strCount;
    std::string strDetail;

    szText[0] = 0;
    if (byKind & 1)
    {
        if (StringCchPrintfA(szText, 0x800, "[%s]", pRef->ObjName128.c_str()))
            BSAssertFail();
        strName.assign(szText, strlen(szText));
    }
    szText[0] = 0;
    if (byKind & 2)
    {
        if (StringCchPrintfA(szText, 0x800, "[DBID: %I64d, RefID: %d]", pItem->GetRecord()->ID64,
                             pItem->GetRecord()->RefItemID))
        {
            BSAssertFail();
        }
        strIDs.assign(szText, strlen(szText));
    }
    szText[0] = 0;
    if (byKind & 4)
    {
        HRESULT hr;
        if (pItem->IsExpendables())
        {
            if (pItem->IsGold())
                hr = StringCchPrintfA(szText, 0x800, " [Amount: %d]", pItem->GetRecord()->Data);
            else
                hr = StringCchPrintfA(szText, 0x800, " [Count:%d]", pItem->GetRecord()->Data);
        }
        else if (pItem->IsEquip())
        {
            hr = StringCchPrintfA(szText, 0x800, " [Dur: %d/%d]", pItem->GetRecord()->Data,
                                  *(const DWORD*)((const BYTE*)pItem + 0x194));
        }
        else if (pItem->IsContainerSummonerItem() == 1)
        {
            hr = StringCchPrintfA(szText, 0x800, " [Assigned COS: %d]",
                                  pItem->GetRecord()->Data);
        }
        else
        {
            strcpy_s(szText, 0x800, " [?]");
            hr = S_OK;
        }
        if (hr)
            BSAssertFail();
        strCount.assign(szText, strlen(szText));
    }

    szText[0] = 0;
    if (pItem->IsEquip() && (byKind & 8))
    {
        std::string strGender;
        std::string strOpt;
        std::string strVar;
        std::string strParams;
        BYTE byGender = static_cast<const RefObjItem*>(pRef)->ReqGender;
        if (byGender == 1)
            strGender.assign("[M] ");
        else if (byGender == 0)
            strGender.assign("[F] ");
        if (GItem_GetOptLevel(pItem, TRUE, 0))
        {
            BYTE byOptLevel = GItem_GetOptLevel(pItem, TRUE, 0);
            if (StringCchPrintfA(szText, 0x800, "[Opt: +%d] ", byOptLevel))
                BSAssertFail();
            strOpt.assign(szText);
        }
        if (pItem->GetRecord()->Variance)
        {
            if (StringCchPrintfA(szText, 0x800, "[Var: %I64d] ", pItem->GetRecord()->Variance))
                BSAssertFail();
            strVar.assign(szText);
        }
        if (pItem->GetRecord()->MagParamNum)
            MagText_Build(pItem->GetRecord(), TRUE, szText, 0x800, strParams);
        String_AppendIfAny(&strDetail, strGender);
        String_AppendIfAny(&strDetail, strOpt);
        String_AppendIfAny(&strDetail, strVar);
        String_AppendIfAny(&strDetail, strParams);
    }
    else if (pItem->IsTypeID_3_3_14_2())
    {
        if (byKind & 8)
        {
            CInstanceItem* pRecord = pItem->GetRecord();
            BYTE byNum = pRecord->MagParamNum;
            StringCchPrintfA(szText, 0x800, "^^%d^^", (DWORD)pRecord->MagParam[0]);
            strDetail.append(szText, strlen(szText));
            StringCchPrintfA(szText, 0x800, " ^^%d^^", (DWORD)pItem->GetRecord()->MagParam[1]);
            strDetail.append(szText, strlen(szText));
            for (int i = 2; i < byNum; ++i)
            {
                // BUG(GS-412): "%i64d" is %i followed by "64d"; the high DWORD is not printed.
                StringCchPrintfA(szText, 0x800, ",%i64d", pItem->GetRecord()->MagParam[i]);
                strDetail.append(szText, strlen(szText));
            }
        }
    }

    String_AppendIfAny(pstrText, strName);
    String_AppendIfAny(pstrText, strIDs);
    String_AppendIfAny(pstrText, strCount);
    String_AppendIfAny(pstrText, strDetail);
}

// sub_491BD0 (string in ecx, item pushed; DB_Insert_Skill): the gender, OptLevel, Variance and
// magic parameters of an equipment (by the reference object of its RefItemID).
void GItem_AppendText(std::string* pstrText, CGItem* pItem)
{
    const RefObjCommonRow* pRef = (const RefObjCommonRow*)GameReferenceData_FindObj(
        GetSingleton_CGameReferenceData(), pItem->GetRecord()->RefItemID);
    if (!pRef)
        return;
    WORD wTypeID = pRef->TypeID;
    if ((wTypeID & 2) || (wTypeID & 0x1C) != 0xC || (wTypeID & 0x60) != 0x20)
        return;
    std::string strGender;
    std::string strOpt;
    std::string strVar;
    std::string strParams;
    char szText[0x400];
    BYTE byGender = static_cast<const RefObjItem*>(pRef)->ReqGender;
    if (byGender == 1)
        strGender.assign("[M] ", 4);
    else if (byGender == 0)
        strGender.assign("[F] ");
    CInstanceItem* pRecord = pItem->GetRecord();
    if (pRecord->OptLevel)
    {
        szText[0] = 0;
        if (StringCchPrintfA(szText, 0x400, "[OptLvl: +%d] ", pRecord->OptLevel))
            BSAssertFail();
        strOpt.assign(szText, strlen(szText));
    }
    if (pItem->GetRecord()->Variance)
    {
        szText[0] = 0;
        if (StringCchPrintfA(szText, 0x400, "[Var: %I64d] ", pItem->GetRecord()->Variance))
            BSAssertFail();
        strVar.assign(szText, strlen(szText));
    }
    if (pItem->GetRecord()->MagParamNum)
        MagText_Build(pItem->GetRecord(), FALSE, szText, 0x400, strParams);
    pstrText->append(strGender, 0, std::string::npos);
    pstrText->append(strOpt, 0, std::string::npos);
    pstrText->append(strVar, 0, std::string::npos);
    pstrText->append(strParams, 0, std::string::npos);
}
