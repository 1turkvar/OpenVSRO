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

// GS38: sub_4FD7E0 is CGObjPC_COSManager::GetRideID.
// sub_570010 (stream in eax, quest manager pushed; GObjPC_QuestManager.cpp); sub_579A60
// (stream in eax, spot manager in ecx; GObjPC_SpotManager.cpp, returns the stream); GS63:
// sub_59D040 (CGCharSkillBlock::WriteSkillListToStream); GS103: sub_69E530 (stream in eax; block,
// mode pushed): their parts of the mode 1 stream (slot 294).
void QuestManager_WriteToStream(CByteStream* pStream, CGObjPC_QuestManager* pMgr);
CByteStream* SpotManager_WriteToStream(CByteStream* pStream, CGObjPC_SpotManager* pMgr);
void PCBlock22C0_WriteToStream(CByteStream* pStream, PC_BLOCK_22C0* pBlock, int nMode);
// sub_60E370: PC_TRIJOB_BLOCK::WriteToStream (GObjPC.h).
// sub_645B70: CFlagWorldManager::WriteToStream (FlagWorld.h).
// sub_669F00: CBattleArenaManager::WriteToStream (BattleArena.h).
