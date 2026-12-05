#pragma once

// AsyncTextureList.h: the textures that are still being fetched (free functions and globals, sro_client
// 0x4FFB50 and the globals 0xEE7604 / 0xEE7634; no names in the binary, names ours).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LSet

class CFTPRuntimeTexture;

// 0x00EE7634: the runtime textures waiting for their download (CFTPRuntimeTexture, 0xEE763C = its size).
extern LSet<CFTPRuntimeTexture*>::Type g_setAsyncTextures;

// 0x4FFB50 (cdecl, every frame of the mission update): counts the timeouts of the waiting textures down by
// dwElapsedMs. A texture that has its picture loaded leaves the list; one whose timeout runs out is queued
// for the download thread again and gets 60000 ms. Does nothing without textures or without elapsed time.
void UpdateAsyncObjects(DWORD dwElapsedMs);
