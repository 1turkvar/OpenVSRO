#include "PluginUtil.h"

#include "Common/Framework/MassiveMsg.h"

using namespace ServerFramework;

// SR_UserPunishment 0x100098B0, SR_Scheduler 0x10007A50
void ReadMassiveString(CMassiveMsg* pMassive, std::string& str)
{
    WORD wLen = 0;
    pMassive->Read(&wLen, 2);
    if (wLen)
    {
        str.resize(wLen);
        pMassive->Read(&str[0], wLen);
    }
    else
    {
        str.erase(str.begin(), str.end());
    }
}
