#include "SR_GameServer/TriggeredActor.h"

#include <deque>
#include <map>
#include <vector>

namespace
{

typedef std::map<std::string, std::string> TriggerParamMap;

template <class T>
inline T& TriggeredActor_Member(CTriggeredActor* pActor, DWORD dwOffset)
{
    return *(T*)((BYTE*)pActor + dwOffset);
}

} // namespace

// sub_640D30. The element type of the vector +0x4C comes with the class.
void TriggeredActor_Reset(CTriggeredActor* pActor)
{
    TriggeredActor_Member<DWORD>(pActor, 0x48) = 0;
    TriggeredActor_Member<DWORD>(pActor, 0x94) = 0;
    TriggeredActor_Member<DWORD>(pActor, 0x40) = 0;
    TriggeredActor_Member<DWORD>(pActor, 0x44) = 0;
    TriggeredActor_Member<DWORD>(pActor, 0x98) = 0;
    std::vector<DWORD>& vec = TriggeredActor_Member<std::vector<DWORD> >(pActor, 0x4C);
    vec.erase(vec.begin(), vec.end());
}

// sub_641160
DWORD TriggeredActor_PopQueued(CTriggeredActor* pActor)
{
    DWORD dwResult = 0;
    std::deque<DWORD>& queue = TriggeredActor_Member<std::deque<DWORD> >(pActor, 0x70);
    if (!queue.empty())
    {
        dwResult = queue.front();
        queue.pop_front();
    }
    return dwResult;
}

// sub_641F40: the key is looked up twice.
std::string* TriggerData_FindValue(const std::string& strKey, void* pData)
{
    TriggerParamMap& params = *(TriggerParamMap*)((BYTE*)pData + 4);
    if (params.find(strKey) == params.end())
        return NULL;
    return &params.find(strKey)->second;
}
