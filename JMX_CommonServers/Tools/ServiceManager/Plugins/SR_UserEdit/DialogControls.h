#pragma once

#include <windows.h>
#include <stddef.h>
#include <stdlib.h>
#include <string>

#include "Tools/ServiceManager/Framework/SMLog.h"

struct UserEditColumn
{
    const char* name;
    int width;
    int alignment;
};

void FillUserEditShards(HWND combo, int selection);
void AddUserEditComboItem(HWND combo, const char* name, LPARAM data);
void AddUserEditColumns(HWND list, const UserEditColumn* columns, size_t count);
LRESULT SelectUserEditComboString(HWND combo, const char* text);

// Lectura del texto de un campo numérico, compartida por las páginas y los diálogos. El original
// tiene un cuerpo por ancho de destino: 0x1000FE90 (BYTE), 0x10010000 (WORD) y 0x100100B0
// (DWORD) y su copia 0x1001C4F0 (int) convierten con atol, y 0x1000FF40 (__int64) con
// _atoi64. Solo acepta
// "-0123456789" ("[%s] - Not Numeric!" en otro caso). El texto exacto "0" vale 0; cualquier otro
// tiene que dar un valor distinto de cero (el texto vacío se rechaza sin mensaje).
template <typename T>
bool ReadUserEditNumber(const std::string& text, T& number)
{
    if (text.find_first_not_of("-0123456789") != std::string::npos)
    {
        SMLog(SM_LOG_WARNING, "[%s] - Not Numeric!", text.c_str());
        return false;
    }
    if (text == "0")
    {
        number = 0;
        return true;
    }
    // BUG(SMCUE-002): la conversión trunca al ancho de destino antes de comprobar el cero.
    if (sizeof(T) == sizeof(__int64))
        number = static_cast<T>(_atoi64(text.c_str()));
    else
        number = static_cast<T>(atol(text.c_str()));
    return number != 0;
}
