#include <windows.h>
#include <winternl.h> // Most NT structures live here
#include <stdint.h>

// We need to define the function since it's not in standard headers
typedef NTSTATUS (NTAPI *pRtlCreateUserProcess)(
    PUNICODE_STRING NtImagePathName,
    ULONG Attributes,
    PVOID ProcessParameters,
    PSECURITY_DESCRIPTOR ProcessSecurityDescriptor,
    PSECURITY_DESCRIPTOR ThreadSecurityDescriptor,
    HANDLE ParentProcess,
    BOOLEAN InheritHandles,
    HANDLE DebugPort,
    HANDLE ExceptionPort,
    PVOID ProcessInformation
);

// some methods because mingw doesn't provide us with
size_t wcslen(const wchar_t* s) {
    const wchar_t* p = s;
    while (*p) p++;
    return p - s;
}

// Minimalist Entry Point
void _start() {
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    pRtlCreateUserProcess _RtlCreateUserProcess = 
        (pRtlCreateUserProcess)GetProcAddress(ntdll, "RtlCreateUserProcess");

    // 1. Path to Services Control Manager
    // Note: We use the NT path format
    UNICODE_STRING ntPath;
    wchar_t pathBuf[] = L"\\??\\C:\\Windows\\System32\\services.exe";
    ntPath.Buffer = pathBuf;
    ntPath.Length = (unsigned short)(wcslen(pathBuf) * sizeof(wchar_t));
    ntPath.MaximumLength = (unsigned short)sizeof(pathBuf);

    // 2. Output structure for the new process
    // In a real wininit, you'd save these handles to manage the child
    uint8_t processInfo[100] = {0}; 

    // 3. Launch Services.exe
    // We pass NULL for parameters for the absolute bare minimum
    if (_RtlCreateUserProcess) {
        _RtlCreateUserProcess(
            &ntPath, 
            0x00000002, // OBJ_CASE_INSENSITIVE
            NULL, NULL, NULL, 
            (HANDLE)-1, // Current Process
            TRUE, NULL, NULL, 
            &processInfo
        );
    }

    // 4. The Watchdog Loop
    // If this function ends, the Kernel triggers 0xEF (CRITICAL_PROCESS_DIED)
    while (1) {
        Sleep(1000);
    }
}
