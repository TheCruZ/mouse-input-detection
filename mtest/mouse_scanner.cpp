#include "mouse_scanner.h"
#include "logger.h"
#include "timing_utils.h"
#include <iostream>
#include <memory>
#include <vector>

std::vector<MouseInfo> MouseScanner::selectedDevice;

/**
 * Selects the primary device based on the number of calls
 * @param timestamp Current timestamp
 */
void MouseScanner::SelectPrimaryDevice(uint64_t timestamp)
{
    if (selectedDevice.size() <= 1) return;

    MouseInfo primaryDevice{};
    uint64_t maxCalls = 0;

    // Find the device with most calls
    for (const MouseInfo& device : selectedDevice)
    {
        if (device.totalCalls > maxCalls)
        {
            maxCalls = device.totalCalls;
            primaryDevice = device;
        }
    }

    // If a valid primary device was found
    if (maxCalls > MIN_CALLS_FOR_PRIMARY)
    {
        primaryDevice.timestamp = timestamp;
        selectedDevice.clear();
        selectedDevice.push_back(primaryDevice);
        LOG("Primary input device selected\n");
    }
}

/**
 * Validates a mouse device and updates its statistics
 * @param input Raw input from mouse
 * @param timestamp Current timestamp
 * @return true if the device is valid
 */
bool MouseScanner::ValidateMouseDevice(RAWINPUT* input, uint64_t timestamp)
{
    for (MouseInfo& device : selectedDevice) {
        if (device.handle == input->header.hDevice)
        {
            device.totalCalls++;

            // Calculate and display frequency information
            if (device.timestamp > 0)
            {
                uint64_t timeDelta = timestamp - device.timestamp;
                double frequency = MouseTimingUtils::NanosecondsToHertz(static_cast<double>(timeDelta));

                //LOG("Device: 0x%p, timestamp: %lld, hz: [%f]\n", device.handle, timestamp, frequency);

                // Detect abnormally high frequencies
                if (timeDelta < HIGH_FREQUENCY_THRESHOLD)
                {
                    LOG("ALERT! Device: 0x%p with suspicious frequency: %f Hz\n",
                        device.handle, frequency);
                }
            }

            device.timestamp = timestamp;
            return true;
        }
    }

    return false;
}

/**
 * Checks if the mouse packet is empty
 * @param input Raw input from mouse
 * @param timestamp Current timestamp
 */
void MouseScanner::CheckForEmptyPacket(RAWINPUT* input, uint64_t timestamp)
{
    bool isEmpty = true;
    const BYTE* mouseData = reinterpret_cast<const BYTE*>(&input->data.mouse);

    // Check if all RAWMOUSE bytes are zero
    for (size_t i = 0; i < sizeof(RAWMOUSE); ++i)
    {
        if (mouseData[i] != 0)
        {
            isEmpty = false;
            break;
        }
    }

    if (isEmpty)
    {
        LOG("ALERT! Device: 0x%p, timestamp: %lld - Empty packet\n",
            input->header.hDevice, timestamp);
    }
}

/**
 * Handles invalid or unknown mouse devices
 * @param input Raw input from mouse
 * @param timestamp Current timestamp
 * @param swapMouseCounter Counter for swap attempts
 */
void MouseScanner::HandleInvalidDevice(RAWINPUT* input, uint64_t timestamp, int& swapMouseCounter)
{
    // Only process if we have exactly one registered device
    if (selectedDevice.size() != 1) return;

    LOG("Invalid device detected: 0x%p, timestamp: %lld\n",
        input->header.hDevice, timestamp);

    // Increment counter and update device list if necessary
    if (++swapMouseCounter > MAX_SWAP_ATTEMPTS)
    {
        selectedDevice = GetInputDevices();
        swapMouseCounter = 0;
        LOG("Device list updated due to invalid devices\n");
    }
}

/**
 * Main function that handles raw input from mouse
 * @param timestamp Input timestamp
 * @param input Pointer to RAWINPUT structure
 */
void MouseScanner::HandleRawInput(uint64_t timestamp, RAWINPUT* input)
{
    static int swapMouseCounter = 0;

    // Check if it's simulated input (hDevice == 0 indicates mouse_event/SendInput)
    if (input->header.hDevice == nullptr)
    {
        if (RAWMOUSE tmp{}; memcmp(&input->data.mouse, &tmp, sizeof(RAWMOUSE)) == 0) {
            //Probably just some random app sending empty mouse input to keep the cursor alive
            return;
        }

        LOG("Simulated mouse detected from sendinput/mouse_event timestamp: %lld\n", timestamp);
        return;
    }

    // Select primary device if there are multiple devices
    SelectPrimaryDevice(timestamp);

    // Validate input device
    bool deviceFound = ValidateMouseDevice(input, timestamp);
    if (deviceFound)
    {
        // Check for empty packets
        CheckForEmptyPacket(input, timestamp);
        swapMouseCounter = 0; // Reset counter if device is valid
    }
    else
    {
        // Handle invalid devices
        HandleInvalidDevice(input, timestamp, swapMouseCounter);
    }
}

/**
 * Gets the list of all mouse input devices in the system
 * Uses Windows Raw Input API to enumerate devices
 * @return Vector with information about all mouse devices
 */
std::vector<MouseInfo> MouseScanner::GetInputDevices()
{
    std::vector<MouseInfo> devices;

    // Get total number of devices
    UINT deviceCount = 0;
    GetRawInputDeviceList(nullptr, &deviceCount, sizeof(RAWINPUTDEVICELIST));

    if (deviceCount == 0)
    {
        LOG("Warning: No input devices found\n");
        return devices;
    }

    // Use std::vector instead of malloc
    std::vector<RAWINPUTDEVICELIST> deviceList(deviceCount);

    // Get complete device list
    UINT retrievedCount = GetRawInputDeviceList(deviceList.data(), &deviceCount, sizeof(RAWINPUTDEVICELIST));

    if (retrievedCount == static_cast<UINT>(-1))
    {
        LOG("Error: Failed to retrieve device list\n");
        return devices;
    }

    // Filter only mouse type devices
    for (UINT i = 0; i < deviceCount; ++i)
    {
        if (deviceList[i].dwType == RIM_TYPEMOUSE)
        {
            MouseInfo mouseInfo{};
            mouseInfo.handle = deviceList[i].hDevice;
            mouseInfo.totalCalls = 0;
            mouseInfo.timestamp = 0;

            devices.push_back(mouseInfo);

            LOG("Mouse device detected: Handle=0x%p\n",
                mouseInfo.handle);
        }
    }

    LOG("Total mouse devices found: %zu\n", devices.size());
    return devices;
}