#include "NavMesh_new/RTNavMeshObj.h"

// In the binary linked in the RTNavCellTri.cpp range (0x9C0050).
SNavBuildRecord3C::SNavBuildRecord3C()
{
    by34 = 0;
    adw04[4] = 0;
    adw04[0] = 0;
    adw04[1] = 0;
    adw04[2] = 0;
    adw04[3] = 0;
    byUsed = 0;
}

BOOL SNavBuildRecord3C::IsFree() const
{
    return (!byKind || byKind == 4) && !byUsed;
}

// The checked index (STL_vector_Xran_285) cannot fail inside the count.
short SNavBuildRecord3C::IndexOf(const std::vector<SNavBuildRecord3C>* pVec,
                                 const SNavBuildRecord3C* pRecord)
{
    int nCount = (int)pVec->size();
    for (int i = 0; i < nCount; ++i)
    {
        if (&pVec->at(i) == pRecord)
            return (short)i;
    }
    return -1;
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
