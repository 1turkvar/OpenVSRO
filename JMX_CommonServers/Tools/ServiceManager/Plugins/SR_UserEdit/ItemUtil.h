#pragma once

#include <windows.h>
#include <map>
#include <string>

#include "ItemRecord.h"

class CMsg;
namespace ServerFramework { class CMassiveMsg; }

// Textos de objeto compartidos por Char Item, Guild Item y los diálogos de objeto.

// 0x10010D00: nombre del objeto de ItemData (texto de NameStrID128); los equipos (TypeID1 3,
// TypeID2 1, sin Bionic) con Rarity 2 llevan detrás "^2(RARE)^0". Vacío si no existe.
std::string GetUserEditItemName(DWORD refItemID);

enum UserEditItemStorage
{
    USER_EDIT_INVENTORY,
    USER_EDIT_AVATAR,
    USER_EDIT_CHEST,
    USER_EDIT_GUILD_CHEST
};

enum UserEditItemOperation
{
    USER_EDIT_ITEM_DELETE = 1,
    USER_EDIT_ITEM_ADD,
    USER_EDIT_ITEM_UPDATE,
    USER_EDIT_ITEM_GOLD
};

BYTE GetUserEditItemEditor(UserEditItemStorage storage);
CMsg* AllocUserEditItemRequest(WORD shardID, BYTE operation, BYTE editor, BYTE method);
bool ReadUserEditItemUpdate(ServerFramework::CMassiveMsg& message, BYTE operation);

class UserEditItemList
{
public:
    UserEditItemList();
    void Attach(HWND list);
    void Clear();
    void Load(ServerFramework::CMassiveMsg& message, UserEditItemStorage storage);
    const UserEditItemRecord* First() const;
    const UserEditItemRecord* Selected() const;
    bool AddReply(ServerFramework::CMassiveMsg& message, UserEditItemRecord record,
                  UserEditItemStorage storage);
    void Remove(BYTE slot);
    void Replace(const UserEditItemRecord& record, UserEditItemStorage storage);
    LRESULT Draw(HWND dialog, LPARAM data) const;

private:
    typedef std::map<BYTE, UserEditItemRecord> Records;
    void AppendRow(const UserEditItemRecord& record, UserEditItemStorage storage);
    BYTE ReadSlot(int index) const;

    HWND m_list;
    Records m_records;
};
