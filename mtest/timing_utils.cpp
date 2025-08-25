#include "timing_utils.h"

namespace MouseTimingUtils {
    /**
     * Gets the high precision performance counter
     * @return Counter value in ticks
     */
    uint64_t GetPerformanceCounter()
    {
        LARGE_INTEGER counter;
        QueryPerformanceCounter(&counter);
        return counter.QuadPart;
    }

    /**
     * Gets the performance counter frequency
     * @return Frequency in ticks per second
     */
    uint64_t GetPerformanceFrequency()
    {
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        return frequency.QuadPart;
    }

    /**
     * Calculates the Greatest Common Divisor using Euclid's algorithm
     * @param a First number
     * @param b Second number
     * @return GCD of a and b
     */
    DWORD CalculateGCD(DWORD a, DWORD b)
    {
        return (b == 0) ? a : CalculateGCD(b, a % b);
    }

    /**
     * Gets high precision timestamp in nanoseconds
     * Uses Windows performance counter for maximum precision
     * @return Elapsed time since start in nanoseconds
     */
    uint64_t GetHighPrecisionTicks()
    {
        // Static variables to optimize repetitive calculations
        static uint64_t tickStart = GetPerformanceCounter();
        static uint64_t tickFreq = GetPerformanceFrequency();
        static DWORD gcd = CalculateGCD(1000000000LL, static_cast<DWORD>(tickFreq));
        static uint64_t tickNumeratorNs = (1000000000LL / gcd);
        static DWORD tickDenominatorNs = static_cast<DWORD>(tickFreq / gcd);

        // Calculate elapsed time since start
        uint64_t elapsedTicks = GetPerformanceCounter() - tickStart;

        // Convert to nanoseconds avoiding overflow
        uint64_t nanoseconds = (elapsedTicks * tickNumeratorNs) / tickDenominatorNs;

        return nanoseconds;
    }

    /**
     * Converts nanoseconds to frequency in Hertz
     * @param nanoseconds Time in nanoseconds
     * @return Frequency in Hz
     */
    double NanosecondsToHertz(double nanoseconds)
    {
        return 1.0 / (nanoseconds / 1e9);
    }

}