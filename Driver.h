#pragma once
#include <windows.h>
#include <psapi.h>
#include <TlHelp32.h>
#include <cstdint>
#include <string>
#include <iostream>

#pragma comment(lib, "psapi.lib")

namespace Driver {
    inline DWORD GetProcessId(const wchar_t* processName) {
        DWORD pid = 0;
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot != INVALID_HANDLE_VALUE) {
            PROCESSENTRY32W entry;
            entry.dwSize = sizeof(entry);
            if (Process32FirstW(snapshot, &entry)) {
                do {
                    if (!_wcsicmp(entry.szExeFile, processName)) {
                        pid = entry.th32ProcessID;
                        break;
                    }
                } while (Process32NextW(snapshot, &entry));
            }
            CloseHandle(snapshot);
        }
        return pid;
    }

    inline HANDLE GetProcessHandle(DWORD pid) {
        return OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    }

    template<typename T>
    inline T Read(HANDLE hProcess, uintptr_t address) {
        T buffer;
        ReadProcessMemory(hProcess, (LPCVOID)address, &buffer, sizeof(T), nullptr);
        return buffer;
    }

    template<typename T>
    inline void Write(HANDLE hProcess, uintptr_t address, const T& value) {
        WriteProcessMemory(hProcess, (LPVOID)address, &value, sizeof(T), nullptr);
    }

    inline uintptr_t GetBaseAddress(HANDLE hProcess) {
        return (uintptr_t)GetModuleHandle(nullptr);
    }

    inline uintptr_t GetModuleBase(HANDLE hProcess, const wchar_t* moduleName) {
        HMODULE moduleHandles[1024];
        DWORD bytesReturned;
        
        if (EnumProcessModules(hProcess, moduleHandles, sizeof(moduleHandles), &bytesReturned)) {
            int moduleCount = bytesReturned / sizeof(HMODULE);
            
            for (int i = 0; i < moduleCount; i++) {
                wchar_t modulePath[MAX_PATH];
                if (GetModuleFileNameExW(hProcess, moduleHandles[i], modulePath, MAX_PATH)) {
                    // Get just the filename part
                    const wchar_t* fileName = wcsrchr(modulePath, L'\\');
                    if (fileName) {
                        fileName++; // Skip the backslash
                        if (!_wcsicmp(fileName, moduleName)) {
                            MODULEINFO moduleInfo;
                            if (GetModuleInformation(hProcess, moduleHandles[i], &moduleInfo, sizeof(moduleInfo))) {
                                return (uintptr_t)moduleInfo.lpBaseOfDll;
                            }
                        }
                    }
                }
            }
        }
        
        return 0;
    }
}
