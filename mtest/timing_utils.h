#pragma once
#include <Windows.h>
#include <stdint.h>


namespace MouseTimingUtils {
	// Function declarations
	uint64_t GetPerformanceCounter();
	uint64_t GetPerformanceFrequency();
	DWORD CalculateGCD(DWORD a, DWORD b);
	uint64_t GetHighPrecisionTicks();
	double NanosecondsToHertz(double nanoseconds);
}