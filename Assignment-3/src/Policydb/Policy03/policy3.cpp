#include <windows.h>
#include <psapi.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <thread>

std::vector<std::string> authorizedApps;
std::string lastCopiedApp = "";
bool clipboardClearingInProgress = false;

// Function to load authorized applications from a text file
void LoadAuthorizedApps() {
    std::ifstream file("authorized_apps.txt");
    if (!file.is_open()) {
        std::cerr << "Error: Could not open authorized_apps.txt!" << std::endl;
        return;
    }

    std::string appName;
    authorizedApps.clear();
    while (std::getline(file, appName)) {
        if (!appName.empty()) {
            authorizedApps.push_back(appName);
        }
    }
    file.close();

    std::cout << "Loaded Authorized Apps:\n";
    for (const auto& app : authorizedApps) {
        std::cout << "- " << app << std::endl;
    }
}

// Function to get the executable name of the active process
std::string GetActiveProcessName(HWND hwnd) {
    DWORD pid;
    GetWindowThreadProcessId(hwnd, &pid);
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!hProcess) return "";

    char processName[MAX_PATH];
    if (GetModuleBaseNameA(hProcess, nullptr, processName, sizeof(processName) / sizeof(char))) {
        CloseHandle(hProcess);
        return std::string(processName);
    }
    CloseHandle(hProcess);
    return "";
}

// Check if an application is authorized
bool IsAuthorizedApp(const std::string& appName) {
    for (const auto& app : authorizedApps) {
        if (appName == app) return true;
    }
    return false;
}

// Clipboard monitoring callback
LRESULT CALLBACK ClipboardProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_CLIPBOARDUPDATE) {
        if (clipboardClearingInProgress) {
            clipboardClearingInProgress = false; // Reset flag, ignore this update
            return DefWindowProc(hWnd, message, wParam, lParam);
        }

        HWND hwnd = GetForegroundWindow();
        std::string appName = GetActiveProcessName(hwnd);

        if (!appName.empty()) {
            if (IsAuthorizedApp(appName)) {
                std::cout << "[COPY] Allowed from: " << appName << std::endl;
                lastCopiedApp = appName;
            }
            else {
                std::cout << "[COPY] Blocked from: " << appName << std::endl;
                if (OpenClipboard(nullptr)) {
                    clipboardClearingInProgress = true;
                    EmptyClipboard();
                    CloseClipboard();
                }
                lastCopiedApp = "";
            }
        }
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}

// Detect Paste Events (Keyboard)
void MonitorPasteEvents() {
    while (true) {
        if (GetAsyncKeyState(VK_CONTROL) & 0x8000) {
            if (GetAsyncKeyState('V') & 0x8000) {
                HWND hwnd = GetForegroundWindow();
                std::string destinationApp = GetActiveProcessName(hwnd);

                if (!destinationApp.empty()) {
                    if (!lastCopiedApp.empty() && IsAuthorizedApp(lastCopiedApp) && IsAuthorizedApp(destinationApp)) {
                        std::cout << "[PASTE] Allowed: " << lastCopiedApp << " -> " << destinationApp << std::endl;
                    }
                    else {
                        std::cout << "[PASTE] Blocked: Unauthorised source " << lastCopiedApp << " -> " << destinationApp << std::endl;
                        if (OpenClipboard(nullptr)) {
                            clipboardClearingInProgress = true;
                            EmptyClipboard();
                            CloseClipboard();
                        }
                    }
                }
                Sleep(300); // Avoid multiple detections
            }
        }
        Sleep(50);
    }
}

// Main function
int main() {
    std::cout << "Monitoring clipboard activity. Press Ctrl+C to copy, Ctrl+V to paste.\n";

    // Load authorized applications
    LoadAuthorizedApps();

    // Define and initialize a window class structure
    WNDCLASS wc = { 0 };                          // Initialize all members of WNDCLASS to zero
    wc.lpfnWndProc = ClipboardProc;              // Pointer to the window procedure (callback function) that handles messages for this window
    wc.hInstance = GetModuleHandle(nullptr);     // Handle to the current application instance
    wc.lpszClassName = "ClipboardMonitor";       // Name of the window class (used to create the window later)
    // Register the window class with the system
    RegisterClass(&wc);                          // Registers the window class so it can be used in CreateWindow
    // Create a hidden window using the class just registered
    HWND hwnd = CreateWindow(
        "ClipboardMonitor",      // Name of the window class to use
        "ClipboardMonitor",      // Window name/title (not visible since it's hidden)
        0,                       // Window style (0 means no specific style, since it's hidden)
        0, 0, 0, 0,              // x, y, width, height (position and size - 0 makes it hidden)
        nullptr,                 // No parent window
        nullptr,                 // No menu
        GetModuleHandle(nullptr),// Handle to application instance
        nullptr                  // No additional creation data
    );

    AddClipboardFormatListener(hwnd);

    // Start paste event monitoring in a separate thread
    std::thread pasteThread(MonitorPasteEvents);
    pasteThread.detach();

    // Message loop
    // Keep the application running with a message loop
    //https://learn.microsoft.com/en-us/windows/win32/winmsg/about-messages-and-message-queues
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
