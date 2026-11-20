#include "GameServer/Game.h"

#include <string>
#include <stdarg.h>
#include <string.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/MapFind.h"

// The GM commands the shard manager passes on (0x780B): {DWORD, DWORD JID of the GM, WORD
// command, arguments}. The answer 0xB80B {DWORD, JID, command, result} goes back for the
// commands 1, 8 and 31 when they found their target; every command with a log text is written
// to the GM's command log.

namespace
{

// StringCchPrintfA_wrap (0x425F70) is a plain StringCchPrintfA; each of the eight calls of the
// command handler tests the result and asserts when it is not 0 (inlined here).
void FormatChecked(char* pszDest, size_t cchDest, const char* pszFormat, ...)
{
    va_list args;
    va_start(args, pszFormat);
    if (StringCchVPrintfA(pszDest, cchDest, pszFormat, args) != S_OK)
        BSAssertFail();
    va_end(args);
}

// The 12-byte position block of the commands 17 and 18 (sub_4240A0, CMsg::Read of 12 bytes).
struct GM_POS
{
    float   x;
    float   y;
    float   z;
};

// sub_4115D0: the place of an object (+0x7C).
GOBJ_PLACE CopyPlace(CGObj* pObj)
{
    return GObj_Place(pObj);
}

} // namespace

