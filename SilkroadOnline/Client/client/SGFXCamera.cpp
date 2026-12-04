#include "SGFXCamera.h"

// 0xBAE0A0
SGFXCamera::SGFXCamera()
{
    fNear = 1.0f;
    dwMode = 2;
    bPerspective = 1;
    fFar = 500000.0f;
    fFovDegrees = 60.0f;
}
