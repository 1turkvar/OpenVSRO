#include "RefObjCommon.h"
#include "RefDataRead.h"

// 0x10032840
RefObjCommon::RefObjCommon()
{
    m_wTypeID = 0;
}

// 0x10026190
bool RefObjCommon::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    REFDATA_READ_LONG(m_byService, BYTE);
    REFDATA_READ_LONG(m_dwID, DWORD);
    REFDATA_READ_STRING(m_strCodeName128);
    REFDATA_READ_STRING(m_strObjName128);
    REFDATA_READ_STRING(m_strOrgObjCodeName128);
    m_pOrgObj = NULL;
    REFDATA_READ_STRING(m_strNameStrID128);
    REFDATA_READ_STRING(m_strDescStrID128);
    REFDATA_READ_LONG(m_TypeID.CashItem, WORD);
    REFDATA_READ_LONG(m_TypeID.Bionic, WORD);
    REFDATA_READ_LONG(m_TypeID.TID1, WORD);
    REFDATA_READ_LONG(m_TypeID.TID2, WORD);
    REFDATA_READ_LONG(m_TypeID.TID3, WORD);
    REFDATA_READ_LONG(m_TypeID.TID4, WORD);
    REFDATA_READ_LONG(m_dwDecayTime, DWORD);
    REFDATA_READ_LONG(m_byCountry, BYTE);
    REFDATA_READ_LONG(m_dwRarity, DWORD);
    REFDATA_READ_LONG(m_byCanTrade, BYTE);
    REFDATA_READ_LONG(m_byCanSell, BYTE);
    REFDATA_READ_LONG(m_byCanBuy, BYTE);
    REFDATA_READ_LONG(m_byCanBorrow, BYTE);
    REFDATA_READ_LONG(m_byCanDrop, BYTE);
    REFDATA_READ_LONG(m_byCanPick, BYTE);
    REFDATA_READ_LONG(m_byCanRepair, BYTE);
    REFDATA_READ_LONG(m_byCanRevive, BYTE);
    REFDATA_READ_LONG(m_byCanUse, BYTE);
    REFDATA_READ_LONG(m_byCanThrow, BYTE);
    REFDATA_READ_LONG(m_dwPrice, DWORD);
    REFDATA_READ_LONG(m_dwCostRepair, DWORD);
    REFDATA_READ_LONG(m_dwCostRevive, DWORD);
    REFDATA_READ_LONG(m_dwCostBorrow, DWORD);
    REFDATA_READ_LONG(m_dwKeepingFee, DWORD);
    REFDATA_READ_LONG(m_dwSellPrice, DWORD);
    REFDATA_READ_LONG(m_dwReqLevelType1, DWORD);
    REFDATA_READ_LONG(m_dwReqLevel1, DWORD);
    REFDATA_READ_LONG(m_dwReqLevelType2, DWORD);
    REFDATA_READ_LONG(m_dwReqLevel2, DWORD);
    REFDATA_READ_LONG(m_dwReqLevelType3, DWORD);
    REFDATA_READ_LONG(m_dwReqLevel3, DWORD);
    REFDATA_READ_LONG(m_dwReqLevelType4, DWORD);
    REFDATA_READ_LONG(m_dwReqLevel4, DWORD);
    REFDATA_READ_LONG(m_dwMaxContain, DWORD);
    REFDATA_READ_LONG(m_nRegionID, int);
    REFDATA_READ_LONG(m_nDir, int);
    REFDATA_READ_LONG(m_nOffsetX, int);
    REFDATA_READ_LONG(m_nOffsetY, int);
    REFDATA_READ_LONG(m_nOffsetZ, int);
    REFDATA_READ_LONG(m_nSpeed1, int);
    REFDATA_READ_LONG(m_nSpeed2, int);
    REFDATA_READ_LONG(m_nScale, int);
    REFDATA_READ_LONG(m_nBCHeight, int);
    REFDATA_READ_LONG(m_nBCRadius, int);
    REFDATA_READ_LONG(m_dwEventID, DWORD);
    REFDATA_READ_STRING(m_strAssocFileObj128);
    REFDATA_READ_STRING(m_strAssocFileDrop128);
    REFDATA_READ_STRING(m_strAssocFileIcon128);
    REFDATA_READ_STRING(m_strAssocFile1_128);
    m_strAssocFile2_128 = parser.ReadString(bFound);
    return bFound;
}
