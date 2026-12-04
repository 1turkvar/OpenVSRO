#pragma once

// The spline helpers of the key tracks (SCameraVecTrack / SCameraScalarTrack): free C functions in the
// binary (still unported, index kind "free"); leaf float math, declared here as typed cdecl externs and
// stored in each track's function pointers.

// vec3 Catmull-Rom sampler: out = spline(p0,p1,p2,p3) at t in [0,1]; the first arg (the track) is unused.
float* sub_4E0920(void* pTrack, float t, float* pOut,
                  float* p0, float* p1, float* p2, float* p3);   // 0x4E0920 (CatmullRom, vec3)
// scalar Catmull-Rom sampler, same shape into a single float.
float* sub_4DF7D0(void* pTrack, float t, float* pOut,
                  float* p0, float* p1, float* p2, float* p3);   // 0x4DF7D0 (CatmullRom, scalar)
// angle pre-processor: unwraps the 4 control-point angles in place so interpolation takes the short arc.
void   sub_4DEEE0(float* p0, float* p1, float* p2, float* p3);   // 0x4DEEE0 (UnwrapAngleKeys)

typedef float* (*PFN_CamKeyInterp)(void* pTrack, float t, float* pOut,
                                   float* p0, float* p1, float* p2, float* p3);
typedef void   (*PFN_CamKeyPrepare)(float* p0, float* p1, float* p2, float* p3);
