#pragma once
#include <Windows.h>
#include <vector>
#include <stdint.h>

/**
 * Structure that stores information about a mouse device
 */
struct MouseInfo
{
    HANDLE handle;          // Device handle
    uint64_t totalCalls;       // Total number of registered calls
    uint64_t timestamp;        // Timestamp of last activity
};

/**
 * Namespace that contains scanning and detection logic
 */
namespace MouseScanner
{
    // Configuration constants
    static const uint64_t HIGH_FREQUENCY_THRESHOLD = 500000;      // 500,000 ns (2000 Hz)
    static const int MIN_CALLS_FOR_PRIMARY = 10;               // Minimum calls for primary device
    static const int MAX_SWAP_ATTEMPTS = 10;                   // Maximum swap attempts
    static const uint64_t MAX_TIMESTAMP_DELTA = 100000000;        // 100ms in nanoseconds

    // selectedDevice stores 1 single device that will be chosen but is a vector because in case of not finding the device that generated a RAW INPUT event
    // the complete device list will be updated and the one with the most calls will be selected, leaving it again as 1 single device
    extern std::vector<MouseInfo> selectedDevice;

    // Function declarations
    void HandleRawInput(uint64_t timestamp, RAWINPUT* input);
    void SelectPrimaryDevice(uint64_t timestamp);
    bool ValidateMouseDevice(RAWINPUT* input, uint64_t timestamp);
    void CheckForEmptyPacket(RAWINPUT* input, uint64_t timestamp);
    void HandleInvalidDevice(RAWINPUT* input, uint64_t timestamp, int& swapMouseCounter);
    std::vector<MouseInfo> GetInputDevices();
}