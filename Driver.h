#pragma once
#include <windows.h>
#include <winternl.h>
#include <TlHelp32.h>
#include <cstdint>
#include <string>
#include <iostream>
#include <sstream>
#include <iomanip>
#include "Logger.h"

#pragma comment(lib, "ntdll.lib")

// Custom PEB structures to avoid conflicts with winternl.h
typedef struct _MY_PEB_LDR_DATA {
    ULONG Length;
    BOOLEAN Initialized;
    PVOID SsHandle;
    LIST_ENTRY InLoadOrderModuleList;
    LIST_ENTRY InMemoryOrderModuleList;
    LIST_ENTRY InInitializationOrderModuleList;
} MY_PEB_LDR_DATA, *PMY_PEB_LDR_DATA;

typedef struct _MY_LDR_DATA_TABLE_ENTRY {
    LIST_ENTRY InLoadOrderLinks;
    LIST_ENTRY InMemoryOrderLinks;
    LIST_ENTRY InInitializationOrderLinks;
    PVOID DllBase;
    PVOID EntryPoint;
    ULONG SizeOfImage;
    UNICODE_STRING FullDllName;
    UNICODE_STRING BaseDllName;
} MY_LDR_DATA_TABLE_ENTRY, *PMY_LDR_DATA_TABLE_ENTRY;

namespace Driver {
    // Get process ID by name
    inline DWORD GetProcessId(const wchar_t* processName) {
        std::wstring ws(processName);
        std::string nameStr(ws.begin(), ws.end());
        LOG("Searching for process: " + nameStr);
        
        DWORD processId = 0;
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot != INVALID_HANDLE_VALUE) {
            PROCESSENTRY32W pe;
            pe.dwSize = sizeof(pe);
            if (Process32FirstW(snapshot, &pe)) {
                do {
                    if (_wcsicmp(pe.szExeFile, processName) == 0) {
                        processId = pe.th32ProcessID;
                        break;
                    }
                } while (Process32NextW(snapshot, &pe));
            }
            CloseHandle(snapshot);
        }
        
        if (processId) {
            LOG("Found process with PID: " + std::to_string(processId));
        } else {
            LOG_ERROR("Process not found");
        }
        
