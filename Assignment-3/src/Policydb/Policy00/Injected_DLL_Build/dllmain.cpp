//#include <windows.h>
//#include "pch.h"
//
//
//BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
//
//    HWND ActiveCtrl = GetFocus();
//    switch (ul_reason_for_call) {
//    case DLL_PROCESS_ATTACH:
//        MessageBoxA(NULL, "Hello from MySimpleDLL!", "Injected DLL Message", MB_OK | MB_ICONINFORMATION);
//        SendMessage(ActiveCtrl, WM_SETTEXT, 0, 100);
//        break;
//    case DLL_THREAD_ATTACH:
//    case DLL_THREAD_DETACH:
//    case DLL_PROCESS_DETACH:
//        break;
//    }
//    return TRUE;
//}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++


//#include <Windows.h>
//#include "detours.h"
//#include "pch.h"
//
//typedef int (WINAPI* MESSAGEBOXW)(HWND, LPCWSTR, LPCWSTR, UINT);
//MESSAGEBOXW originalMessageBoxW = MessageBoxW; // Assign the original function address
//
//// Hooked function
//int WINAPI HookedMessageBoxW(HWND hWnd, LPCWSTR lpText, LPCWSTR lpCaption, UINT uType)
//{
//    return originalMessageBoxW(hWnd, L"Hooked successfully!", lpCaption, uType);
//}
//
//int main()
//{
//    // Begin Detours transaction
//    DetourTransactionBegin();
//    DetourUpdateThread(GetCurrentThread());
//
//    // Attach hook
//    DetourAttach(&(PVOID&)originalMessageBoxW, HookedMessageBoxW);
//
//    // Commit Detours transaction
//    if (DetourTransactionCommit() == NO_ERROR)
//    {
//        MessageBoxW(NULL, L"Hook installed successfully!", L"Detours Test", MB_OK);
//    }
//    else
//    {
//        MessageBoxW(NULL, L"Hook installation failed!", L"Error", MB_OK);
//    }
//
//    // Detach Detours
//    DetourTransactionBegin();
//    DetourUpdateThread(GetCurrentThread());
//    DetourDetach(&(PVOID&)originalMessageBoxW, HookedMessageBoxW);
//    DetourTransactionCommit();
//
//    return 0;
//}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++


//#include "pch.h"
//#include <Windows.h>
//#include "detours.h"
//#include <stdio.h> // For debugging/logging purposes
//
//// Define a typedef for the target API function
//typedef int (WINAPI* MESSAGEBOXA)(HWND, LPCSTR, LPCSTR, UINT);
//MESSAGEBOXA originalMessageBoxA = MessageBoxA; // Store the original function pointer
//
//// Hooked function definition
//int WINAPI HookedMessageBoxA(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType) {
//    // Custom functionality before calling the original function
//    printf("Hooked MessageBoxA called with text: %s\n", lpText);
//    originalMessageBoxA(hWnd, "[Hooked Text] Lol", lpCaption, uType);
//    // Call the original function (can modify parameters here)
//    return originalMessageBoxA(hWnd, "[Hooked Text] Lol", lpCaption, uType);
//}
//
//// Function to install the hook
//BOOL InstallHook() {
//    if (DetourTransactionBegin() != NO_ERROR) {
//        printf("Failed to begin Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourUpdateThread(GetCurrentThread()) != NO_ERROR) {
//        printf("Failed to update thread for Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourAttach(&(PVOID&)originalMessageBoxA, HookedMessageBoxA) != NO_ERROR) {
//        printf("Failed to attach hook.\n");
//        return FALSE;
//    }
//
//    if (DetourTransactionCommit() != NO_ERROR) {
//        printf("Failed to commit Detour transaction.\n");
//        return FALSE;
//    }
//
//    printf("Hook installed successfully.\n");
//    return TRUE;
//}
//
//// Function to remove the hook
//BOOL RemoveHook() {
//    if (DetourTransactionBegin() != NO_ERROR) {
//        printf("Failed to begin Detour transaction for removal.\n");
//        return FALSE;
//    }
//
//    if (DetourUpdateThread(GetCurrentThread()) != NO_ERROR) {
//        printf("Failed to update thread for Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourDetach(&(PVOID&)originalMessageBoxA, HookedMessageBoxA) != NO_ERROR) {
//        printf("Failed to detach hook.\n");
//        return FALSE;
//    }
//
//    if (DetourTransactionCommit() != NO_ERROR) {
//        printf("Failed to commit Detour transaction for removal.\n");
//        return FALSE;
//    }
//
//    printf("Hook removed successfully.\n");
//    return TRUE;
//}
//
//// DLL Entry Point
//BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
//    switch (fdwReason) {
//    case DLL_PROCESS_ATTACH:
//        DisableThreadLibraryCalls(hinstDLL); // Disable thread notifications for efficiency
//        InstallHook(); // Install the hook when the DLL is loaded
//        break;
//
//    case DLL_PROCESS_DETACH:
//        RemoveHook(); // Remove the hook when the DLL is unloaded
//        break;
//
//    default:
//        break;
//    }
//    return TRUE;
//}

 //+++++++++++++++++++++++++
 
