// Zero-dependency native Windows launcher for PrUn Ops.
// Keeps the extracted folder clean (only prunops.exe + docs at root) while all
// Qt6 DLLs, plugins, QML modules, and prunops-app.exe live inside runtime\.

#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static const wchar_t *skipExecutableArg(const wchar_t *cmdLine) {
    if (!cmdLine)
        return L"";
    const wchar_t *p = cmdLine;
    while (*p == L' ' || *p == L'\t')
        ++p;
    if (*p == L'"') {
        ++p;
        while (*p && *p != L'"')
            ++p;
        if (*p == L'"')
            ++p;
    } else {
        while (*p && *p != L' ' && *p != L'\t')
            ++p;
    }
    while (*p == L' ' || *p == L'\t')
        ++p;
    return p;
}

static size_t wlen(const wchar_t *s) {
    size_t n = 0;
    while (s[n])
        ++n;
    return n;
}

static void wcopy(wchar_t *dst, const wchar_t *src) {
    while (*src)
        *dst++ = *src++;
    *dst = L'\0';
}

static void wappend(wchar_t *dst, const wchar_t *src) {
    wcopy(dst + wlen(dst), src);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmdLine, int nCmdShow) {
    (void)hInst;
    (void)hPrev;
    (void)lpCmdLine;
    (void)nCmdShow;

    wchar_t selfPath[32768];
    DWORD len = GetModuleFileNameW(NULL, selfPath, (DWORD)(sizeof(selfPath) / sizeof(selfPath[0])));
    if (len == 0 || len >= (DWORD)(sizeof(selfPath) / sizeof(selfPath[0]))) {
        MessageBoxW(NULL,
                    L"Could not determine the PrUn Ops launcher directory.",
                    L"PrUn Ops — Launch Error",
                    MB_OK | MB_ICONERROR);
        return 1;
    }

    // Strip executable filename to get the root folder containing runtime\.
    wchar_t *lastSep = NULL;
    for (wchar_t *p = selfPath; *p; ++p) {
        if (*p == L'\\' || *p == L'/')
            lastSep = p;
    }
    if (lastSep)
        *(lastSep + 1) = L'\0';
    else
        selfPath[0] = L'\0';

    const wchar_t *relApp = L"runtime\\prunops-app.exe";
    const size_t appPathCap = wlen(selfPath) + wlen(relApp) + 1;
    wchar_t *appPath = (wchar_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, appPathCap * sizeof(wchar_t));
    if (!appPath)
        return 1;
    wcopy(appPath, selfPath);
    wappend(appPath, relApp);

    if (GetFileAttributesW(appPath) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(NULL,
                    L"Could not find runtime\\prunops-app.exe.\n\n"
                    L"Make sure you extracted the entire prunops-windows-x64.zip archive "
                    L"and keep the runtime folder next to prunops.exe.",
                    L"PrUn Ops — Missing Runtime Folder",
                    MB_OK | MB_ICONERROR);
        HeapFree(GetProcessHeap(), 0, appPath);
        return 1;
    }

    const wchar_t *rawArgs = skipExecutableArg(GetCommandLineW());
    const int hasArgs = (rawArgs && rawArgs[0] != L'\0');

    const size_t cmdCap = wlen(appPath) + (hasArgs ? wlen(rawArgs) + 4 : 4);
    wchar_t *cmdBuf = (wchar_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, cmdCap * sizeof(wchar_t));
    if (!cmdBuf) {
        HeapFree(GetProcessHeap(), 0, appPath);
        return 1;
    }
    wcopy(cmdBuf, L"\"");
    wappend(cmdBuf, appPath);
    wappend(cmdBuf, L"\"");
    if (hasArgs) {
        wappend(cmdBuf, L" ");
        wappend(cmdBuf, rawArgs);
    }

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);

    const BOOL ok = CreateProcessW(
        appPath,
        cmdBuf,
        NULL,
        NULL,
        TRUE,
        0,
        NULL,
        NULL,
        &si,
        &pi);

    HeapFree(GetProcessHeap(), 0, cmdBuf);

    if (!ok) {
        MessageBoxW(NULL,
                    L"Failed to start runtime\\prunops-app.exe.\n\n"
                    L"Check that Windows Defender or SmartScreen did not quarantine files in the runtime folder.",
                    L"PrUn Ops — Launch Error",
                    MB_OK | MB_ICONERROR);
        HeapFree(GetProcessHeap(), 0, appPath);
        return 1;
    }

    HeapFree(GetProcessHeap(), 0, appPath);

    DWORD exitCode = 0;
    if (hasArgs) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &exitCode);
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (int)exitCode;
}