// sub_4154D0 (packet in ecx, game pushed)
void CGame::OnGMCommand(CMsg* pMsg)
{
    BOOL bNoAnswer = FALSE;
    DWORD dwValue = pMsg->ReadForwardOnly<DWORD>();
    DWORD dwJID = pMsg->ReadForwardOnly<DWORD>();
    DWORD dwCommand = pMsg->ReadForwardOnly<WORD>();
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0xB80B);
    pOut->WriteBytes(&dwValue, 4);
    pOut->WriteBytes(&dwJID, 4);
    pOut->WriteBytes(&dwCommand, 2);
    char szLog[1024];
    memset(szLog, 0, sizeof(szLog));
    CGObjPC* pGM = MapFindValue(m_mapPCByJID, dwJID);

    BOOL bSend = FALSE;
    switch ((short)dwCommand)
    {
    case 1:
    {
        // FindPlayer: the name, the text of the player's +0x128 block and the position.
        std::string strName;
        *pMsg >> strName;
        CGObjPC* pPC = Game_FindPCByName(strName.c_str());
        BOOL bFound = FALSE;
        const std::string* pText = pPC ? GObjChar_GetBlock128Name(pPC, &bFound) : NULL;
        if (pPC && bFound)
        {
            GOBJ_PLACE place = CopyPlace((CGObj*)pPC);
            char szText[516];
            FormatChecked(szText, 0x200, "Pos of %s: %s (%.2f, %.2f, %.2f)", strName.c_str(),
                          pText->c_str(), (double)place.x, (double)place.y, (double)place.z);
            *pOut << (const char*)szText;
            FormatChecked(szLog, 0x400, "FindPlayer: %s", szText);
        }
        else
        {
            bNoAnswer = TRUE;
        }
        bSend = TRUE;
        break;
    }
    case 3:
    {
        std::string strName;
        *pMsg >> strName;
        CGObjPC* pPC = Game_FindPCByName(strName.c_str());
        if (pPC)
        {
            GObjChar_ReturnToTown((CGObjChar*)pPC, 0);
            FormatChecked(szLog, 0x400, "MoveTargetToTown: %s", GObjPC_GetName(pPC));
        }
        break;
    }
    case 8:
    {
        std::string strName;
        *pMsg >> strName;
        CGObjPC* pPC = Game_FindPCByName(strName.c_str());
        if (pPC)
        {
            GOBJ_PLACE place = CopyPlace((CGObj*)pPC);
            pOut->WriteBytes(&place.wRegionID, 2);
            pOut->WriteBytes(&place.x, 4);
            pOut->WriteBytes(&place.y, 4);
            pOut->WriteBytes(&place.z, 4);
            GOBJ_POSITION pcPos;
            DWORD dwWorldID = GObjPC_GetPosition(pPC, &pcPos)->wGameWorldID;
            pOut->WriteBytes(&dwWorldID, 2);
            FormatChecked(szLog, 0x400,
                          "MoveToPlayer: %s [WorldID(%d), RegionID(%d), (%f, %f, %f)]",
                          GObjPC_GetName(pPC), (WORD)dwWorldID, place.wRegionID, (double)place.x,
                          (double)place.y, (double)place.z);
        }
        else
        {
            bNoAnswer = TRUE;
        }
        bSend = TRUE;
        break;
    }
    case 10:
    {
        BYTE byHour = pMsg->ReadForwardOnly<BYTE>();
        SetHour(byHour);
        FormatChecked(szLog, 0x400, "SetTime: %d", byHour);
        break;
    }
    case 17:
    {
        // Recall a character: {string name, WORD region, position, DWORD world / instance}.
        std::string strName;
        DWORD dwWorldRegion = MAKELONG(1, 1);
        WORD wRegionID;
        GM_POS pos;
        *pMsg >> strName;
        pMsg->Read(wRegionID);
        pMsg->Read(pos);
        pMsg->Read(dwWorldRegion);
        CGObjPC* pPC = GetSingleton_CGame()->FindPCByName(strName.c_str());
        if (pPC)
            GObjChar_MoveTo((CGObjChar*)pPC, &dwWorldRegion, wRegionID, pos.x, pos.y, pos.z, 2);
        FormatChecked(szLog, 0x400, "Recall Charactor[%s] To REGION[%d] POS[%.2f,%.2f,%.2f]",
                      strName.c_str(), wRegionID, (double)pos.x, (double)pos.y, (double)pos.z);
        break;
    }
    case 18:
    {
        // Recall a guild: {DWORD guild ID, WORD region, position}.
        DWORD dwGuildID;
        WORD wRegionID;
        GM_POS pos;
        pMsg->Read(dwGuildID);
        pMsg->Read(wRegionID);
        pMsg->Read(pos);
        std::string strGuild;
        CGuild* pGuild = GuildManager_FindGuild(GetSingleton_CGuildManager(), dwGuildID);
        if (pGuild)
        {
            DWORD dwWorldRegion = MAKELONG(1, 1);
            Guild_Recall(pGuild, &pos.x, &dwWorldRegion, wRegionID);
            Guild_GetName(pGuild, &strGuild);
            FormatChecked(szLog, 0x400, "Recall Guild[%s] To REGION[%d] POS[%.2f,%.2f,%.2f]",
                          strGuild.c_str(), wRegionID, (double)pos.x, (double)pos.y,
                          (double)pos.z);
        }
        break;
    }
    case 31:
    {
        // MoveToNPC: the first object with the code name, unless its game world's reference
        // has the BYTE +0x20 set (the world is not checked for NULL).
        bNoAnswer = TRUE;
        std::string strCodeName;
        *pMsg >> strCodeName;
        if (strCodeName.size())
        {
            CGObj* pObj = GetSingleton_CGame()->FindObjectByCodeName(strCodeName);
            if (pObj)
            {
                GOBJ_PLACE place = CopyPlace(pObj);
                GOBJ_POSITION objPos;
                DWORD dwWorldID = GObjChar_GetPosition((CGObjChar*)pObj, &objPos)->wGameWorldID;
                CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(),
                                                            (WORD)dwWorldID);
                if (!GameWorld_GetRef(pWorld)[0x20])
                {
                    pOut->WriteBytes(&place.wRegionID, 2);
                    pOut->WriteBytes(&place.x, 4);
                    pOut->WriteBytes(&place.y, 4);
                    pOut->WriteBytes(&place.z, 4);
                    pOut->WriteBytes(&dwWorldID, 2);
                    bNoAnswer = FALSE;
                    FormatChecked(szLog, 0x400,
                                  "MoveToNPC: %s [WorldID(%d), RegionID(%d), (%f, %f, %f)]",
                                  GObjPC_GetName((CGObjPC*)pObj), (WORD)dwWorldID,
                                  place.wRegionID, (double)place.x, (double)place.y,
                                  (double)place.z);
                }
            }
        }
        bSend = TRUE;
        break;
    }
    default:
        break;
    }

    if (bSend && !bNoAnswer)
        MainProcess_SendToShardManager(pOut);
    else
        g_pBSNet->ReleaseMsg(pOut);

    if (pGM)
    {
        std::string strLog(szLog, strlen(szLog));
        GObjPC_LogGMCommand(&strLog, pGM);
    }
}