//#include "pch.h"
//#include <Windows.h>
//#include "detours.h"
//#include <stdio.h> // For debugging/logging purposes
//
//// Define a typedef for the target API function
//typedef BOOL(WINAPI* OPENCLIPBOARD)(HWND);
//OPENCLIPBOARD originalOpenClipboard = OpenClipboard; // Store the original function pointer
//
//// Hooked function definition
//BOOL WINAPI HookedOpenClipboard(HWND hWnd) {
//    // Custom functionality before calling the original function
//    printf("Hooked OpenClipboard called for HWND: %p\n", hWnd);
//
//    // Call the original function
//    //BOOL result = originalOpenClipboard(hWnd);
//    MessageBox(hWnd, L"Ctrl + C Amuthudhu", L"Hooked", MB_OK);
//
//    // Custom post-call functionality
//   /* if (result) {
//        printf("OpenClipboard succeeded.\n");
//        MessageBox(hWnd, L"Ctrl + C Amuthudhu", L"Hooked", MB_OK);
//
//    }
//    else {
//        printf("OpenClipboard failed.\n");
//    }*/
//
//    return TRUE; // Return the result of the original function
//}
//
//// Function to install the hook
//BOOL InstallHook() {
//    if (DetourTransactionBegin() != NO_ERROR) {
//        printf("Failed to begin Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourUpdateThread(GetCurrentThread()) != NO_ERROR) {
//        printf("Failed to update thread for Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourAttach(&(PVOID&)originalOpenClipboard, HookedOpenClipboard) != NO_ERROR) {
//        printf("Failed to attach hook.\n");
//        return FALSE;
//    }
//
//    if (DetourTransactionCommit() != NO_ERROR) {
//        printf("Failed to commit Detour transaction.\n");
//        return FALSE;
//    }
//
//    printf("Hook installed successfully.\n");
//    return TRUE;
//}
//
//// Function to remove the hook
//BOOL RemoveHook() {
//    if (DetourTransactionBegin() != NO_ERROR) {
//        printf("Failed to begin Detour transaction for removal.\n");
//        return FALSE;
//    }
//
//    if (DetourUpdateThread(GetCurrentThread()) != NO_ERROR) {
//        printf("Failed to update thread for Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourDetach(&(PVOID&)originalOpenClipboard, HookedOpenClipboard) != NO_ERROR) {
//        printf("Failed to detach hook.\n");
//        return FALSE;
//    }
//
//    if (DetourTransactionCommit() != NO_ERROR) {
//        printf("Failed to commit Detour transaction for removal.\n");
//        return FALSE;
//    }
//
//    printf("Hook removed successfully.\n");
//    return TRUE;
//}
//
//// DLL Entry Point
//BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
//    switch (fdwReason) {
//    case DLL_PROCESS_ATTACH:
//        DisableThreadLibraryCalls(hinstDLL); // Disable thread notifications for efficiency
//        InstallHook(); // Install the hook when the DLL is loaded
//        break;
//
//    case DLL_PROCESS_DETACH:
//        RemoveHook(); // Remove the hook when the DLL is unloaded
//        break;
//
//    default:
//        break;
//    }
//    return TRUE;
//}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++


