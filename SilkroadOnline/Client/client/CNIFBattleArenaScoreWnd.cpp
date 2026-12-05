#include "CNIFBattleArenaScoreWnd.h"
#include "CIFWnd.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8130: "CNIFBattleArenaScoreWnd", sizeof 0x358, base CNIFWnd (registered at 0xD66630).
SGWndRuntimeClass g_CNIFBattleArenaScoreWndRuntimeClass("CNIFBattleArenaScoreWnd",
                                                        CNIFBattleArenaScoreWnd::CreateObject,
                                                        CNIFBattleArenaScoreWnd::DestroyObject,
                                                        &g_CNIFWndRuntimeClass, sizeof(CNIFBattleArenaScoreWnd), 0);

// 0xD8D554: the CNIFBattleArenaScoreWnd message map, walked by the unported dispatcher.
extern BYTE g_CNIFBattleArenaScoreWndMessageMap_D8D554;

// --- unported callees: CIFNumberWnd (a CIFStatic that draws a number from digit pictures) ---
extern SGWndRuntimeClass g_CIFNumberWndRuntimeClass;   // 0x00EE7940 CIFNumberWnd (CIFStatic, 0x4BC)
// The digit pictures "<*pPrefix><digit>.ddj" of cx x cy pixels; nVariant picks the colour set.
extern void (__thiscall* CIFNumberWnd_ConfigureDigits)(CIFWnd* pWnd, const LString* pPrefix, int cx, int cy,
                                                       int nArg4, int nArg5, int nVariant);            // 0x55CE10
extern void (__thiscall* CIFNumberWnd_SetNumber)(CIFWnd* pWnd, int nNumber);                            // 0x55D5B0

namespace
{
    const char kCountTexture[]     = "interface\\guild\\gil_small_count.ddj";
    const char kDigitPrefix[]      = "interface\\guild\\gil_small_count_";
    const char kRedDragonTexture[] = "interface\\guild\\gil_red_dregon.ddj";
    const char kBlueTigerTexture[] = "interface\\guild\\gil_blue_tiger.ddj";
}

// 0x584E10
CNIFBattleArenaScoreWnd::CNIFBattleArenaScoreWnd()   // : CNIFWnd() (0x46C3D0)
    : m_nScoreA(0),
      m_nScoreB(0),
      m_pTigerNumber(NULL),
      m_pDragonNumber(NULL)
{
}

// 0x584E60: the digit windows are scheduled for deletion; then ~CNIFWnd (0x46C690).
CNIFBattleArenaScoreWnd::~CNIFBattleArenaScoreWnd()
{
    if ( m_pTigerNumber )
        CGWnd::ScheduleWindowDelete(m_pTigerNumber);
    if ( m_pDragonNumber )
        CGWnd::ScheduleWindowDelete(m_pDragonNumber);
}

// 0x584FB0
CNIFBattleArenaScoreWnd* CNIFBattleArenaScoreWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFBattleArenaScoreWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFBattleArenaScoreWnd();
}

// 0x584DE0
void CNIFBattleArenaScoreWnd::DestroyObject(CNIFBattleArenaScoreWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFBattleArenaScoreWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x584E50)
void* CNIFBattleArenaScoreWnd::GetClassMetadataAddress()
{
    return &g_CNIFBattleArenaScoreWndRuntimeClass;
}

// slot 1 (0x584FA0): the dword at record+0x0C (0xEE813C).
int CNIFBattleArenaScoreWnd::GetClassMetadataValue()
{
    return (int)g_CNIFBattleArenaScoreWndRuntimeClass.pParent;
}

// slot 3 (0x584E00)
void* CNIFBattleArenaScoreWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFBattleArenaScoreWndMessageMap_D8D554;
}

// slot 38 (0x584EF0)
void CNIFBattleArenaScoreWnd::MoveTo(int x, int /*y*/)
{
    CNIFWnd::MoveTo(x - RIGHT_MARGIN, TOP);
}

// 0x584F10
int CNIFBattleArenaScoreWnd::OnMoveRequest(int x, int y)
{
    MoveTo(x, y);
    return 0;
}

// 0x584F30
void CNIFBattleArenaScoreWnd::SetScores(int nScoreA, int nScoreB)
{
    m_nScoreA = nScoreA;
    m_nScoreB = nScoreB;
    CIFNumberWnd_SetNumber(m_pTigerNumber, nScoreA);
    CIFNumberWnd_SetNumber(m_pDragonNumber, nScoreB);
}

// 0x584F70
void CNIFBattleArenaScoreWnd::GetScores(int* pScoreA, int* pScoreB) const
{
    *pScoreA = m_nScoreA;
    *pScoreB = m_nScoreB;
}

// 0x585040
int CNIFBattleArenaScoreWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    MoveTo(GetCurrentDisplayConfig()->nScreenWidth, GetCurrentDisplayConfig()->nScreenHeight);
    m_bConsumeMouse = 0;
    CNIFWnd* pPassThrough = static_cast<CNIFWnd*>(FindChildById(CONTROL_PASS_THROUGH));
    if ( pPassThrough )
        pPassThrough->m_bConsumeMouse = 0;
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COUNT_IMAGE))->SetPrimaryTextureName(LString(kCountTexture), 0, 0);

    RECT rcDigits;
    SetRect(&rcDigits, 0, 0, DIGIT_WIDTH, DIGIT_HEIGHT);
    m_pDragonNumber = static_cast<CIFWnd*>(CGWnd::CreateWnd(FindChildById(CONTROL_DRAGON_NUMBER_HOST),
                                                            &g_CIFNumberWndRuntimeClass, &rcDigits,
                                                            CONTROL_DRAGON_NUMBER, 0));
    const LString strDigitPrefix(kDigitPrefix);
    CIFNumberWnd_ConfigureDigits(m_pDragonNumber, &strDigitPrefix, DIGIT_WIDTH, DIGIT_HEIGHT, 0, 0, 0);
    CIFNumberWnd_SetNumber(m_pDragonNumber, 0);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_DRAGON_EMBLEM))->SetPrimaryTextureName(LString(kRedDragonTexture), 0, 0);

    m_pTigerNumber = static_cast<CIFWnd*>(CGWnd::CreateWnd(FindChildById(CONTROL_TIGER_NUMBER_HOST),
                                                           &g_CIFNumberWndRuntimeClass, &rcDigits,
                                                           CONTROL_TIGER_NUMBER, 0));
    CIFNumberWnd_ConfigureDigits(m_pTigerNumber, &strDigitPrefix, DIGIT_WIDTH, DIGIT_HEIGHT, 0, 0, 1);
    CIFNumberWnd_SetNumber(m_pTigerNumber, 0);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_TIGER_EMBLEM))->SetPrimaryTextureName(LString(kBlueTigerTexture), 0, 0);
    return 0;
}
