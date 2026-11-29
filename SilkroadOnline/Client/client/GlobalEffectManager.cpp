#include "client/GlobalEffectManager.h"

// 0xA9F220. The two values are stored after the containers are built (in the body).
CGlobalEffectManager::CGlobalEffectManager()
{
    m_bFlag = false;
    m_fValue = -2.0f;
}

// 0xA9EA70
CGlobalEffectManager::~CGlobalEffectManager()
{
    m_setID.clear();
}