//#include "pch.h"
//#include <Windows.h>
//#include "detours.h"
//#include <stdio.h>
//
//// Define a typedef for the target API function
//typedef BOOL(WINAPI* OPENCLIPBOARD)(HWND);
//OPENCLIPBOARD originalOpenClipboard = OpenClipboard; // Store the original function pointer
//
//// Hooked function definition
//BOOL WINAPI HookedOpenClipboard(HWND hWnd) {
//    // Custom functionality before calling the original function
//    printf("Hooked OpenClipboard called for HWND: %p\n", hWnd);
//
//    // Call the original function
//    //BOOL result = originalOpenClipboard(hWnd);
//    BOOL result = TRUE;
//    if (result) {
//        if (!OpenClipboard(nullptr))
//        {
//            MessageBox(hWnd, L"OpenClipboard Worked", L"Hooked", MB_OK);
//            return 1;
//        }
//
//        // Step 2: Empty the clipboard
//        if (!EmptyClipboard())
//        {
//            MessageBox(hWnd, L"EmptyClipboard Worked", L"Hooked", MB_OK);
//            CloseClipboard();
//            return 1;
//        }
//
//        // Step 3: Allocate global memory for the text data
//        const char* text = "Hii!!!!!!!!!!!!!!!!!!!";
//        HGLOBAL hClipboardData = GlobalAlloc(GMEM_MOVEABLE, strlen(text) + 1);
//        if (hClipboardData == nullptr)
//        {
//            MessageBox(hWnd, L"hClipboardData Failed", L"Hooked", MB_OK);
//            CloseClipboard();
//            return 1;
//        }
//
//
//        // Step 4: Copy the text data into the global memory
//        char* pData = static_cast<char*>(GlobalLock(hClipboardData));
//        if (pData == nullptr)
//        {
//            MessageBox(hWnd, L"GlobalLock Failed", L"Hooked", MB_OK);
//            GlobalFree(hClipboardData);
//            CloseClipboard();
//            return 1;
//        }
//        strcpy_s(pData, strlen(text) + 1, text);
//        GlobalUnlock(hClipboardData);
//
//        // Step 5: Set the clipboard data
//        if (SetClipboardData(CF_TEXT, hClipboardData) == nullptr)
//        {
//            MessageBox(hWnd, L"SetClipboardData Failed", L"Hooked", MB_OK);
//            GlobalFree(hClipboardData);
//            CloseClipboard();
//            return 1;
//        }
//
//            // Step 6: Close the clipboard
//            CloseClipboard();
//    }
//    else {
//        printf("OpenClipboard failed.\n");
//    }
//
//    return result; // Return the result of the original function
//}
//
//// Function to install the hook
//BOOL InstallHook() {
//    if (DetourTransactionBegin() != NO_ERROR) {
//        printf("Failed to begin Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourUpdateThread(GetCurrentThread()) != NO_ERROR) {
//        printf("Failed to update thread for Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourAttach(&(PVOID&)originalOpenClipboard, HookedOpenClipboard) != NO_ERROR) {
//        printf("Failed to attach hook.\n");
//        return FALSE;
//    }
//
//    if (DetourTransactionCommit() != NO_ERROR) {
//        printf("Failed to commit Detour transaction.\n");
//        return FALSE;
//    }
//
//    printf("Hook installed successfully.\n");
//    return TRUE;
//}
//
//// Function to remove the hook
//BOOL RemoveHook() {
//    if (DetourTransactionBegin() != NO_ERROR) {
//        printf("Failed to begin Detour transaction for removal.\n");
//        return FALSE;
//    }
//
//    if (DetourUpdateThread(GetCurrentThread()) != NO_ERROR) {
//        printf("Failed to update thread for Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourDetach(&(PVOID&)originalOpenClipboard, HookedOpenClipboard) != NO_ERROR) {
//        printf("Failed to detach hook.\n");
//        return FALSE;
//    }
//
//    if (DetourTransactionCommit() != NO_ERROR) {
//        printf("Failed to commit Detour transaction for removal.\n");
//        return FALSE;
//    }
//
//    printf("Hook removed successfully.\n");
//    return TRUE;
//}
//
//// DLL Entry Point
//BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
//    switch (fdwReason) {
//    case DLL_PROCESS_ATTACH:
//        DisableThreadLibraryCalls(hinstDLL); // Disable thread notifications for efficiency
//        InstallHook(); // Install the hook when the DLL is loaded
//        break;
//
//    case DLL_PROCESS_DETACH:
//        RemoveHook(); // Remove the hook when the DLL is unloaded
//        break;
//
//    default:
//        break;
//    }
//    return TRUE;
//}


// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//#include "pch.h"
//#include <Windows.h>
//#include <thread>
//
//// This function runs a message loop to listen for hotkeys
//void HotkeyListener() {
//    MSG msg;
//    while (true) {
//        //MessageBoxA(NULL, "HotKey Listener Installed!", "Injected DLL Message", MB_OK | MB_ICONINFORMATION);
//        // Check if there's a hotkey message in the message queue
//        if (PeekMessage(&msg, NULL, WM_HOTKEY, WM_HOTKEY, PM_REMOVE)) {
//            // Check if the message is a hotkey message
//            if (msg.message == WM_HOTKEY) {
//                if (msg.wParam == 1) {  // Assuming `1` is the ID used to register `Shift + Ctrl + Alt + E`
//                    MessageBoxA(NULL, "Hotkey Shift + Ctrl + Alt + E pressed!", "Hotkey Triggered", MB_OK | MB_ICONINFORMATION);
//                }
//                else if (msg.wParam == 2) {  // Assuming `2` is the ID used to register `Shift + Ctrl + Alt + R`
//                    MessageBoxA(NULL, "Hotkey Shift + Ctrl + Alt + R pressed!", "Hotkey Triggered", MB_OK | MB_ICONINFORMATION);
//                }
//            }
//        }
//
//        // Sleep for a short period to avoid high CPU usage
//        Sleep(10);
//    }
//}
//
//// DLL entry point
//BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
//    switch (fdwReason) {
//    case DLL_PROCESS_ATTACH:
//        DisableThreadLibraryCalls(hinstDLL);
//        // Create a separate thread to listen for hotkey messages
//        std::thread(HotkeyListener).detach();
//        break;
//
//    case DLL_PROCESS_DETACH:
//        // Clean up if needed (nothing specific in this case)
//        break;
//
//    default:
//        break;
//    }
//    return TRUE;
//}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//#include "pch.h"
//#include <Windows.h>
//#include "detours.h"
//#include <string>
//#include <stdio.h>
//
//typedef HANDLE(WINAPI* SETCLIPBOARDDATA)(UINT, HANDLE);
//
//SETCLIPBOARDDATA originalSetClipboardData = SetClipboardData;
//
//
//void PrintClipboardData(HANDLE hData) {
//    if (hData == NULL) {
//        printf("Clipboard data is NULL.\n");
//        return;
//    }
//
//    char* clipboardData = (char*)GlobalLock(hData);
//    if (clipboardData) {
//
//        SIZE_T dataSize = GlobalSize(hData);
//        if (dataSize == 0) {
//            printf("Clipboard data size is zero.\n");
//            GlobalUnlock(hData);
//            return;
//        }
//
//        clipboardData[dataSize - 1] = '\0';
//
//        // Assuming the clipboard data is wide-char (UTF-16), cast the char* to wchar_t*
//        // Make sure clipboardData is already in wide format for this to work directly
//        wchar_t* text = (wchar_t*)clipboardData;
//        MessageBoxW(NULL, text, L"Hooked", MB_OK);
//
//        GlobalUnlock(hData);
//    }
//    else {
//        printf("Failed to lock clipboard data.\n");
//    }
//}
//
//
//
//HANDLE WINAPI HookedSetClipboardData(UINT uFormat, HANDLE hMem) {
//    PrintClipboardData(hMem);
//
//    return originalSetClipboardData(uFormat, hMem);
//}
//
//BOOL InstallHook() {
//    if (DetourTransactionBegin() != NO_ERROR) {
//        printf("Failed to begin Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourUpdateThread(GetCurrentThread()) != NO_ERROR) {
//        printf("Failed to update thread for Detour transaction.\n");
//        return FALSE;
//    }
//
//    if (DetourAttach(&(PVOID&)originalSetClipboardData, HookedSetClipboardData) != NO_ERROR) {
//        printf("Failed to attach SetClipboardData hook.\n");
//        return FALSE;
//    }
//
//    if (DetourTransactionCommit() != NO_ERROR) {
//        printf("Failed to commit Detour transaction.\n");
//        return FALSE;
//    }
//
//    printf("Hooks installed successfully.\n");
//    return TRUE;
//}
//
//BOOL RemoveHook() {
//    if (DetourTransactionBegin() != NO_ERROR) {
//        printf("Failed to begin Detour transaction for removal.\n");
//        return FALSE;
//    }
//
//    if (DetourUpdateThread(GetCurrentThread()) != NO_ERROR) {
//        printf("Failed to update thread for Detour transaction.\n");
//        return FALSE;
//    }
//
//
//    if (DetourDetach(&(PVOID&)originalSetClipboardData, HookedSetClipboardData) != NO_ERROR) {
//        printf("Failed to detach SetClipboardData hook.\n");
//        return FALSE;
//    }
//
//    if (DetourTransactionCommit() != NO_ERROR) {
//        printf("Failed to commit Detour transaction for removal.\n");
//        return FALSE;
//    }
//
//    printf("Hooks removed successfully.\n");
//    return TRUE;
//}
//
//BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
//    switch (fdwReason) {
//    case DLL_PROCESS_ATTACH:
//        DisableThreadLibraryCalls(hinstDLL);
//        InstallHook();
//        break;
//
//    case DLL_PROCESS_DETACH:
//        RemoveHook();
//        break;
//
//    default:
//        break;
//    }
//    return TRUE;
//}

// This code contains - Pipe (for sending Authorization Code), Clipboard Hooking

