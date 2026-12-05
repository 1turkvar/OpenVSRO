#pragma once

#include "BSLib/PoolStl.h"    // LWString

// SWhisperLine (0x38, no RTTI; name ours): a whisper chat line split by CIFChatViewer::
// SeparateWhisperName ("$name message"): the target name and the message. Constructor 0x7AA2F0, copy
// constructor 0x7AA220, destructor 0x7AA140 (the members' own).
struct SWhisperLine
{
    LWString strName;       // +0x00
    LWString strMessage;    // +0x1C
};
C_ASSERT(sizeof(SWhisperLine) == 0x38);
