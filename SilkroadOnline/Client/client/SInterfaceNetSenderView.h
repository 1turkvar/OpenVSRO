#pragma once

#include <windows.h>

// SInterfaceNetSenderView: the object at 0xEECBF4 the interface packets are sent through (index:
// "InterfaceNetSender", members of owner free). Unported; a view with the one method used here.
struct SInterfaceNetSenderView
{
    // 0x81EDA0 (index SendOp70EA): request 0x70EA with the 8-byte mask of the shown event guides.
    void SendGuideShownMask(unsigned __int64 qwMask);
    // 0x822C30 (index SendOp74DF): request 0x74DF with the two words (CIFConfirmReputationGuide: 1, 0).
    void SendOp74DF(int nArg1, int nArg2);
};

extern SInterfaceNetSenderView g_InterfaceNetSender;   // 0xEECBF4
