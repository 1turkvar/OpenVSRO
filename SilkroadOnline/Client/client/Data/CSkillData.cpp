#include "client/Data/CSkillData.h"

#include <string.h>                             // memset

#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW, STRING_SEPARATORS_W
#include "client/RefDataString.h"               // SetRefDataString
#include "client/StringConvert.h"               // WideToLString

// 0x9609E0. The record's other members are written by ParseRecord.
CSkillData::CSkillData()
{
    memset(&m_params, 0, sizeof(m_params));
    memset(m_adwAccumulated, 0, sizeof(m_adwAccumulated));
}

// 0x960240 (scalar deleting dtor 0x960980): the level lists, then the record.
CSkillData::~CSkillData()
{
}

// 0x9602B0
DWORD CSkillData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_record.dwID      = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwGroupID = (DWORD)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strBasicCode, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strBasicName, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strBasicGroup, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_record.dwBasicOriginal = (DWORD)pLine->ReadInt(NULL, true);
    m_record.byBasicLevel    = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byBasicActivity = (BYTE)pLine->ReadInt(NULL, true);

    m_record.dwBasicChainCode       = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwBasicRecycleCost     = (DWORD)pLine->ReadInt(NULL, true);
    m_record.nActionPreparingTime   = pLine->ReadInt(NULL, true);
    m_record.nActionCastingTime     = pLine->ReadInt(NULL, true);
    m_record.nActionDuration        = pLine->ReadInt(NULL, true);
    m_record.nActionReuseDelay      = pLine->ReadInt(NULL, true);
    m_record.nActionCoolTime        = pLine->ReadInt(NULL, true);
    m_record.nActionFlyingSpeed     = pLine->ReadInt(NULL, true);
    m_record.dwActionInterruptable  = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwActionOverlap        = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwActionAutoAttackType = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwActionInTown         = (DWORD)pLine->ReadInt(NULL, true);
    m_record.nActionRange           = pLine->ReadInt(NULL, true);

    m_record.byTargetRequired          = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetTypeAnimal        = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetTypeLand          = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetTypeBuilding      = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupSelf         = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupAlly         = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupParty        = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupEnemyM       = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupEnemyP       = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupNeutral      = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupDontCare     = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetEtcSelectDeadBody = (BYTE)pLine->ReadInt(NULL, true);

    for (int i = 0; i < 2; ++i)
        m_record.adwReqCommonMastery[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 2; ++i)
        m_record.abyReqCommonMasteryLevel[i] = (BYTE)pLine->ReadInt(NULL, true);
    m_record.nReqCommonStr = pLine->ReadInt(NULL, true);
    m_record.nReqCommonInt = pLine->ReadInt(NULL, true);
    for (int i = 0; i < 3; ++i)
        m_record.adwReqLearnSkill[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 3; ++i)
        m_record.abyReqLearnSkillLevel[i] = (BYTE)pLine->ReadInt(NULL, true);
    m_record.dwReqLearnSP   = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwReqLearnRace = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 2; ++i)
        m_record.adwReqRestriction[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 2; ++i)
        m_record.adwReqCastWeapon[i] = (DWORD)pLine->ReadInt(NULL, true);

    m_record.nConsumeHP      = pLine->ReadInt(NULL, true);
    m_record.nConsumeMP      = pLine->ReadInt(NULL, true);
    m_record.wConsumeHPRatio = (WORD)pLine->ReadInt(NULL, true);
    m_record.wConsumeMPRatio = (WORD)pLine->ReadInt(NULL, true);
    m_record.dwConsumeWHAN   = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillTab    = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillPage   = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillColumn = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillRow    = (DWORD)pLine->ReadInt(NULL, true);

    // The icon file is a narrow column; the texts are text-table keys.
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUIIconFile, WideToLString(strToken.c_str()).c_str(), REFDATA_FOLDER_ICON);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillName, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillToolTip, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillToolTipDesc, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillStudyDesc, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_record.nAIAttackChance = pLine->ReadInt(NULL, true);
    m_record.dwAISkillType   = (DWORD)pLine->ReadInt(NULL, true);

    for (int i = 0; i < 50; ++i)
        m_record.anParam[i] = pLine->ReadInt(NULL, true);

    // The chain ids are set by CGlobalDataManager::BuildSkillChains.
    m_record.dwChainRootID = 0;
    m_record.dwChainPrevID = 0;
    m_record.bEnabled = (m_record.dwReqLearnSP != 0);
    BindSkillParameterPointers(this);
    return m_record.dwID;
}

