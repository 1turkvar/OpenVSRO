#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

class CGObjPC;
class CMsg;
class CManager_D6A9AC;
class CGameWorldMgr;

// GObjPC_GMCommand.cpp (part 43; the original source is GObjPC_MsgHandler_SpecialCommand.cpp):
// the GM commands a player sends (0x7010, answer 0xB010 {1, command, ...} / {2, error} or
// {2, command}). Slot 397 decides whether the player may use the command (0x1403 otherwise).
// Commands about a player who is not on this game server go to the shard manager as 0x7808
// {0x7010, JID, command, arguments}. The log text of the command goes to GObjPC_LogGMCommand.

// sub_51DE90 (__thiscall player, request pushed)
void GObjPC_OnGMCommandReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS44 (ED_Job, the jobs of the event daemon), GS81 (the event daemon manager
// 0xD6A9AC) and GS77 (the game world manager)

class ED_Job;
// operator new(0x40) and ED_Job::ctor (sub_5235D0); NULL when the allocation fails.
ED_Job* ED_Job_Create();
// slot 1 (+4): the job from the request; FALSE on failure.
BOOL ED_Job_ReadFromMsg(ED_Job* pJob, CMsg* pMsg);
// The name of the job (std::string +0x08).
const char* ED_Job_GetName(ED_Job* pJob);
// sub_520330 (job in esi; between the dump parts 42 and 43): the job is destroyed and freed.
void ED_Job_Delete(ED_Job* pJob);
// CEventDaemonMgr::CheckEventJobValidity_wrap (job in eax; manager, world / layer pushed): the
// job is registered; FALSE when it is not valid.
BOOL EventDaemonMgr_CheckEventJobValidity(ED_Job* pJob, CManager_D6A9AC* pMgr,
                                          DWORD dwWorldLayer);
// sub_6120D0 (manager, name by value): the job of the name is unregistered.
void EventDaemonMgr_UnregisterJob(CManager_D6A9AC* pMgr, std::string strName);
// sub_5F7520 (player in edi, key in esi, manager in ebx): the player enters the instance of
// the key; 1 on success.
WORD GameWorldMgr_Sub5F7520(CGObjPC* pPC, const DWORD* pdwKey, CGameWorldMgr* pMgr);
// sub_5F9A20 (name in ecx; world / layer, JID pushed; the manager is asserted by the caller):
// 1 on success.
int GameWorldMgr_Sub5F9A20(const std::string* pName, DWORD dwWorldLayer, DWORD dwJID);
