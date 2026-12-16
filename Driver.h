#pragma once
#include <windows.h>
#include <psapi.h>
#include <TlHelp32.h>
#include <cstdint>
#include <string>
#include <iostream>
#include <sstream>
#include <iomanip>
#include "Logger.h"

#pragma comment(lib, "psapi.lib")

namespace Driver {
    inline DWORD GetProcessId(const wchar_t* processName) {
        LOG("Searching for process: " + std::string(processName, processName + wcslen(processName)));
        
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
        
        if (pid) {
            std::ostringstream oss;
            oss << "Found process with PID: " << pid;
            LOG(oss.str());
        } else {
            LOG_ERROR("Process not found");
        }
        
        return pid;
    }

    inline HANDLE GetProcessHandle(DWORD pid) {
        std::ostringstream oss;
        oss << "Opening process with PID: " << pid;
        LOG(oss.str());
        
        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | PROCESS_VM_OPERATION | PROCESS_VM_WRITE, FALSE, pid);
        DWORD error = GetLastError();
        
        if (!hProcess || hProcess == INVALID_HANDLE_VALUE) {
            std::ostringstream errOss;
            errOss << "Failed to open process. Error code: " << error;
            LOG_ERROR(errOss.str());
        } else {
            LOG_SUCCESS("Process handle opened successfully");
        }
        
        return hProcess;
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
        std::ostringstream oss;
        oss << "Searching for module: " << std::string(moduleName, moduleName + wcslen(moduleName));
        LOG(oss.str());
        
        HMODULE moduleHandles[1024];
        DWORD bytesReturned;
        
        BOOL enumResult = EnumProcessModules(hProcess, moduleHandles, sizeof(moduleHandles), &bytesReturned);
        DWORD error = GetLastError();
        
        if (!enumResult) {
            std::ostringstream errOss;
            errOss << "EnumProcessModules failed. Error code: " << error;
            LOG_ERROR(errOss.str());
            return 0;
        }
        
        int moduleCount = bytesReturned / sizeof(HMODULE);
        
        std::ostringstream countOss;
        countOss << "Found " << moduleCount << " modules in process";
        LOG(countOss.str());
        
        // Log all modules found
        LOG("Listing all modules in target process:");
        for (int i = 0; i < moduleCount; i++) {
            wchar_t modulePath[MAX_PATH];
            if (GetModuleFileNameExW(hProcess, moduleHandles[i], modulePath, MAX_PATH)) {
                // Get just the filename part
                const wchar_t* fileName = wcsrchr(modulePath, L'\\');
                if (fileName) {
                    fileName++; // Skip the backslash
                    std::string fileNameStr(fileName, fileName + wcslen(fileName));
                    LOG("  - " + fileNameStr);
                }
            }
        }
        
        // Search for target module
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
                            uintptr_t baseAddr = (uintptr_t)moduleInfo.lpBaseOfDll;
                            std::ostringstream successOss;
                            successOss << "Found module base address: 0x" << std::hex << std::uppercase << baseAddr;
                            LOG_SUCCESS(successOss.str());
                            return baseAddr;
                        } else {
                            DWORD infoError = GetLastError();
                            std::ostringstream errOss;
                            errOss << "GetModuleInformation failed. Error code: " << infoError;
                            LOG_ERROR(errOss.str());
                        }
                    }
                }
            }
        }
        
        LOG_ERROR("Target module not found in process");
        return 0;
    }
}