//#include "pch.h"
//#include <Windows.h>
//#include "detours.h"
//#include <string>
//#include <iostream>
//#include <vector>
//
//const char* pipeName = R"(\\.\pipe\ClipboardPipe)";
//
//typedef HANDLE(WINAPI* SETCLIPBOARDDATA)(UINT, HANDLE);
//SETCLIPBOARDDATA originalSetClipboardData = SetClipboardData;
//
//void SendToPipe(const char* data) {
//    HANDLE hPipe = CreateFileA(
//        pipeName,
//        GENERIC_WRITE,
//        0,
//        NULL,
//        OPEN_EXISTING,
//        0,
//        NULL);
//
//    if (hPipe != INVALID_HANDLE_VALUE) {
//        DWORD bytesWritten;
//        const size_t chunkSize = 1024; // Send data in 1024-byte chunks
//        size_t totalSize = strlen(data);
//        size_t offset = 0;
//
//        while (offset < totalSize) {
//            size_t bytesToSend = min(chunkSize, totalSize - offset);
//            WriteFile(hPipe, data + offset, bytesToSend, &bytesWritten, NULL);
//            offset += bytesToSend;
//        }
//
//        CloseHandle(hPipe);
//    }
//}
//
//
//void PrintClipboardData(HANDLE hData) {
//    if (hData == NULL) {
//        printf("Clipboard data is NULL.\n");
//        return;
//    }
//
//    wchar_t* clipboardData = (wchar_t*)GlobalLock(hData);
//    if (clipboardData) {
//        SIZE_T dataSize = GlobalSize(hData);
//        if (dataSize == 0) {
//            printf("Clipboard data size is zero.\n");
//            GlobalUnlock(hData);
//            return;
//        }
//
//        // Convert the wide string to a narrow string
//        int narrowSize = WideCharToMultiByte(CP_UTF8, 0, clipboardData, -1, NULL, 0, NULL, NULL);
//        if (narrowSize > 0) {
//            std::vector<char> narrowData(narrowSize);
//            WideCharToMultiByte(CP_UTF8, 0, clipboardData, -1, narrowData.data(), narrowSize, NULL, NULL);
//
//            // Send the converted string to the pipe
//            SendToPipe(narrowData.data());
//        }
//        else {
//            printf("Failed to convert wide string to narrow string.\n");
//        }
//
//        GlobalUnlock(hData);
//    }
//    else {
//        printf("Failed to lock clipboard data.\n");
//    }
//}
//
//HANDLE WINAPI HookedSetClipboardData(UINT uFormat, HANDLE hMem) {
//    PrintClipboardData(hMem);
//
//    //return originalSetClipboardData(uFormat, hMem);
//	return NULL;
//}
//
//BOOL InstallHook() {
//    DetourTransactionBegin();
//    DetourUpdateThread(GetCurrentThread());
//    DetourAttach(&(PVOID&)originalSetClipboardData, HookedSetClipboardData);
//    return DetourTransactionCommit() == NO_ERROR;
//}
//
//BOOL RemoveHook() {
//    DetourTransactionBegin();
//    DetourUpdateThread(GetCurrentThread());
//    DetourDetach(&(PVOID&)originalSetClipboardData, HookedSetClipboardData);
//    return DetourTransactionCommit() == NO_ERROR;
//}
//
//BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
//    if (fdwReason == DLL_PROCESS_ATTACH) {
//        DisableThreadLibraryCalls(hinstDLL);
//        InstallHook();
//    }
//    else if (fdwReason == DLL_PROCESS_DETACH) {
//        RemoveHook();
//    }
//    return TRUE;
//}


// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

// The HMAC Authorization is working, the data is also being sent to the pipe

