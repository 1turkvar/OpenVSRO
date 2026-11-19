#include "ShardManager/User.h"

// ---------------------------------------------------------------------------------------------
// sUserLoginInfo

sUserLoginInfo::sUserLoginInfo()
{
    dwCharID = 0;
    dwJID = 0;
    wAgentBodyID = 0;
    dwClientSessionID = 0;
    dwAgentSessionID = 0;
    b015 = 0;
    b014 = 0;
    b016 = 0;
    dw018 = 0;
    dw170 = 0;
    w174 = 0;
    Reset();
}

sUserLoginInfo::~sUserLoginInfo()
{
}

void sUserLoginInfo::Reset()
{
    dwCharID = 0;
    dwJID = 0;
    wAgentBodyID = 0;
    dwClientSessionID = 0;
    dwAgentSessionID = 0;
    b015 = 0;
    b014 = 0;
    b016 = 0;
    dw018 = 0;
    strCharName.clear();
    dwAgentSessionID = 0;
    wGameServerBodyID = 0;
    dwGameServerSession = 0;
    dw150 = 0;
    w176 = 0;
}
