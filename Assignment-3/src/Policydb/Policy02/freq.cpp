#include <windows.h>
#include <string>
#include <iostream>
#include <unordered_map>
#include <fstream>
#include <psapi.h>
#include <ctime>

using namespace std;

// Hook handle
HHOOK hHook = NULL;

// Data structures to track access frequency
unordered_map<DWORD, int> accessCounts;        // Count of Ctrl+C/V presses per process
unordered_map<DWORD, time_t> lastAccessTimes; // Last access timestamp per process
unordered_map<DWORD, string> semiUntrustedApps; // List of semi-untrusted applications
unordered_map<DWORD, string> untrustedApps;   // List of untrusted applications

const int SEMI_UNTRUSTED_THRESHOLD = 60;      // Threshold for semi-untrusted
const int UNTRUSTED_THRESHOLD = 75;           // Threshold for untrusted
const int TIME_WINDOW = 7200;                 // Time window in seconds (2 hours)
const int RESET_INTERVAL = 86400;             // Reset interval in seconds (24 hours)

ofstream logFile;                             // Log file handle
time_t lastResetTime = time(NULL);            // Time of last reset

// Get active process ID
DWORD GetActiveProcessId() {
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return 0;

    DWORD processID;
    GetWindowThreadProcessId(hwnd, &processID);
    return processID;
}

// Get process name from process ID
string GetProcessName(DWORD processID) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processID);
    if (!hProcess) return "Unknown";

    char processName[MAX_PATH];
    if (GetModuleFileNameExA(hProcess, NULL, processName, MAX_PATH)) {
        CloseHandle(hProcess);
        return string(processName);
    }
    CloseHandle(hProcess);
    return "Unknown";
}

// Log message to the console and the log file
void LogMessage(const string& message) {
    cout << message << endl;
    if (logFile.is_open()) {
        logFile << message << endl;
    }
}

// Reset the log file and data structures every 24 hours
void ResetLogAndData() {
    time_t currentTime = time(NULL);
    if (currentTime - lastResetTime >= RESET_INTERVAL) {
        // Close and reopen the log file to reset it
        logFile.close();
        logFile.open("clipboard_monitor.log", ios::out | ios::trunc);
        if (!logFile.is_open()) {
            cerr << "Failed to reset log file!" << endl;
            return;
        }

        // Clear data structures
        accessCounts.clear();
        semiUntrustedApps.clear();
        untrustedApps.clear();

        LogMessage("[INFO] Log file and application states reset.");
        lastResetTime = currentTime;
    }
}

// The keyboard hook procedure
LRESULT CALLBACK KeyboardHookProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        KBDLLHOOKSTRUCT* pKeyboard = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
        if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
            if ((pKeyboard->vkCode == 'C' || pKeyboard->vkCode == 'V') &&
                (GetAsyncKeyState(VK_CONTROL) & 0x8000)) {
                DWORD processID = GetActiveProcessId();
                string processName = GetProcessName(processID);

                time_t currentTime = time(NULL);
                if (accessCounts.find(processID) == accessCounts.end()) {
                    accessCounts[processID] = 0;
                    lastAccessTimes[processID] = currentTime;
                }

                // Reset count if time window has passed
                if (currentTime - lastAccessTimes[processID] > TIME_WINDOW) {
                    accessCounts[processID] = 0;
                    lastAccessTimes[processID] = currentTime;
                }

                accessCounts[processID]++;

                LogMessage("[DEBUG] Ctrl+" + string(pKeyboard->vkCode == 'C' ? "C" : "V") +
                           " detected by Process ID: " + to_string(processID) +
                           ", Process Name: " + processName +
                           ", Count: " + to_string(accessCounts[processID]));

                // Mark process as semi-untrusted or untrusted based on thresholds
                if (accessCounts[processID] >= SEMI_UNTRUSTED_THRESHOLD &&
                    accessCounts[processID] < UNTRUSTED_THRESHOLD) {
                    semiUntrustedApps[processID] = processName;
                    LogMessage("[ALERT] Marked as semi-untrusted: " + processName +
                               " (PID: " + to_string(processID) + ")");
                } else if (accessCounts[processID] >= UNTRUSTED_THRESHOLD) {
                    untrustedApps[processID] = processName;
                    LogMessage("[ALERT] Marked as untrusted: " + processName +
                               " (PID: " + to_string(processID) + ")");

                    // Show a message box alert on the active window
                    HWND hwnd = GetForegroundWindow();
                    string alertMessage = "Application \"" + processName + "\" is marked as untrusted.";
                    MessageBox(hwnd, alertMessage.c_str(), "Untrusted Application Alert", MB_ICONWARNING | MB_OK);
                }
            }
        }
    }
    return CallNextHookEx(hHook, nCode, wParam, lParam);
}

// Display untrusted applications
void DisplayUntrustedApps() {
    LogMessage("\nUntrusted Applications:");
    LogMessage("------------------------");
    for (const auto& app : untrustedApps) {
        LogMessage("Process Name: " + app.second + " (PID: " + to_string(app.first) + ")");
    }
    LogMessage("------------------------");
}

// Main function
int main() {
    // Open the log file
    logFile.open("clipboard_monitor.log", ios::out | ios::trunc);
    if (!logFile.is_open()) {
        cerr << "Failed to open log file!" << endl;
        return 1;
    }

    LogMessage("[INFO] Monitoring clipboard access with Ctrl+C and Ctrl+V...");

    // Install the keyboard hook
    hHook = SetWindowsHookEx(WH_KEYBOARD_LL, KeyboardHookProc, NULL, 0);
    if (!hHook) {
        LogMessage("[ERROR] Failed to install hook!");
        return 1;
    }

    // Message loop to keep the hook active
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);

        // Reset log and data every 24 hours
        ResetLogAndData();

        // Display untrusted applications every 10 seconds
        static time_t lastDisplayTime = time(NULL);
        if (time(NULL) - lastDisplayTime > 10) {
            DisplayUntrustedApps();
            lastDisplayTime = time(NULL);
        }
    }

    // Uninstall the hook and close the log file
    UnhookWindowsHookEx(hHook);
    logFile.close();
    return 0;
}
