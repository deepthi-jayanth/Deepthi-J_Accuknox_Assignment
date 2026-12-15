#include <Windows.h>
#include <stdio.h>
#include <assert.h>

int main(int argc, const char* argv[]) {
    if (argc < 3) {
        printf("Usage: Injector <pid> <dllpath>\n");
        return 0;
    }

    auto pid = atoi(argv[1]);

    HANDLE hprocess = OpenProcess(PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_CREATE_THREAD, FALSE, pid);
    if (!hprocess) {
        printf("Error opening process (%u)\n", GetLastError());
        return 1;
    }

    // Allocate memory in the target process for the DLL path
    auto p = VirtualAllocEx(hprocess, nullptr, 1 << 12, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!p) {
        printf("Error allocating memory in target process (%u)\n", GetLastError());
        CloseHandle(hprocess);
        return 1;
    }

    // Write the DLL path into the allocated memory
    WriteProcessMemory(hprocess, p, argv[2], strlen(argv[2]) + 1, nullptr);

    // Correct the spelling of "kernel32.dll"
    auto hKernel32 = GetModuleHandle(L"kernel32.dll");
    if (!hKernel32) {
        printf("Error getting handle for kernel32.dll (%u)\n", GetLastError());
        VirtualFreeEx(hprocess, p, 0, MEM_RELEASE);
        CloseHandle(hprocess);
        return 1;
    }

    // Get the address of LoadLibraryA
    auto loadLibraryAddr = GetProcAddress(hKernel32, "LoadLibraryA");
    if (!loadLibraryAddr) {
        printf("Error getting address of LoadLibraryA (%u)\n", GetLastError());
        VirtualFreeEx(hprocess, p, 0, MEM_RELEASE);
        CloseHandle(hprocess);
        return 1;
    }

    // Create a remote thread in the target process to load the DLL
    auto hThread = CreateRemoteThread(hprocess, nullptr, 0, (LPTHREAD_START_ROUTINE)loadLibraryAddr, p, 0, nullptr);
    if (!hThread) {
        printf("Error creating remote thread (%u)\n", GetLastError());
        VirtualFreeEx(hprocess, p, 0, MEM_RELEASE);
        CloseHandle(hprocess);
        return 1;
    }

    // Wait for the thread to finish
    WaitForSingleObject(hThread, INFINITE);

    // Clean up
    CloseHandle(hThread);
    VirtualFreeEx(hprocess, p, 0, MEM_RELEASE);
    CloseHandle(hprocess);

    return 0;
}