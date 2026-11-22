#include "NavMesh_new/RTNavMeshObj.h"

BOOL SNavBuildRecord3C::IsFree() const
{
    return (!byKind || byKind == 4) && !byUsed;
}

BOOL SNavBuildRecord8C::IsFree() const
{
    return !wLink && !byUsed;
}

BOOL NavBuild_SameCorners(DWORD dwA0, DWORD dwA1, DWORD dwA2, DWORD dwB0, DWORD dwB1,
                          DWORD dwB2)
{
    // BUG(GS-1970): every corner is compared with every corner and all tests are joined with
    // "and", so only six equal values match (a test per corner joined with "or" was meant).
    return dwB0 == dwA0 && dwB0 == dwA1 && dwB0 == dwA2
        && dwB1 == dwA0 && dwB1 == dwA1 && dwB1 == dwA2
        && dwB2 == dwA0 && dwB2 == dwA1 && dwB2 == dwA2;
}