//#include "pch.h"
//#include <Windows.h>
//#include "detours.h"
//#include <string>
//#include <iostream>
//#include <iomanip>
//#include <sstream>
//#include <vector>
//#include <ctime>
//#include <openssl/hmac.h> // For HMAC functions
//#include <openssl/evp.h>  // For OpenSSL EVP support
//
//const char* pipeName = R"(\\.\pipe\ClipboardPipe)";
//const char* secretKey = "SuperSecretSharedKey"; 
//
//typedef HANDLE(WINAPI* SETCLIPBOARDDATA)(UINT, HANDLE);
//SETCLIPBOARDDATA originalSetClipboardData = SetClipboardData;
//
//// Helper to create HMAC with timestamp
//std::string CreateHMACWithTimestamp(const std::string& data) {
//    std::time_t currentTime = std::time(nullptr);
//    std::string message = data + "|" + std::to_string(currentTime); // Combine data and timestamp
//
//    // Create HMAC using SHA256
//    unsigned char hmac[EVP_MAX_MD_SIZE];
//    unsigned int len = 0;
//
//    HMAC(EVP_sha256(), secretKey, strlen(secretKey), reinterpret_cast<const unsigned char*>(message.c_str()), message.size(), hmac, &len);
//
//    // Convert HMAC to hexadecimal string
//    std::ostringstream hmacHexStream;
//    for (unsigned int i = 0; i < len; ++i) {
//        hmacHexStream << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hmac[i]);
//    }
//
//    return message + "|" + hmacHexStream.str();
//}
//
//void SendToPipe(const std::string& message) {
//    HANDLE hPipe = CreateFileA(
//        pipeName,
//        GENERIC_WRITE,
//        0,
//        NULL,
//        OPEN_EXISTING,
//        0,
//        NULL);
//
//    if (hPipe != INVALID_HANDLE_VALUE) {
//        DWORD bytesWritten;
//        WriteFile(hPipe, message.c_str(), message.size(), &bytesWritten, NULL);
//        CloseHandle(hPipe);
//    }
//}
//
//void PrintClipboardData(HANDLE hData) {
//    if (hData == NULL) {
//        printf("Clipboard data is NULL.\n");
//        return;
//    }
//
//    wchar_t* clipboardData = (wchar_t*)GlobalLock(hData);
//    if (clipboardData) {
//        int narrowSize = WideCharToMultiByte(CP_UTF8, 0, clipboardData, -1, NULL, 0, NULL, NULL);
//        if (narrowSize > 0) {
//            std::vector<char> narrowData(narrowSize);
//            WideCharToMultiByte(CP_UTF8, 0, clipboardData, -1, narrowData.data(), narrowSize, NULL, NULL);
//
//            std::string dataWithHMAC = CreateHMACWithTimestamp(narrowData.data());
//            SendToPipe(dataWithHMAC);
//			MessageBoxA(NULL, dataWithHMAC.c_str(), "Hooked", MB_OK);
//        }
//
//        GlobalUnlock(hData);
//    }
//}
//
//HANDLE WINAPI HookedSetClipboardData(UINT uFormat, HANDLE hMem) {
//    PrintClipboardData(hMem);
//    return NULL;
//}
//
//BOOL InstallHook() {
//    DetourTransactionBegin();
//    DetourUpdateThread(GetCurrentThread());
//    DetourAttach(&(PVOID&)originalSetClipboardData, HookedSetClipboardData);
//    return DetourTransactionCommit() == NO_ERROR;
//}
//
//BOOL RemoveHook() {
//    DetourTransactionBegin();
//    DetourUpdateThread(GetCurrentThread());
//    DetourDetach(&(PVOID&)originalSetClipboardData, HookedSetClipboardData);
//    return DetourTransactionCommit() == NO_ERROR;
//}
//
//BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
//    if (fdwReason == DLL_PROCESS_ATTACH) {
//        DisableThreadLibraryCalls(hinstDLL);
//        InstallHook();
//    }
//    else if (fdwReason == DLL_PROCESS_DETACH) {
//        RemoveHook();
//    }
//    return TRUE;
//}


// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//#include "pch.h"
//#include <Windows.h>
//#include "detours.h"
//#include <string>
//#include <iostream>
//#include <iomanip>
//#include <sstream>
//#include <vector>
//#include <ctime>
//#include <openssl/hmac.h> // For HMAC functions
//#include <openssl/evp.h>  // For OpenSSL EVP support
//
//const char* pipeName = R"(\\.\pipe\SecureClipboardPipe)";
//const char* registryPath = R"(SOFTWARE\SecureClipboard)";
//const char* registryKey = "Secret";
//
//typedef HANDLE(WINAPI* SETCLIPBOARDDATA)(UINT, HANDLE);
//SETCLIPBOARDDATA originalSetClipboardData = SetClipboardData;
//
//typedef HANDLE(WINAPI* GETCLIPBOARDDATA)(UINT);
//GETCLIPBOARDDATA originalGetClipboardData = GetClipboardData;
//
//std::string GetSecretKeyFromRegistry() {
//    HKEY hKey;
//    char secretValue[256] = { 0 }; // Buffer for the secret key
//    DWORD bufferSize = sizeof(secretValue);
//    DWORD valueType;
//
//    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, registryPath, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
//        MessageBoxA(NULL, "Failed to open registry key. Ensure the application has sufficient permissions.", "Registry Error", MB_ICONERROR);
//        throw std::runtime_error("Failed to open registry key.");
//    }
//
//    LONG result = RegQueryValueExA(hKey, registryKey, NULL, &valueType, (LPBYTE)secretValue, &bufferSize);
//    RegCloseKey(hKey);
//
//    if (result != ERROR_SUCCESS || valueType != REG_SZ) {
//        MessageBoxA(NULL, "Failed to read registry value. Ensure the key exists and is of type REG_SZ.", "Registry Error", MB_ICONERROR);
//        throw std::runtime_error("Failed to read secret key from registry or invalid value type.");
//    }
//
//    return std::string(secretValue);
//}
//
//
//std::string CreateHMACWithTimestamp(const std::string& data) {
//    std::string secretKey = GetSecretKeyFromRegistry();
//    std::time_t currentTime = std::time(nullptr);
//    std::string message = data + "|" + std::to_string(currentTime); 
//
//    unsigned char hmac[EVP_MAX_MD_SIZE];
//    unsigned int len = 0;
//
//    // HMAC(key, message) = H(mod1(key) || H(mod2(key) || message)
//    HMAC(EVP_sha256(), secretKey.c_str(), secretKey.size(),
//        reinterpret_cast<const unsigned char*>(message.c_str()), message.size(), hmac, &len);
//
//    // Convert HMAC to hexadecimal string
//    std::ostringstream hmacHexStream;
//    for (unsigned int i = 0; i < len; ++i) {
//        hmacHexStream << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hmac[i]);
//    }
//
//    return message + "|" + hmacHexStream.str();
//}
//
//void SendToPipe(const std::string& message) {
//    HANDLE hPipe = CreateFileA(
//        pipeName,
//        GENERIC_WRITE,
//        0,
//        NULL,
//        OPEN_EXISTING,
//        0,
//        NULL);
//
//    if (hPipe != INVALID_HANDLE_VALUE) {
//        DWORD bytesWritten;
//        WriteFile(hPipe, message.c_str(), message.size(), &bytesWritten, NULL);
//        CloseHandle(hPipe);
//    }
//}
//
//void PrintClipboardData(HANDLE hData) {
//    if (hData == NULL) {
//        printf("Clipboard data is NULL.\n");
//        return;
//    }
//
//    wchar_t* clipboardData = (wchar_t*)GlobalLock(hData);
//    if (clipboardData) {
//        int narrowSize = WideCharToMultiByte(CP_UTF8, 0, clipboardData, -1, NULL, 0, NULL, NULL);
//        if (narrowSize > 0) {
//            std::vector<char> narrowData(narrowSize);
//            WideCharToMultiByte(CP_UTF8, 0, clipboardData, -1, narrowData.data(), narrowSize, NULL, NULL);
//
//            std::string dataWithHMAC = CreateHMACWithTimestamp(narrowData.data());
//            SendToPipe(dataWithHMAC);
//            MessageBoxA(NULL, dataWithHMAC.c_str(), "Hooked", MB_OK);
//        }
//
//        GlobalUnlock(hData);
//    }
//}
//
//HANDLE WINAPI HookedSetClipboardData(UINT uFormat, HANDLE hMem) {
//    PrintClipboardData(hMem);
//    return NULL;
//}
//
//HANDLE WINAPI HookedGetClipboardData(UINT uFormat) {
//	return originalGetClipboardData(uFormat);
//}
//
//BOOL InstallHook() {
//    DetourTransactionBegin();
//    DetourUpdateThread(GetCurrentThread());
//    DetourAttach(&(PVOID&)originalSetClipboardData, HookedSetClipboardData);
//    return DetourTransactionCommit() == NO_ERROR;
//}
//
//BOOL RemoveHook() {
//    DetourTransactionBegin();
//    DetourUpdateThread(GetCurrentThread());
//    DetourDetach(&(PVOID&)originalSetClipboardData, HookedSetClipboardData);
//    return DetourTransactionCommit() == NO_ERROR;
//}
//
//BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
//    if (fdwReason == DLL_PROCESS_ATTACH) {
//        DisableThreadLibraryCalls(hinstDLL);
//        InstallHook();
//    }
//    else if (fdwReason == DLL_PROCESS_DETACH) {
//        RemoveHook();
//    }
//    return TRUE;
//}


// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

#include "pch.h"
#include <Windows.h>
#include "detours.h"
#include <string>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <ctime>
#include <openssl/hmac.h> // For HMAC functions
#include <openssl/evp.h>  // For OpenSSL EVP support

const char* pipeName = R"(\\.\pipe\SecureClipboardPipe)";
const char* registryPath = R"(SOFTWARE\SecureClipboard)";
const char* registryKey = "Secret";

typedef HANDLE(WINAPI* SETCLIPBOARDDATA)(UINT, HANDLE);
SETCLIPBOARDDATA originalSetClipboardData = SetClipboardData;