// 0x95FF90
void CSkillData::ClearLevelLinks()
{
    m_listPreviousLevels.clear();
    m_listNextLevels.clear();
}

// 0x96CF90
void CSkillData::AddPreviousLevel(CSkillData* pSkill)
{
    m_listPreviousLevels.push_back(pSkill);
}

// 0x96CFD0
void CSkillData::AddNextLevel(CSkillData* pSkill)
{
    m_listNextLevels.push_back(pSkill);
}

// 0x95FC40
void CSkillData::ClearEffects()
{
    for (int i = 0; i < 24; ++i)
    {
        m_anEffectValue[i] = 0;
        m_abyEffectFlag[i] = 0;
    }
    memset(m_adwAccumulated, 0, sizeof(m_adwAccumulated));
}

// ================================================================================================
// BindSkillParameterPointers 0x9BBCA0
// ================================================================================================

namespace
{
    // The codes of the parameter list that are not in the tables below.
    const DWORD PARAM_CODE_EFR  = 'efr';    // the slot by the first value (1..3), 6 values
    const DWORD PARAM_CODE_SETV = 'setv';   // the first free of five slots, 3 values
    const DWORD PARAM_CODE_REQI = 'reqi';   // the first free of five slots, 2 values
    const DWORD PARAM_CODE_GETV = 'getv';   // the slot by the second tag (the first value), 1 value

    // The parameter list: Param2 .. Param50 of the record (Param1 is not a code).
    const int PARAM_FIRST = 1;
    const int PARAM_COUNT = 50;

    // nAdvance: the code and its values (the list position moves by it); PARAM_BIND_LAST: the rest
    // of the list belongs to the code (the scan stops).
    const int PARAM_BIND_LAST = 0;

    struct SParamBinding
    {
        DWORD                               dwCode;
        const DWORD* SSkillParamPointers::* pSlot;
        int                                 nAdvance;
    };

