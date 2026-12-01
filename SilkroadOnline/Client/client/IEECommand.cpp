#include "IEECommand.h"

// Installs the vftable only. The binary's standalone constructor body is dead (no callers); this
// default constructor reproduces the one thing it would do - the vptr store.
IEECommand::IEECommand()
{
}

// 0xC8FC60
void IEECommand::DiscardArgument0(int) {}
// 0xC8FC70
void IEECommand::DiscardArgument1(int) {}

// 0xC8FC80
int IEECommand::ReturnZeroPrimary()
{
    return 0;
}

// 0xC8FC90
int IEECommand::ReturnZeroSecondary()
{
    return 0;
}

// 0xC8FCA0
void IEECommand::DiscardArgument4(int) {}
