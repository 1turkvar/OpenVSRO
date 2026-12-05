#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "CIDecoStopObj.h"

class CIDecoSkill;

// SDPHawkView: the CIDecoStopObj part and the first own field of the unported CIDPHawk (RTTI .?AVCIDPHawk@@,
// created by class name "CIDPHawk" through CRuntimeClassRegistry): the hawk a skill effect entry with script
// flag 4 sends out. CIDecoSkill hands it the entry's effect (CIDecoStopObj::m_effect) and itself as the
// launcher. Replace with the real CIDPHawk header once it is ported. Never constructed (a view of a live
// object).
struct SDPHawkView : public CIDecoStopObj
{
    CIDecoSkill* pLauncher;   // +0x134 the skill decoration that created the hawk

    static SDPHawkView* From(CIEntity* pEntity) { return static_cast<SDPHawkView*>(pEntity); }

private:
    SDPHawkView();   // a view only
};
C_ASSERT(offsetof(SDPHawkView, pLauncher) == 0x134);
