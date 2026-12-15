#include <windows.h>
#include <tlhelp32.h>
#include <wintrust.h>
#include <softpub.h>
#include <wincrypt.h>
#include <iostream>
#include <vector>
#include <string>
#include <fstream>  


// Link against the required libraries
#pragma comment(lib, "wintrust.lib")
#pragma comment(lib, "crypt32.lib")

// Structure to hold module information
struct ModuleInfo {
    std::string name;
    std::string path;
    std::string reason;  // Only for suspicious modules
};

// Convert `WCHAR` to `std::string`
std::string wcharToString(const wchar_t* wideStr) {
    int size = WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, NULL, 0, NULL, NULL);
    std::string str(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, &str[0], size, NULL, NULL);
    return str;
}

// Check if the DLL is signed by Microsoft Corporation
bool isMicrosoftCA(const std::wstring& filePath) {
    HCERTSTORE hStore = NULL;
    HCRYPTMSG hMsg = NULL;
    DWORD encoding, contentType, formatType;

    if (!CryptQueryObject(
        CERT_QUERY_OBJECT_FILE, filePath.c_str(),
        CERT_QUERY_CONTENT_FLAG_PKCS7_SIGNED_EMBED,
        CERT_QUERY_FORMAT_FLAG_BINARY, 0,
        &encoding, &contentType, &formatType,
        &hStore, &hMsg, NULL)) {
        std::cerr << "Failed to query certificate object. Error: " << GetLastError() << std::endl;
        return false;
    }

    PCCERT_CONTEXT pCertContext = CertFindCertificateInStore(
        hStore, X509_ASN_ENCODING, 0, CERT_FIND_SUBJECT_STR,
        L"Microsoft Corporation", NULL);

    bool isMicrosoftSigned = (pCertContext != NULL);
    if (pCertContext) CertFreeCertificateContext(pCertContext);
    if (hStore) CertCloseStore(hStore, 0);

    return isMicrosoftSigned;
}

// Detect if the DLL imports any suspicious functions
bool usesSuspiciousFunctions(const std::string& dllPath, std::string& reason) {
    std::vector<std::string> suspiciousFunctions = {
        "LoadLibraryA", "LoadLibraryW", "GetProcAddress",
        "VirtualAlloc", "WriteProcessMemory", "CreateRemoteThread",
        "AddClipboardFormatListener", "EmptyClipboard", "GetClipboardData",
        "GetOpenClipboardWindow", "OpenClipboard", "SetClipboardData",
        "GetClipboardOwner", "SetClipboardViewer", "RemoveClipboardFormatListener",
        "WM_COPY", "WM_CUT", "WM_PASTE",
        "DetourTransactionBegin", "DetourUpdateThread", "DetourAttach", "DetourDetach", "DetourTransactionCommit",
        "SendMessage", "PostMessage", "SetWindowsHookEx", "UnhookWindowsHookEx", "GetAsyncKeyState",
        "GetForegroundWindow", "GetFocus", "keybd_event", "mouse_event", "SetWindowTextA", "SetWindowTextW",
        "SetCursorPos", "ClipCursor", "BlockInput", "SystemParametersInfo", "GetKeyState",
        "SendInput", "MapVirtualKey", "GetWindowTextA", "GetWindowTextW", "FindWindowA", "FindWindowW",
        "CreateFileA", "CreateFileW", "ReadFile", "WriteFile", "CloseHandle",
        "NtQueryInformationProcess", "NtQuerySystemInformation", "ZwQueryInformationProcess", "ZwQuerySystemInformation",
        "OpenProcess", "TerminateProcess", "SetThreadContext", "GetThreadContext", "SuspendThread", "ResumeThread"
    };

    std::ifstream file(dllPath, std::ios::binary);
    if (!file) {
        reason = "Failed to open file.";
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        for (const auto& func : suspiciousFunctions) {
            if (line.find(func) != std::string::npos) {
                reason = "Suspicious function: " + func;
                return true;
            }
        }
    }
    return false;
}

// List and categorize process modules
void listProcessModules(DWORD pid) {
    HANDLE hModuleSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (hModuleSnap == INVALID_HANDLE_VALUE) {
        std::cerr << "Failed to take module snapshot. Error: " << GetLastError() << std::endl;
        return;
    }

    MODULEENTRY32 me32 = { 0 };
    me32.dwSize = sizeof(MODULEENTRY32);

    std::vector<ModuleInfo> microsoftDLLs, legitimateDLLs, suspiciousDLLs;

    if (Module32First(hModuleSnap, &me32)) {
        do {
            std::string moduleName = wcharToString(me32.szModule);
            std::string modulePath = wcharToString(me32.szExePath);
            std::wstring wModulePath = me32.szExePath;

            std::string reason;
            if (isMicrosoftCA(wModulePath)) {
                microsoftDLLs.push_back({ moduleName, modulePath });
            }
            else if (usesSuspiciousFunctions(modulePath, reason)) {
                suspiciousDLLs.push_back({ moduleName, modulePath, reason });
            }
            else {
                legitimateDLLs.push_back({ moduleName, modulePath });
            }

        } while (Module32Next(hModuleSnap, &me32));
    }
    else {
        std::cerr << "Failed to retrieve module information. Error: " << GetLastError() << std::endl;
    }

    CloseHandle(hModuleSnap);

    // Display categorized DLLs
    std::cout << "Modules loaded by process " << pid << ":\n";

    std::cout << "----- Microsoft-Signed DLLs -----\n";
    for (const auto& dll : microsoftDLLs) {
        std::cout << dll.name << " - " << dll.path << "\n";
    }

    std::cout << "\n----- Legitimate DLLs -----\n";
    for (const auto& dll : legitimateDLLs) {
        std::cout << dll.name << " - " << dll.path << "\n";
    }

    std::cout << "\n----- Suspicious/Injected DLLs -----\n";
    if (!suspiciousDLLs.empty()) {
        for (const auto& dll : suspiciousDLLs) {
            std::cout << dll.name << " - " << dll.path << " | Reason: " << dll.reason << "\n";
        }
    }
    else {
        std::cout << "No suspicious/injected DLLs detected.\n";
    }
}

int main() {
    DWORD pid;
    std::cout << "Enter process ID: ";
    std::cin >> pid;

    try {
        listProcessModules(pid);
    }
    catch (const std::exception& e) {
        std::cerr << "An error occurred: " << e.what() << std::endl;
    }

    return 0;
}