typedef HANDLE(WINAPI* GETCLIPBOARDDATA)(UINT);
GETCLIPBOARDDATA originalGetClipboardData = GetClipboardData;

std::string GetSecretKeyFromRegistry() {
    HKEY hKey;
    char secretValue[256] = { 0 }; // Buffer for the secret key
    DWORD bufferSize = sizeof(secretValue);
    DWORD valueType;

    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, registryPath, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        MessageBoxA(NULL, "Failed to open registry key. Ensure the application has sufficient permissions.", "Registry Error", MB_ICONERROR);
        throw std::runtime_error("Failed to open registry key.");
    }

    LONG result = RegQueryValueExA(hKey, registryKey, NULL, &valueType, (LPBYTE)secretValue, &bufferSize);
    RegCloseKey(hKey);

    if (result != ERROR_SUCCESS || valueType != REG_SZ) {
        MessageBoxA(NULL, "Failed to read registry value. Ensure the key exists and is of type REG_SZ.", "Registry Error", MB_ICONERROR);
        throw std::runtime_error("Failed to read secret key from registry or invalid value type.");
    }

    return std::string(secretValue);
}


std::string CreateHMACWithTimestamp(const std::string& data) {
    std::string secretKey = GetSecretKeyFromRegistry();
    std::time_t currentTime = std::time(nullptr);
    std::string message = data + "|" + std::to_string(currentTime);

    unsigned char hmac[EVP_MAX_MD_SIZE];
    unsigned int len = 0;

    // HMAC(key, message) = H(mod1(key) || H(mod2(key) || message)
    HMAC(EVP_sha256(), secretKey.c_str(), secretKey.size(),
        reinterpret_cast<const unsigned char*>(message.c_str()), message.size(), hmac, &len);

    // Convert HMAC to hexadecimal string
    std::ostringstream hmacHexStream;
    for (unsigned int i = 0; i < len; ++i) {
        hmacHexStream << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hmac[i]);
    }

    return message + "|" + hmacHexStream.str();
}

void SendToPipe(const std::string& message) {
    HANDLE hPipe = CreateFileA(
        pipeName,
        GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL);

    if (hPipe != INVALID_HANDLE_VALUE) {
        DWORD bytesWritten;
        WriteFile(hPipe, message.c_str(), message.size(), &bytesWritten, NULL);
        CloseHandle(hPipe);
    }
}

void PrintClipboardData(HANDLE hData) {
    if (hData == NULL) {
        printf("Clipboard data is NULL.\n");
        return;
    }

    wchar_t* clipboardData = (wchar_t*)GlobalLock(hData);
    if (clipboardData) {
        int narrowSize = WideCharToMultiByte(CP_UTF8, 0, clipboardData, -1, NULL, 0, NULL, NULL);
        if (narrowSize > 0) {
            std::vector<char> narrowData(narrowSize);
            WideCharToMultiByte(CP_UTF8, 0, clipboardData, -1, narrowData.data(), narrowSize, NULL, NULL);

            std::string dataWithHMAC = CreateHMACWithTimestamp(narrowData.data());
            SendToPipe(dataWithHMAC);
            MessageBoxA(NULL, dataWithHMAC.c_str(), "Hooked", MB_OK);
        }

        GlobalUnlock(hData);
    }
}

void PrintClipboardData_Get(UINT uFormat) {
    if (uFormat == NULL) {
        printf("Clipboard data is NULL.\n");
        return;
    }

    std::string dataWithHMAC = CreateHMACWithTimestamp("GET DATA Call");
    SendToPipe(dataWithHMAC);
    MessageBoxA(NULL, dataWithHMAC.c_str(), "Hooked", MB_OK);
}

HANDLE WINAPI HookedSetClipboardData(UINT uFormat, HANDLE hMem) {
    PrintClipboardData(hMem);
    return NULL;
}

HANDLE WINAPI HookedGetClipboardData(UINT uFormat) {
    PrintClipboardData_Get(uFormat);
    return NULL;
}

BOOL InstallHook() {
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourAttach(&(PVOID&)originalSetClipboardData, HookedSetClipboardData);
    DetourAttach(&(PVOID&)originalGetClipboardData, HookedGetClipboardData);
    return DetourTransactionCommit() == NO_ERROR;
}

BOOL RemoveHook() {
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourDetach(&(PVOID&)originalSetClipboardData, HookedSetClipboardData);
    DetourDetach(&(PVOID&)originalGetClipboardData, HookedGetClipboardData);
    return DetourTransactionCommit() == NO_ERROR;
}

BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinstDLL);
        InstallHook();
    }
    else if (fdwReason == DLL_PROCESS_DETACH) {
        RemoveHook();
    }
    return TRUE;
}

