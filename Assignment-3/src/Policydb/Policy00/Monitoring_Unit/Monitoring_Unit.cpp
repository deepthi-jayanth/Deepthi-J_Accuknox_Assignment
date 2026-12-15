#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <iomanip>
#include <cstring> 
#include <sstream>
#include <ctime>
#include <random>

const char* dllPath = "C:\\Users\\yaswa\\source\\repos\\DLL_Making\\x64\\Release\\DLL_Making.dll";
const char* pipeName = R"(\\.\pipe\SecureClipboardPipe)";
const char* registryPath = R"(SOFTWARE\SecureClipboard)";
const char* registryKey = "Secret";
const char* secretKey = "";

const std::vector<std::string> targetApps = { "Notepad.exe", "notepad++.exe", "Code.exe", "WINWORD.EXE", "EXCEL.EXE"};

// Generate a random 32-character ASCII string
std::string GenerateRandomKey() {
    const char charset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%^&*(){}<>:";
    const size_t maxIndex = sizeof(charset) - 2;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, maxIndex);

    std::string randomKey;
    for (int i = 0; i < 32; i++) {
        randomKey += charset[dist(gen)];
    }
    return randomKey;
}

// Save the generated key to the Windows Registry
bool SaveKeyToRegistry(const std::string& key) {
    HKEY hKey;
    LONG result = RegCreateKeyExA(HKEY_LOCAL_MACHINE, registryPath, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL);

    if (result != ERROR_SUCCESS) {
        std::cerr << "Failed to open or create registry key. Error: " << result << std::endl;
        return false;
    }

    result = RegSetValueExA(hKey, registryKey, 0, REG_SZ, reinterpret_cast<const BYTE*>(key.c_str()), static_cast<DWORD>(key.size() + 1));

    RegCloseKey(hKey);

    if (result != ERROR_SUCCESS) {
        std::cerr << "Failed to write to registry. Error: " << result << std::endl;
        return false;
    }

    return true;
}

std::string GetOrCreateRegistryKey() {
    HKEY hKey;
    LONG result;

    std::string newKey = GenerateRandomKey();
    result = RegCreateKeyExA(HKEY_LOCAL_MACHINE, registryPath, 0, NULL, REG_OPTION_NON_VOLATILE,
        KEY_WRITE, NULL, &hKey, NULL);

    if (result != ERROR_SUCCESS) {
        std::cerr << "Failed to open or create registry key. Error: " << GetLastError() << std::endl;
        return "";
    }

    // Write new key to registry
    result = RegSetValueExA(hKey, registryKey, 0, REG_SZ,
        reinterpret_cast<const BYTE*>(newKey.c_str()),
        static_cast<DWORD>(newKey.size() + 1));

    RegCloseKey(hKey);

    if (result != ERROR_SUCCESS) {
        std::cerr << "Failed to write to registry. Error: " << GetLastError() << std::endl;
        return "";
    }

    std::cout << "Generated and saved new secret key to registry." << std::endl;
    return newKey;
}