    const SParamBinding s_aParamBindings[] =
    {
        { 'abir', &SSkillParamPointers::pAbir,             3 },
        { 'abnb', &SSkillParamPointers::pAbnb,             2 },
        { 'agac', &SSkillParamPointers::pAgac,             3 },
        { 'alcu', &SSkillParamPointers::pAlcu,             2 },
        { 'ao',   &SSkillParamPointers::pAo,               1 },
        { 'apau', &SSkillParamPointers::pApau,             3 },
        { 'apru', &SSkillParamPointers::pApru,             3 },
        { 'ar',   &SSkillParamPointers::pAr,               3 },
        { 'atca', &SSkillParamPointers::pAtca,             3 },
        { 'att',  &SSkillParamPointers::pAtt,              6 },
        { 'bbuf', &SSkillParamPointers::pBbuf,             1 },
        { 'bcnt', &SSkillParamPointers::pBcnt,             2 },
        { 'bgra', &SSkillParamPointers::pBgra,             3 },
        { 'bl',   &SSkillParamPointers::pBl,               6 },
        { 'bldr', &SSkillParamPointers::pBldr,             5 },
        { 'br',   &SSkillParamPointers::pBr,               3 },
        { 'bu',   &SSkillParamPointers::pFireImbue,        4 },
        { 'ca',   &SSkillParamPointers::pCa,               4 },
        { 'cabf', &SSkillParamPointers::pCabf,             2 },
        { 'cbuf', &SSkillParamPointers::pCbuf,             1 },
        { 'chcr', &SSkillParamPointers::pChcr,             2 },
        { 'chpi', &SSkillParamPointers::pChpi,             2 },
        { 'chst', &SSkillParamPointers::pChst,             2 },
        { 'civi', &SSkillParamPointers::pCivi,             2 },
        { 'ck',   &SSkillParamPointers::pCk,               2 },
        { 'cmcr', &SSkillParamPointers::pCmcr,             2 },
        { 'cnsm', &SSkillParamPointers::pCnsm,             4 },
        { 'cr',   &SSkillParamPointers::pCr,               3 },
        { 'cshp', &SSkillParamPointers::pCshp,             7 },
        { 'csit', &SSkillParamPointers::pCsit,             5 },
        { 'csmd', &SSkillParamPointers::pCsmd,             5 },
        { 'csmp', &SSkillParamPointers::pCsmp,             7 },
        { 'cspd', &SSkillParamPointers::pCspd,             5 },
        { 'cssr', &SSkillParamPointers::pCssr,             5 },
        { 'csum', &SSkillParamPointers::pCsum,             2 },
        { 'cura', &SSkillParamPointers::pCura,             2 },
        { 'curl', &SSkillParamPointers::pCurl,             4 },
        { 'curt', &SSkillParamPointers::pCurt,             3 },
        { 'da',   &SSkillParamPointers::pDa,               2 },
        { 'dac',  &SSkillParamPointers::pDac,              2 },
        { 'dar',  &SSkillParamPointers::pDar,              3 },
        { 'dcmp', &SSkillParamPointers::pDcmp,             2 },
        { 'dcri', &SSkillParamPointers::pDcri,             2 },
        { 'defp', &SSkillParamPointers::pDefp,             4 },
        { 'defr', &SSkillParamPointers::pDefr,             3 },
        { 'dgmp', &SSkillParamPointers::pDgmp,             2 },
        { 'dmgr', &SSkillParamPointers::pDmgr,             5 },
        { 'dmgt', &SSkillParamPointers::pDmgt,             3 },
        { 'dn',   &SSkillParamPointers::pDn,               5 },
        { 'dra2', &SSkillParamPointers::pDra2,             2 },
        { 'dru',  &SSkillParamPointers::pDru,              3 },
        { 'dru2', &SSkillParamPointers::pDru2,             3 },
        { 'ds',   &SSkillParamPointers::pDs,               5 },
        { 'dspl', &SSkillParamPointers::pDspl,             3 },
        { 'dtnt', &SSkillParamPointers::pDtnt,             3 },
        { 'dtt',  &SSkillParamPointers::pDtt,              3 },
        { 'dttp', &SSkillParamPointers::pDttp,             3 },
        { 'dura', &SSkillParamPointers::pDura,             2 },
        { 'efta', &SSkillParamPointers::pEfta,             1 },
        { 'er',   &SSkillParamPointers::pEr,               3 },
        { 'es',   &SSkillParamPointers::pLightningImbue,   4 },
        { 'eshp', &SSkillParamPointers::pEshp,             1 },
        { 'esht', &SSkillParamPointers::pEsht,             3 },
        { 'expi', &SSkillParamPointers::pExpi,             3 },
        { 'expu', &SSkillParamPointers::pExpu,             3 },
        { 'fb',   &SSkillParamPointers::pColdImbue2,       3 },
        { 'fe',   &SSkillParamPointers::pFe,               4 },
        { 'fitp', &SSkillParamPointers::pFitp,             2 },
        { 'fz',   &SSkillParamPointers::pColdImbue1,       3 },
        { 'gdr',  &SSkillParamPointers::pGdr,              2 },
        { 'heal', &SSkillParamPointers::pHeal,             5 },
        { 'hel2', &SSkillParamPointers::pHel2,             5 },
        { 'hide', &SSkillParamPointers::pHide,             4 },
        { 'hitm', &SSkillParamPointers::pHitm,             1 },
        { 'hntp', &SSkillParamPointers::pHntp,             1 },
        { 'hpi',  &SSkillParamPointers::pHpi,              3 },
        { 'hr',   &SSkillParamPointers::pHr,               3 },
        { 'hst2', &SSkillParamPointers::pHst2,             2 },
        { 'hst3', &SSkillParamPointers::pHst3,             2 },
        { 'hste', &SSkillParamPointers::pHste,             2 },
        { 'hwir', &SSkillParamPointers::pHwir,             2 },
        { 'hwit', &SSkillParamPointers::pHwit,             2 },
        { 'iddm', &SSkillParamPointers::pIddm,             2 },
        { 'inti', &SSkillParamPointers::pInti,             3 },
        { 'irgc', &SSkillParamPointers::pIrgc,             3 },
        { 'iwky', &SSkillParamPointers::pIwky,             1 },
        { 'jobs', &SSkillParamPointers::pJobs,             2 },
        { 'kb',   &SSkillParamPointers::pKb,               3 },
        { 'ko',   &SSkillParamPointers::pKo,               3 },
        { 'lfst', &SSkillParamPointers::pLfst,             2 },
        { 'lkag', &SSkillParamPointers::pLkag,             3 },
        { 'lkcp', &SSkillParamPointers::pLkcp,             2 },
        { 'lkdd', &SSkillParamPointers::pLkdd,             2 },
        { 'lkdh', &SSkillParamPointers::pLkdh,             4 },
        { 'lkdr', &SSkillParamPointers::pLkdr,             4 },
        { 'lks2', &SSkillParamPointers::pLks2,             1 },
        { 'lnks', &SSkillParamPointers::pLnks,             5 },
        { 'luck', &SSkillParamPointers::pLuck,             2 },
        { 'mc',   &SSkillParamPointers::pMc,               3 },
        { 'mcap', &SSkillParamPointers::pMcap,             3 },
        { 'mom',  &SSkillParamPointers::pMom,              5 },
        { 'mpi',  &SSkillParamPointers::pMpi,              3 },
        { 'mscc', &SSkillParamPointers::pMscc,             2 },
        { 'msch', &SSkillParamPointers::pMsch,             3 },
        { 'msid', &SSkillParamPointers::pMsid,             2 },
        { 'msr',  &SSkillParamPointers::pMsr,              3 },
        { 'mstc', &SSkillParamPointers::pMstc,             2 },
        { 'mwdt', &SSkillParamPointers::pMwdt,             2 },
        { 'mwhh', &SSkillParamPointers::pMwhh,             2 },
        { 'mwhs', &SSkillParamPointers::pMwhs,             2 },
        { 'mwmh', &SSkillParamPointers::pMwmh,             2 },
        { 'mwtt', &SSkillParamPointers::pMwtt,             2 },
        { 'my',   &SSkillParamPointers::pMy,               5 },
        { 'nbuf', &SSkillParamPointers::pNbuf,             1 },
        { 'nmf',  &SSkillParamPointers::pNmf,              1 },
        { 'nmh',  &SSkillParamPointers::pNmh,              1 },
        { 'odar', &SSkillParamPointers::pOdar,             3 },
        { 'onff', &SSkillParamPointers::pOnff,             3 },
        { 'ovl2', &SSkillParamPointers::pOvl2,             2 },
        { 'pao',  &SSkillParamPointers::pPao,              2 },
        { 'pcdu', &SSkillParamPointers::pPcdu,             3 },
        { 'pchr', &SSkillParamPointers::pPchr,             2 },
        { 'pdm2', &SSkillParamPointers::pPdm2,             2 },
        { 'pdmg', &SSkillParamPointers::pPdmg,             2 },
        { 'php1', &SSkillParamPointers::pPhp1,             1 },
        { 'pls2', &SSkillParamPointers::pPls2,             5 },
        { 'pmdg', &SSkillParamPointers::pPmdg,             5 },
        { 'pmdp', &SSkillParamPointers::pPmdp,             5 },
        { 'pmhp', &SSkillParamPointers::pPmhp,             5 },
        { 'pmmp', &SSkillParamPointers::pPmmp,             5 },
        { 'pmp1', &SSkillParamPointers::pPmp1,             1 },
        { 'pola', &SSkillParamPointers::pPola,             3 },
        { 'ps',   &SSkillParamPointers::pPs,               4 },
        { 'puls', &SSkillParamPointers::pPuls,             2 },
        { 'pw',   &SSkillParamPointers::pPw,               5 },
        { 'pwdt', &SSkillParamPointers::pPwdt,             2 },
        { 'pwtt', &SSkillParamPointers::pPwtt,             2 },
        { 'qest', &SSkillParamPointers::pQest,             5 },
        { 'rcur', &SSkillParamPointers::pRcur,             2 },
        { 'real', &SSkillParamPointers::pReal,             4 },
        { 'reat', &SSkillParamPointers::pReat,             3 },
        { 'reqa', &SSkillParamPointers::pReqa,             2 },
        { 'reqc', &SSkillParamPointers::pReqc,             2 },
        { 'reqn', &SSkillParamPointers::pReqn,             1 },
        { 'resu', &SSkillParamPointers::pResu,             3 },
        { 'rhru', &SSkillParamPointers::pRhru,             3 },
        { 'rmut', &SSkillParamPointers::pRmut,             2 },
        { 'rpkt', &SSkillParamPointers::pRpkt,             1 },
        { 'rsag', &SSkillParamPointers::pRsag,             1 },
        { 'rt',   &SSkillParamPointers::pRt,               4 },
        { 'ru',   &SSkillParamPointers::pRu,               2 },
        { 'saps', &SSkillParamPointers::pSaps,             3 },
        { 'scls', &SSkillParamPointers::pScls,             2 },
        { 'se',   &SSkillParamPointers::pSe,               4 },
        { 'skc',  &SSkillParamPointers::pSkc,              4 },
        { 'sl',   &SSkillParamPointers::pSl,               4 },
        { 'slcc', &SSkillParamPointers::pSlcc,             1 },
        { 'smac', &SSkillParamPointers::pSmac,             3 },
        { 'spda', &SSkillParamPointers::pSpda,             3 },
        { 'spi',  &SSkillParamPointers::pSpi,              2 },
        { 'ssou', &SSkillParamPointers::pSsou,             PARAM_BIND_LAST },
        { 'sstt', &SSkillParamPointers::pSstt,             PARAM_BIND_LAST },
        { 'st',   &SSkillParamPointers::pSt,               4 },
        { 'stns', &SSkillParamPointers::pStns,             4 },
        { 'stri', &SSkillParamPointers::pStri,             3 },
        { 'summ', &SSkillParamPointers::pSumm,             6 },
        { 'tant', &SSkillParamPointers::pTant,             3 },
        { 'tb',   &SSkillParamPointers::pTb,               5 },
        { 'tcmd', &SSkillParamPointers::pTcmd,             3 },
        { 'tctc', &SSkillParamPointers::pTctc,             1 },
        { 'tel2', &SSkillParamPointers::pTel2,             3 },
        { 'tel3', &SSkillParamPointers::pTel3,             3 },
        { 'tel4', &SSkillParamPointers::pTel4,             3 },
        { 'tele', &SSkillParamPointers::pTele,             3 },
        { 'terd', &SSkillParamPointers::pTerd,             2 },
        { 'thld', &SSkillParamPointers::pThld,             2 },
        { 'thrd', &SSkillParamPointers::pThrd,             2 },
        { 'tkss', &SSkillParamPointers::pTkss,             2 },
        { 'tnt2', &SSkillParamPointers::pTnt2,             3 },
        { 'tpad', &SSkillParamPointers::pTpad,             2 },
        { 'tpdd', &SSkillParamPointers::pTpdd,             2 },
        { 'tran', &SSkillParamPointers::pTran,             3 },
        { 'trap', &SSkillParamPointers::pTrap,             1 },
        { 'zb',   &SSkillParamPointers::pZb,               3 },
    };

