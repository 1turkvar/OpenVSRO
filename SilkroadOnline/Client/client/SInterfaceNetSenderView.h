#pragma once

#include <windows.h>

// SInterfaceNetSenderView: the object at 0xEECBF4 the interface packets are sent through (index:
// "InterfaceNetSender", members of owner free). Unported; a view with the one method used here.
struct SInterfaceNetSenderView
{
    // 0x81EDA0 (index SendOp70EA): request 0x70EA with the 8-byte mask of the shown event guides.
    void SendGuideShownMask(unsigned __int64 qwMask);
};

extern SInterfaceNetSenderView g_InterfaceNetSender;   // 0xEECBF4