bool InjectDLL(DWORD processID) {
    HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processID);
    if (hProcess == NULL) {
        std::cerr << "Failed to open process. Error: " << GetLastError() << std::endl;
        return false;
    }

    LPVOID allocatedMem = VirtualAllocEx(hProcess, NULL, strlen(dllPath) + 1, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (allocatedMem == NULL) {
        std::cerr << "Failed to allocate memory in target process. Error: " << GetLastError() << std::endl;
        CloseHandle(hProcess);
        return false;
    }

    if (!WriteProcessMemory(hProcess, allocatedMem, dllPath, strlen(dllPath) + 1, NULL)) {
        std::cerr << "Failed to write to process memory. Error: " << GetLastError() << std::endl;
        VirtualFreeEx(hProcess, allocatedMem, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
    LPVOID loadLibAddr = (LPVOID)GetProcAddress(hKernel32, "LoadLibraryA");

    HANDLE hThread = CreateRemoteThread(hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)loadLibAddr, allocatedMem, 0, NULL);
    if (hThread == NULL) {
        std::cerr << "Failed to create remote thread. Error: " << GetLastError() << std::endl;
        VirtualFreeEx(hProcess, allocatedMem, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    WaitForSingleObject(hThread, INFINITE);
    VirtualFreeEx(hProcess, allocatedMem, 0, MEM_RELEASE);
    CloseHandle(hThread);
    CloseHandle(hProcess);
    return true;
}

bool VerifyHMAC(const std::string& data, const std::string& timestamp, const std::string& receivedHMAC) {
    std::string message = data + "|" + timestamp;

    unsigned char hmac[EVP_MAX_MD_SIZE];
    unsigned int len = 0;

    HMAC(EVP_sha256(), secretKey, static_cast<int>(strlen(secretKey)), reinterpret_cast<const unsigned char*>(message.c_str()), static_cast<int>(message.size()), hmac, &len);

    std::ostringstream computedHMACStream;
    for (unsigned int i = 0; i < len; ++i) {
        computedHMACStream << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hmac[i]);
    }

    std::string computedHMAC = computedHMACStream.str();

    return computedHMAC == receivedHMAC;
}

bool IsTimestampValid(const std::string& timestamp) {
    std::time_t now = std::time(nullptr);
    std::time_t receivedTime = std::stoll(timestamp);
    return std::abs(now - receivedTime) <= 10; // 10 seconds window
}

void PipeServer() {

    std::cout << "Starting named pipe server..." << std::endl;

    HANDLE hPipe;
    DWORD bytesRead;
    const size_t bufferSize = 1024;
    char buffer[bufferSize];

    hPipe = CreateNamedPipeA(
        pipeName,
        PIPE_ACCESS_INBOUND,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
        1,
        bufferSize,
        bufferSize,
        0,
        NULL);

    if (hPipe == INVALID_HANDLE_VALUE) {
        std::cerr << "Failed to create named pipe. Error: " << GetLastError() << std::endl;
        return;
    }

    while (true) {
        if (ConnectNamedPipe(hPipe, NULL) || GetLastError() == ERROR_PIPE_CONNECTED) {
            std::string receivedData;
            while (ReadFile(hPipe, buffer, bufferSize, &bytesRead, NULL) && bytesRead > 0) {
                receivedData.append(buffer, bytesRead);
            }

            // Parse the message: data|timestamp|HMAC
            std::istringstream ss(receivedData);
            std::cout << "Received data: " << receivedData << std::endl;
            std::string data, timestamp, hmac;
            getline(ss, data, '|');
            getline(ss, timestamp, '|');
            getline(ss, hmac);

            if (VerifyHMAC(data, timestamp, hmac) && IsTimestampValid(timestamp)) {
                std::cout << "Received and verified clipboard data: " << data << std::endl;
            }
            else {
                std::cerr << "Invalid HMAC or timestamp. Potential tampering detected!" << std::endl;
            }

            DisconnectNamedPipe(hPipe);
        }
    }

    CloseHandle(hPipe);
}



void MonitorAndInject() {
    std::vector<DWORD> injectedProcesses(targetApps.size(), 0);

    std::thread pipeThread(PipeServer);
    pipeThread.detach();

    while (true) {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32 processEntry = {};
        processEntry.dwSize = sizeof(PROCESSENTRY32);

        if (Process32First(snapshot, &processEntry)) {
            do {
                for (size_t i = 0; i < targetApps.size(); ++i) {
                    //std::cout << "Target App: " << targetApps[i].c_str() << std::endl;
                    std::wstring wsExeFile(processEntry.szExeFile);
                    std::string exeFile(wsExeFile.begin(), wsExeFile.end());
                    //std::cout << "ProcessEntry szExeFile: " << exeFile << std::endl;
                    if (strcmp(exeFile.c_str(), targetApps[i].c_str()) == 0 && injectedProcesses[i] != processEntry.th32ProcessID) {
                        std::cout << "Injecting DLL into: " << exeFile << std::endl;
                        if (InjectDLL(processEntry.th32ProcessID)) {
                            injectedProcesses[i] = processEntry.th32ProcessID;
                        }
                    }
                }
            } while (Process32Next(snapshot, &processEntry));
        }

        CloseHandle(snapshot);
        Sleep(2000); // Avoid high CPU usage
    }
}

int main() {
    std::cout << "Monitoring and injection system started." << std::endl;

    std::string secretKey = GetOrCreateRegistryKey();
    if (secretKey.empty()) {
        std::cerr << "Failed to generate or retrieve secret key!" << std::endl;
        return 1;
    }

    // saving the value to global key
	::secretKey = secretKey.c_str();

    MonitorAndInject();
    return 0;
}