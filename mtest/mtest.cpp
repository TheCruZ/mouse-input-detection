#include <windows.h>
#include <stdint.h>
#include <locale>
#include <chrono>
#include <thread>
#include <memory>
#include <vector>
#include "logger.h"
#include "mouse_scanner.h"
#include "timing_utils.h"

typedef unsigned _int64 QWORD;

/**
 * Main function that configures and executes mouse monitoring
 * Registers RAW INPUT devices and processes events in a main loop
 */
void StartMouseMonitoring()
{
    // Configure RAW INPUT device for mouse
    RAWINPUTDEVICE setupData[1];
    setupData[0].usUsagePage = 0x01;                    // Generic usage page
    setupData[0].usUsage = 0x02;                        // Mouse
    setupData[0].dwFlags = RIDEV_INPUTSINK;             // Receive events even when not in focus
    setupData[0].hwndTarget = CreateWindowEx(0, TEXT("Message"), NULL, 0, 0, 0, 0, 0, 
                                           HWND_MESSAGE, NULL, NULL, NULL);
    
    if (!RegisterRawInputDevices(setupData, ARRAYSIZE(setupData), sizeof(setupData[0])))
    {
        LOG("Error: Could not register RAW INPUT devices\n");
        return;
    }
    
    // Set high priority for current thread
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    
    // Get initial list of input devices
    MouseScanner::selectedDevice = MouseScanner::GetInputDevices();
    
    if (MouseScanner::selectedDevice.size() == 1)
    {
        LOG("Primary input device selected automatically\n");
    }
    
    LOG("Starting mouse monitoring... (Press F10 to stop)\n");
    
    // Variables for RAW INPUT processing
    uint64_t lastRawInputPoll = 0;
	std::vector<uint32_t> rawInputBuffer(24); // Initial buffer (96 bytes around 4 RAWINPUT structures) 

    // Main monitoring loop
    while (!GetAsyncKeyState(VK_F10))
    {

        UINT size, count, total = 0;
        RAWINPUT* input = reinterpret_cast<RAWINPUT*>(rawInputBuffer.data());
        
        // Call GetRawInputBuffer in loop until no more events are returned
        while (true)
        {
            size_t remainingBytes = rawInputBuffer.size() * sizeof(uint32_t) - (reinterpret_cast<BYTE*>(input) - reinterpret_cast<BYTE*>(rawInputBuffer.data()));
            size = static_cast<UINT>(remainingBytes);
            count = GetRawInputBuffer(input, &size, sizeof(RAWINPUTHEADER));

            if (count == 0) {
				// No more events
                break;
            }
            
            if (count == static_cast<UINT>(-1)) // Error occurred
            {
                // Needs more buffer
				auto lastError = GetLastError();
                if (lastError == ERROR_INSUFFICIENT_BUFFER)
                {
					const size_t BUFFER_INCREMENT = 24; // 96 bytes (around 4 RAWINPUT structures)
                    size_t oldSize = rawInputBuffer.size();
                    size_t inputOffset = reinterpret_cast<BYTE*>(input) - reinterpret_cast<BYTE*>(rawInputBuffer.data());
                    
                    rawInputBuffer.resize(oldSize + BUFFER_INCREMENT);
                    
                    // Update pointer after resize
                    input = reinterpret_cast<RAWINPUT*>(reinterpret_cast<BYTE*>(rawInputBuffer.data()) + inputOffset);
                }
                else
                {
					LOG("Error: GetRawInputBuffer failed with error %lu\n", lastError);
					break;
				}
            }
            else
            {
				// Total events retrieved into rawInputBuffer
                total += count;
                
				// Advance to end of buffer
                while (count--) {
                    input = NEXTRAWINPUTBLOCK(input);
                }
            }
        }
        if (total == 0) {
            continue;
        }
        
        // Process events if any were obtained
        uint64_t currentTime = MouseTimingUtils::GetHighPrecisionTicks();
        uint64_t timestamp, increment;
        uint64_t timeDelta = (currentTime - lastRawInputPoll);
            
        // Calculate timestamps for multiple events
        if (total > 1 && timeDelta <= MouseScanner::MAX_TIMESTAMP_DELTA)
        {
            timestamp = lastRawInputPoll;
            increment = timeDelta / total;
			//LOG("Calculating increment of %lld ms for %d events\n", increment / 1000000, total);
        }
        else
        {
            timestamp = currentTime;
            increment = 0;
        }
		//LOG("Time delta is %lld ms for %d events\n", timeDelta / 1000000, total);
            
        // Avoid processing if there's no valid increment for multiple events
        if (increment == 0 && total > 1)
        {
            lastRawInputPoll = currentTime;
            continue;
        }
            
        RAWINPUT* currentInput = reinterpret_cast<RAWINPUT*>(rawInputBuffer.data());
        // Process each RAW INPUT event
        for (UINT i = 0; i < total; ++i)
        {
            timestamp += increment;
                
            // Process only mouse events if not the first iteration
            if (currentInput->header.dwType == RIM_TYPEMOUSE && lastRawInputPoll)
            {
                MouseScanner::HandleRawInput(timestamp, currentInput);
            }

            currentInput = NEXTRAWINPUTBLOCK(currentInput);
        }
            
        lastRawInputPoll = currentTime;
    }
    
    LOG("Mouse monitoring stopped\n");
}

/**
 * Main program function
 * Initializes the mouse monitoring system
 */
int main()
{
    LOG("=== Mouse/Aimbot Detector ===\n");
    LOG("Starting detection system...\n\n");



   // auto testThread = std::thread([]() {
   //     while (true) {
   //         std::this_thread::sleep_for(std::chrono::seconds(5));
   //           
			//// Generate 5 absolute movements
   //         for (int i = 0; i < 5; i++) {
   //             INPUT input = { 0 };
   //             input.type = INPUT_MOUSE;
   //             input.mi.dx = i * (65536 / GetSystemMetrics(SM_CXSCREEN));
   //             input.mi.dy = i * (65536 / GetSystemMetrics(SM_CYSCREEN));
   //             input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
   //             SendInput(1, &input, sizeof(INPUT));
   //         }
			//// Generate 5 relative movements
   //         for (int i = 0; i < 5; i++) {
   //             INPUT input = { 0 };
   //             input.type = INPUT_MOUSE;
   //             input.mi.dx = 10; // Move 10 units in X
   //             input.mi.dy = 10; // Move 10 units in Y
   //             input.mi.dwFlags = MOUSEEVENTF_MOVE;
			//	SendInput(1, &input, sizeof(INPUT));
   //         }
   //     }
   // });


    // Start main mouse monitoring
    StartMouseMonitoring();

    LOG("\nProgram completed successfully.\n");
    return 0;
}