    // The second tags of 'getv' (the slot points at the tag, the list moves by 2).
    struct SGetvBinding
    {
        DWORD                               dwTag;
        const DWORD* SSkillParamPointers::* pSlot;
    };

    const SGetvBinding s_aGetvBindings[] =
    {
        { 'BDMD', &SSkillParamPointers::pGetvBDMD },
        { 'BLAT', &SSkillParamPointers::pGetvBLAT },
        { 'BSHP', &SSkillParamPointers::pGetvBSHP },
        { 'CBAT', &SSkillParamPointers::pGetvCBAT },
        { 'CBRA', &SSkillParamPointers::pGetvCBRA },
        { 'COAT', &SSkillParamPointers::pGetvCOAT },
        { 'CYAT', &SSkillParamPointers::pGetvCYAT },
        { 'DGAA', &SSkillParamPointers::pGetvDGAA },
        { 'DGAT', &SSkillParamPointers::pGetvDGAT },
        { 'DGHR', &SSkillParamPointers::pGetvDGHR },
        { 'DSCR', &SSkillParamPointers::pGetvDSCR },
        { 'DSER', &SSkillParamPointers::pGetvDSER },
        { 'DTAT', &SSkillParamPointers::pGetvDTAT },
        { 'DTDR', &SSkillParamPointers::pGetvDTDR },
        { 'E1SA', &SSkillParamPointers::pGetvE1SA },
        { 'E2AA', &SSkillParamPointers::pGetvE2AA },
        { 'E2AH', &SSkillParamPointers::pGetvE2AH },
        { 'E2SA', &SSkillParamPointers::pGetvE2SA },
        { 'EAAT', &SSkillParamPointers::pGetvEAAT },
        { 'FIAT', &SSkillParamPointers::pGetvFIAT },
        { 'HLAT', &SSkillParamPointers::pGetvHLAT },
        { 'HLBP', &SSkillParamPointers::pGetvHLBP },
        { 'HLFS', &SSkillParamPointers::pGetvHLFS },
        { 'HLMD', &SSkillParamPointers::pGetvHLMD },
        { 'HLMI', &SSkillParamPointers::pGetvHLMI },
        { 'HLRU', &SSkillParamPointers::pGetvHLRU },
        { 'HLSM', &SSkillParamPointers::pGetvHLSM },
        { 'LIAT', &SSkillParamPointers::pGetvLIAT },
        { 'MAAT', &SSkillParamPointers::pGetvMAAT },
        { 'MUAT', &SSkillParamPointers::pGetvMUAT },
        { 'MUCR', &SSkillParamPointers::pGetvMUCR },
        { 'MUER', &SSkillParamPointers::pGetvMUER },
        { 'RPBU', &SSkillParamPointers::pGetvRPBU },
        { 'RPDU', &SSkillParamPointers::pGetvRPDU },
        { 'RPTU', &SSkillParamPointers::pGetvRPTU },
        { 'SAAA', &SSkillParamPointers::pGetvSAAA },
        { 'STDU', &SSkillParamPointers::pGetvSTDU },
        { 'STSP', &SSkillParamPointers::pGetvSTSP },
        { 'TRAA', &SSkillParamPointers::pGetvTRAA },
        { 'WIMD', &SSkillParamPointers::pGetvWIMD },
        { 'WIRU', &SSkillParamPointers::pGetvWIRU },
    };

