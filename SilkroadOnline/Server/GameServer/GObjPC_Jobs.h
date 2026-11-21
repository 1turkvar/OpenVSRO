#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <string>

// GObjPC_Jobs.cpp: CGObjPC slots 157 and 320 and the job helpers of 0x4E7210 .. 0x4E7350.
// GameDBJob_Post (sub_4E7350) is declared in BuyBackList.h, GObjPC_SendError (sub_4E7250) in
// GameWorldExtern.h, GObjPC_ApplyRepair (sub_4E7210) in GObjNPCNPC.h.

class CGObjChar;
class CGObjPC;
class CGObjPC_COSManager;
class CGObjPC_QuestManager;
struct PC_TRIJOB_BLOCK;

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Jobs.cpp, not declared elsewhere yet

// sub_4E72A0 (out in esi, player in edi, ID pushed; the NPC requests 0x511860 .. 0x513190): the
// NPC of the ID the player talks to; 1, 0x1C0D when the NPC has no relation to the player, or
// the error of the find.
WORD GObjPC_FindInteractionNPC(CGObjPC* pPC, CGObjChar** ppNPC, DWORD dwTargetID);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Jobs.cpp calls (slot 320)

// GS38: sub_4FC770 (manager in eax; list, mask, game ID pushed): the statements of the COS.
void COSManager_CollectUpdateQueries(CGObjPC_COSManager* pMgr, std::list<std::string>* pList,
                                     int nMask, DWORD dwGameID);
// GS56: sub_56FDF0 (list in ecx, quest manager pushed).
void QuestManager_CollectUpdateQueries(std::list<std::string>* pList,
                                       CGObjPC_QuestManager* pMgr);
// GS80: sub_60E240 (block in ecx, list in edx).
void TrijobBlock_CollectUpdateQueries(PC_TRIJOB_BLOCK* pBlock, std::list<std::string>* pList);