        return processId;
    }

    // Get process handle
    inline HANDLE GetProcessHandle(DWORD processId) {
        LOG("Opening process with PID: " + std::to_string(processId));
        
        HANDLE hProcess = OpenProcess(
            PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION,
            FALSE, processId
        );
        
        DWORD error = GetLastError();
        
        if (!hProcess || hProcess == INVALID_HANDLE_VALUE) {
            LOG_ERROR("Failed to open process. Error code: " + std::to_string(error));
        } else {
            LOG_SUCCESS("Process handle opened successfully");
        }
        
        return hProcess;
    }

    // Read memory (backward compatible)
    template<typename T>
    inline T Read(HANDLE hProcess, uintptr_t address) {
        T buffer;
        ReadProcessMemory(hProcess, (LPCVOID)address, &buffer, sizeof(T), nullptr);
        return buffer;
    }

    // Write memory
    template<typename T>
    inline bool Write(HANDLE hProcess, uintptr_t address, const T& value) {
        return WriteProcessMemory(hProcess, (LPVOID)address, &value, sizeof(T), nullptr);
    }

    // Read raw bytes
    inline bool ReadRawMemory(HANDLE hProcess, uintptr_t address, void* buffer, size_t size) {
        SIZE_T bytesRead;
        return ReadProcessMemory(hProcess, (LPCVOID)address, buffer, size, &bytesRead);
    }

    // Get module base address by walking PEB directly
    inline uintptr_t GetModuleBaseAddress(HANDLE hProcess, const wchar_t* moduleName) {
        std::wstring ws(moduleName);
        std::string nameStr(ws.begin(), ws.end());
        LOG("Getting module base for: " + nameStr);
        
        // Get NtQueryInformationProcess
        typedef NTSTATUS(NTAPI* pfnNtQueryInformationProcess)(
            HANDLE ProcessHandle,
            PROCESSINFOCLASS ProcessInformationClass,
            PVOID ProcessInformation,
            ULONG ProcessInformationLength,
            PULONG ReturnLength
        );
        
        HMODULE hNtdll = GetModuleHandleW(L"ntdll.dll");
        if (!hNtdll) {
            LOG_ERROR("Failed to get ntdll.dll handle");
            return 0;
        }
        
        auto NtQueryInformationProcess = (pfnNtQueryInformationProcess)GetProcAddress(hNtdll, "NtQueryInformationProcess");
        if (!NtQueryInformationProcess) {
            LOG_ERROR("Failed to get NtQueryInformationProcess address");
            return 0;
        }
        
        // Get PEB address
        PROCESS_BASIC_INFORMATION pbi;
        ULONG returnLength;
        NTSTATUS status = NtQueryInformationProcess(hProcess, ProcessBasicInformation, &pbi, sizeof(pbi), &returnLength);
        
        if (status != 0) {
            LOG_ERROR("NtQueryInformationProcess failed with status: 0x" + std::to_string(status));
            return 0;
        }
        
        LOG_SUCCESS("Got PEB address");
        
        // Read PEB
        uintptr_t pebAddress = (uintptr_t)pbi.PebBaseAddress;
        PEB peb;
        if (!ReadRawMemory(hProcess, pebAddress, &peb, sizeof(peb))) {
            LOG_ERROR("Failed to read PEB");
            return 0;
        }
        
        // Read PEB_LDR_DATA
        uintptr_t ldrAddress = (uintptr_t)peb.Ldr;
        MY_PEB_LDR_DATA ldr;
        if (!ReadRawMemory(hProcess, ldrAddress, &ldr, sizeof(ldr))) {
            LOG_ERROR("Failed to read PEB_LDR_DATA");
            return 0;
        }
        
        LOG_SUCCESS("Got module list head");
        
        // Walk InLoadOrderModuleList
        uintptr_t head = ldrAddress + offsetof(MY_PEB_LDR_DATA, InLoadOrderModuleList);
        uintptr_t entry = (uintptr_t)ldr.InLoadOrderModuleList.Flink;
        
        int moduleCount = 0;
        while (entry != head) {
            MY_LDR_DATA_TABLE_ENTRY moduleEntry;
            if (!ReadRawMemory(hProcess, entry, &moduleEntry, sizeof(moduleEntry))) {
                LOG_ERROR("Failed to read module entry");
                break;
            }
            
            if (moduleEntry.DllBase && moduleEntry.BaseDllName.Buffer) {
                // Read module name
                wchar_t nameBuffer[260];
                uintptr_t nameAddress = (uintptr_t)moduleEntry.BaseDllName.Buffer;
                size_t nameLength = moduleEntry.BaseDllName.Length / sizeof(wchar_t);
                
                if (nameLength > 0 && nameLength < 260 && ReadRawMemory(hProcess, nameAddress, nameBuffer, nameLength * sizeof(wchar_t))) {
                    nameBuffer[nameLength] = L'\0';
                    
                    moduleCount++;
                    std::wstring modNameW(nameBuffer);
                    std::string modNameA(modNameW.begin(), modNameW.end());
                    LOG("Module " + std::to_string(moduleCount) + ": " + modNameA);
                    
                    if (_wcsicmp(nameBuffer, moduleName) == 0) {
                        uintptr_t baseAddress = (uintptr_t)moduleEntry.DllBase;
                        LOG_SUCCESS("Found module base: 0x" + std::to_string(baseAddress));
                        return baseAddress;
                    }
                }
            }
            
            entry = (uintptr_t)moduleEntry.InLoadOrderLinks.Flink;
        }
        
        LOG_ERROR("Module not found. Total modules scanned: " + std::to_string(moduleCount));
        return 0;
    }

    // Legacy compatibility
    inline uintptr_t GetModuleBase(HANDLE hProcess, const wchar_t* moduleName) {
        return GetModuleBaseAddress(hProcess, moduleName);
    }
}
