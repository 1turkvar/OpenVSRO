#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_Stream.cpp: CGObjPC slots 291 .. 294 and 310.

class CByteStream;
class CGObjPC;
class CGCharSkillBlock;
class CGObjPC_COSManager;
class CGObjPC_QuestManager;
class CGObjPC_SpotManager;
class CFlagWorldManager;
class CBattleArenaManager;
struct PC_TRIJOB_BLOCK;
struct PC_BLOCK_22C0;

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Stream.cpp calls

// GS38: sub_4FD7E0 (manager in eax): the game ID of the ridden COS, 0 without one.
DWORD COSManager_GetRideID(CGObjPC_COSManager* pMgr);
// GS57: sub_570010 (stream in eax, quest manager pushed); GS58: sub_579A60 (stream in eax, spot
// manager in ecx); GS63: sub_59D040 (stream in esi, skill block pushed); GS103: sub_69E530
// (stream in eax; block, mode pushed): their parts of the mode 1 stream (slot 294).
void QuestManager_WriteToStream(CByteStream* pStream, CGObjPC_QuestManager* pMgr);
void SpotManager_WriteToStream(CByteStream* pStream, CGObjPC_SpotManager* pMgr);
void SkillBlock_WriteToStream(CByteStream* pStream, CGCharSkillBlock* pBlock);
void PCBlock22C0_WriteToStream(CByteStream* pStream, PC_BLOCK_22C0* pBlock, int nMode);
// GS80: sub_60E370 (block in edi, stream in esi, mode pushed): the trijob block (slot 293).
void TrijobBlock_WriteToStream(PC_TRIJOB_BLOCK* pBlock, CByteStream* pStream, int nMode);
// GS90: sub_645B70 (stream in eax, player in ebx, manager pushed): the flag world data of the
// player.
void FlagWorldManager_WriteToStream(CByteStream* pStream, CGObjPC* pPC, CFlagWorldManager* pMgr);
// GS96: sub_669F00 (player in eax; manager, stream pushed): the arena data of the player; 0
// when the player is not in an arena.
BOOL BattleArenaManager_WriteToStream(CGObjPC* pPC, CBattleArenaManager* pMgr,
                                      CByteStream* pStream);