    const SParamBinding* FindParamBinding(DWORD dwCode)
    {
        for (size_t i = 0; i < sizeof(s_aParamBindings) / sizeof(s_aParamBindings[0]); ++i)
        {
            if (s_aParamBindings[i].dwCode == dwCode)
                return &s_aParamBindings[i];
        }
        return NULL;
    }

    const SGetvBinding* FindGetvBinding(DWORD dwTag)
    {
        for (size_t i = 0; i < sizeof(s_aGetvBindings) / sizeof(s_aGetvBindings[0]); ++i)
        {
            if (s_aGetvBindings[i].dwTag == dwTag)
                return &s_aGetvBindings[i];
        }
        return NULL;
    }

    // The first empty slot of a five-slot code; NULL when all five are taken.
    const DWORD** FindFreeSlot(const DWORD* apSlots[5])
    {
        for (int i = 0; i < 5; ++i)
        {
            if (!apSlots[i])
                return &apSlots[i];
        }
        return NULL;
    }
}

// 0xEC4AB0 / 0xEEF5E4: the list position and its value pointer, kept in globals by the original
// (written at the end of every call, read nowhere else).
static int          s_nParamIndex  = 1;
static const DWORD* s_pParamCursor = NULL;

// 0x9BBCA0. Every code points its slot at the value after it and moves the position over its
// values; a zero is skipped. BUG(CL-1604): a nonzero value that is not a known code (or a 'getv'
// with an unknown tag) does not move the position, and the scan never ends.
void BindSkillParameterPointers(CSkillData* pSkill)
{
    SSkillParamPointers& params = pSkill->m_params;
    // anParam as the DWORD values the slots point at.
    const DWORD* pParams = reinterpret_cast<const DWORD*>(pSkill->GetRecord()->anParam);

    int nIndex = PARAM_FIRST;
    const DWORD* pCursor = &pParams[nIndex];
    s_nParamIndex  = nIndex;
    s_pParamCursor = pCursor;
    while (nIndex < PARAM_COUNT)
    {
        DWORD dwCode = *pCursor;
        if (!dwCode)
        {
            ++nIndex;
            ++pCursor;
        }
        else if (dwCode == PARAM_CODE_EFR)
        {
            DWORD dwKind = pCursor[1];
            if (dwKind >= 1 && dwKind <= 3)
                params.apEfr[dwKind - 1] = &pCursor[1];
            nIndex += 7;
            pCursor += 7;
        }
        else if (dwCode == PARAM_CODE_SETV || dwCode == PARAM_CODE_REQI)
        {
            ++nIndex;
            ++pCursor;
            bool bSetv = (dwCode == PARAM_CODE_SETV);
            const DWORD** ppSlot = FindFreeSlot(bSetv ? params.apSetv : params.apReqi);
            if (ppSlot)
            {
                *ppSlot = pCursor;
                int nValues = bSetv ? 3 : 2;
                nIndex += nValues;
                pCursor += nValues;
            }
        }
        else if (dwCode == PARAM_CODE_GETV)
        {
            const SGetvBinding* pGetv = FindGetvBinding(pCursor[1]);
            if (pGetv)
            {
                params.*(pGetv->pSlot) = &pCursor[1];
                nIndex += 2;
                pCursor += 2;
            }
        }
        else if (const SParamBinding* pBinding = FindParamBinding(dwCode))
        {
            params.*(pBinding->pSlot) = &pCursor[1];
            if (pBinding->nAdvance == PARAM_BIND_LAST)
            {
                s_nParamIndex  = nIndex + 1;
                s_pParamCursor = &pCursor[1];
                return;
            }
            nIndex += pBinding->nAdvance;
            pCursor += pBinding->nAdvance;
        }
    }
    s_nParamIndex  = nIndex;
    s_pParamCursor = pCursor;
}
