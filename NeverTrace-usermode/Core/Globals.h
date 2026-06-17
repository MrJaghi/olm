#pragma once
#include <Windows.h>
#include "MemoryMgr.h"

template <typename T>
inline bool GetDataAddressWithOffset(const DWORD64& Address, DWORD Offset, T& Data)
{
	if (Address == 0)
		return false;

	// REMOVED RETRY LOOP WITH SLEEP - CAUSED LAG
	if (memoryManager.ReadMemory<T>(Address + Offset, Data))
		return true;

	return false;
}