#pragma once
#include <windows.h>
#include <TlHelp32.h>
#include <cstdint>
#include <string>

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

    inline uintptr_t GetModuleBase(DWORD processId, const wchar_t* moduleName) {
        uintptr_t base = 0;
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, processId);
        if (snapshot != INVALID_HANDLE_VALUE) {
            MODULEENTRY32W entry;
            entry.dwSize = sizeof(entry);
            if (Module32FirstW(snapshot, &entry)) {
                do {
                    if (!_wcsicmp(entry.szModule, moduleName)) {
                        base = (uintptr_t)entry.modBaseAddr;
                        break;
                    }
                } while (Module32NextW(snapshot, &entry));
            }
            CloseHandle(snapshot);
        }
        return base;
    }
}
