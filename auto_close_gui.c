#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <psapi.h>
#include <stdio.h>
#include <wchar.h>
#include <process.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "psapi.lib")

// 控件ID
#define ID_LISTVIEW 1001
#define ID_BTN_REFRESH 1002
#define ID_BTN_START 1003
#define ID_BTN_STOP 1004
#define ID_EDIT_DELAY 1005
#define ID_CHECK_FORCE 1006
#define ID_LOGLIST 1007
#define ID_BTN_TOPMOST 1008

// 自定义消息
#define WM_UPDATE_STATUS (WM_USER + 1)

// 全局变量
HINSTANCE hInst;
HWND hWndMain, hListView, hEditDelay, hCheckForce, hBtnStart, hBtnStop, hBtnRefresh, hLogList, hBtnTopmost;
BOOL g_isMonitoring = FALSE;
BOOL g_isTopmost = FALSE;
HANDLE g_monitorThread = NULL;
int g_closeCount = 0;

typedef struct {
    wchar_t title[256];
    wchar_t processName[MAX_PATH];
    DWORD processId;
    int delaySeconds;
    BOOL useForce;
} MonitorParams;

MonitorParams g_currentTask;

// 函数声明
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void RefreshList(HWND hList);
void StartMonitoring();
void StopMonitoring();
void AddToLog(const wchar_t* message);
unsigned __stdcall MonitorThread(void* pArguments);

// 窗口类名和标题
const wchar_t g_szClassName[] = L"AutoCloseGUIClass";
const wchar_t g_szAppName[] = L"自动关闭窗口工具 - 可视化版";

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
    hInst = hInstance;
    InitCommonControls();
    
    WNDCLASSEXW wc;
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = 0;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = g_szClassName;
    wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassExW(&wc)) {
        MessageBoxW(NULL, L"窗口注册失败！", L"错误", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    hWndMain = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        g_szClassName,
        g_szAppName,
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 620, 520,
        NULL, NULL, hInstance, NULL
    );

    if (hWndMain == NULL) {
        MessageBoxW(NULL, L"窗口创建失败！", L"错误", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    ShowWindow(hWndMain, nCmdShow);
    UpdateWindow(hWndMain);

    MSG Msg;
    while (GetMessageW(&Msg, NULL, 0, 0) > 0) {
        TranslateMessage(&Msg);
        DispatchMessageW(&Msg);
    }
    return Msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            // 进程列表 (高度缩小为 200)
            hListView = CreateWindowExW(0, WC_LISTVIEWW, L"", 
                WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
                10, 10, 585, 200, hwnd, (HMENU)ID_LISTVIEW, hInst, NULL);
            SendMessageW(hListView, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            
            LVCOLUMNW lvc;
            lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            lvc.pszText = L"窗口标题"; lvc.cx = 280; SendMessageW(hListView, LVM_INSERTCOLUMNW, 0, (LPARAM)&lvc);
            lvc.pszText = L"进程名称"; lvc.cx = 180; SendMessageW(hListView, LVM_INSERTCOLUMNW, 1, (LPARAM)&lvc);
            lvc.pszText = L"PID"; lvc.cx = 80; SendMessageW(hListView, LVM_INSERTCOLUMNW, 2, (LPARAM)&lvc);

            // 控制区域
            CreateWindowW(L"STATIC", L"延时(秒):", WS_CHILD | WS_VISIBLE, 10, 225, 70, 20, hwnd, NULL, hInst, NULL);
            hEditDelay = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"5", WS_CHILD | WS_VISIBLE | ES_NUMBER, 80, 222, 50, 22, hwnd, (HMENU)ID_EDIT_DELAY, hInst, NULL);
            hCheckForce = CreateWindowW(L"BUTTON", L"强制终止进程 (Kill)", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 150, 222, 160, 22, hwnd, (HMENU)ID_CHECK_FORCE, hInst, NULL);
            
            hBtnRefresh = CreateWindowW(L"BUTTON", L"刷新列表", WS_CHILD | WS_VISIBLE, 10, 260, 100, 35, hwnd, (HMENU)ID_BTN_REFRESH, hInst, NULL);
            hBtnStart = CreateWindowW(L"BUTTON", L"开始监控", WS_CHILD | WS_VISIBLE, 120, 260, 100, 35, hwnd, (HMENU)ID_BTN_START, hInst, NULL);
            hBtnStop = CreateWindowW(L"BUTTON", L"停止监控", WS_CHILD | WS_VISIBLE | WS_DISABLED, 230, 260, 100, 35, hwnd, (HMENU)ID_BTN_STOP, hInst, NULL);
            hBtnTopmost = CreateWindowW(L"BUTTON", L"窗口置顶", WS_CHILD | WS_VISIBLE, 495, 260, 100, 35, hwnd, (HMENU)ID_BTN_TOPMOST, hInst, NULL);
            
            // 历史记录区域
            CreateWindowW(L"STATIC", L"执行历史记录:", WS_CHILD | WS_VISIBLE, 10, 310, 150, 20, hwnd, NULL, hInst, NULL);
            hLogList = CreateWindowExW(0, WC_LISTVIEWW, L"", 
                WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
                10, 335, 585, 120, hwnd, (HMENU)ID_LOGLIST, hInst, NULL);
            SendMessageW(hLogList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            
            lvc.pszText = L"序号"; lvc.cx = 50; SendMessageW(hLogList, LVM_INSERTCOLUMNW, 0, (LPARAM)&lvc);
            lvc.pszText = L"时间"; lvc.cx = 100; SendMessageW(hLogList, LVM_INSERTCOLUMNW, 1, (LPARAM)&lvc);
            lvc.pszText = L"操作详情"; lvc.cx = 400; SendMessageW(hLogList, LVM_INSERTCOLUMNW, 2, (LPARAM)&lvc);

            RefreshList(hListView);
            AddToLog(L"程序就绪。");
            break;
        }
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case ID_BTN_REFRESH: RefreshList(hListView); break;
                case ID_BTN_START: StartMonitoring(); break;
                case ID_BTN_STOP: StopMonitoring(); break;
                case ID_BTN_TOPMOST: {
                    g_isTopmost = !g_isTopmost;
                    if (g_isTopmost) {
                        SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                        SetWindowTextW(hBtnTopmost, L"取消置顶");
                        AddToLog(L"窗口已设置置顶。");
                    } else {
                        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                        SetWindowTextW(hBtnTopmost, L"窗口置顶");
                        AddToLog(L"窗口已取消置顶。");
                    }
                    break;
                }
            }
            break;
        }
        case WM_UPDATE_STATUS: {
            AddToLog((LPCWSTR)lParam);
            break;
        }
        case WM_DESTROY:
            StopMonitoring();
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

void AddToLog(const wchar_t* message) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t timeStr[20], countStr[10];
    
    // 生成序号和时间
    swprintf(timeStr, 20, L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
    
    // 如果是执行成功的记录，则增加计数
    if (wcsstr(message, L"[执行成功]") != NULL) {
        swprintf(countStr, 10, L"%d", ++g_closeCount);
    } else {
        wcscpy(countStr, L"-");
    }

    LVITEMW lvi = { 0 };
    lvi.mask = LVIF_TEXT;
    lvi.pszText = countStr;
    lvi.iItem = (int)SendMessageW(hLogList, LVM_GETITEMCOUNT, 0, 0);
    int index = (int)SendMessageW(hLogList, LVM_INSERTITEMW, 0, (LPARAM)&lvi);
    
    // 设置子项，为了稳定性，逐个定义 LVITEMW 结构
    LVITEMW lviTime = { 0 };
    lviTime.iSubItem = 1;
    lviTime.pszText = timeStr;
    SendMessageW(hLogList, LVM_SETITEMTEXTW, index, (LPARAM)&lviTime);
    
    LVITEMW lviMsg = { 0 };
    lviMsg.iSubItem = 2;
    lviMsg.pszText = (LPWSTR)message;
    SendMessageW(hLogList, LVM_SETITEMTEXTW, index, (LPARAM)&lviMsg);
    
    // 自动滚动到底部
    SendMessageW(hLogList, LVM_ENSUREVISIBLE, index, FALSE);
}

void GetProcessNameGUI(DWORD processId, wchar_t* outName, size_t size) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (hProcess) {
        if (GetModuleBaseNameW(hProcess, NULL, outName, size) == 0) {
            wcscpy(outName, L"Unknown");
        }
        CloseHandle(hProcess);
    } else {
        wcscpy(outName, L"N/A");
    }
}

BOOL CALLBACK EnumWindowsProcGUI(HWND hwnd, LPARAM lParam) {
    if (!IsWindowVisible(hwnd)) return TRUE;
    wchar_t title[256];
    if (GetWindowTextW(hwnd, title, 256) > 0) {
        HWND hList = (HWND)lParam;
        DWORD pid;
        GetWindowThreadProcessId(hwnd, &pid);
        wchar_t procName[MAX_PATH];
        GetProcessNameGUI(pid, procName, MAX_PATH);
        
        LVITEMW lvi = { 0 };
        lvi.mask = LVIF_TEXT;
        lvi.pszText = title;
        lvi.iItem = (int)SendMessageW(hList, LVM_GETITEMCOUNT, 0, 0);
        int index = (int)SendMessageW(hList, LVM_INSERTITEMW, 0, (LPARAM)&lvi);
        
        LVITEMW lviProc = { 0 };
        lviProc.iSubItem = 1;
        lviProc.pszText = procName;
        SendMessageW(hList, LVM_SETITEMTEXTW, index, (LPARAM)&lviProc);
        
        wchar_t pidStr[20];
        swprintf(pidStr, 20, L"%lu", pid);
        LVITEMW lviPid = { 0 };
        lviPid.iSubItem = 2;
        lviPid.pszText = pidStr;
        SendMessageW(hList, LVM_SETITEMTEXTW, index, (LPARAM)&lviPid);
    }
    return TRUE;
}

void RefreshList(HWND hList) {
    SendMessageW(hList, LVM_DELETEALLITEMS, 0, 0);
    EnumWindows(EnumWindowsProcGUI, (LPARAM)hList);
}

void StartMonitoring() {
    int index = (int)SendMessageW(hListView, LVM_GETNEXTITEM, -1, LVNI_SELECTED);
    if (index == -1) {
        MessageBoxW(hWndMain, L"请先在列表中选择一个目标窗口！", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }

    LVITEMW lvi = { 0 };
    lvi.mask = LVIF_TEXT;
    lvi.iSubItem = 0;
    lvi.pszText = g_currentTask.title;
    lvi.cchTextMax = 256;
    SendMessageW(hListView, LVM_GETITEMTEXTW, index, (LPARAM)&lvi);

    lvi.iSubItem = 1;
    lvi.pszText = g_currentTask.processName;
    lvi.cchTextMax = MAX_PATH;
    SendMessageW(hListView, LVM_GETITEMTEXTW, index, (LPARAM)&lvi);
    
    wchar_t delayText[10];
    GetWindowTextW(hEditDelay, delayText, 10);
    g_currentTask.delaySeconds = _wtoi(delayText);
    g_currentTask.useForce = (SendMessageW(hCheckForce, BM_GETCHECK, 0, 0) == BST_CHECKED);

    g_isMonitoring = TRUE;
    EnableWindow(hBtnStart, FALSE);
    EnableWindow(hBtnStop, TRUE);
    EnableWindow(hListView, FALSE);
    EnableWindow(hEditDelay, FALSE);
    EnableWindow(hCheckForce, FALSE);
    AddToLog(L"正在启动监控...");

    g_monitorThread = (HANDLE)_beginthreadex(NULL, 0, MonitorThread, NULL, 0, NULL);
    
    wchar_t status[512];
    swprintf(status, 512, L"监控中: %ls (%ls)", g_currentTask.title, g_currentTask.useForce ? L"强制" : L"礼貌");
    SetWindowTextW(hWndMain, status);
}

void StopMonitoring() {
    g_isMonitoring = FALSE;
    if (g_monitorThread) {
        WaitForSingleObject(g_monitorThread, 1000);
        CloseHandle(g_monitorThread);
        g_monitorThread = NULL;
    }
    EnableWindow(hBtnStart, TRUE);
    EnableWindow(hBtnStop, FALSE);
    EnableWindow(hListView, TRUE);
    EnableWindow(hEditDelay, TRUE);
    EnableWindow(hCheckForce, TRUE);
    AddToLog(L"监控已手动停止。");
    SetWindowTextW(hWndMain, g_szAppName);
}

unsigned __stdcall MonitorThread(void* pArguments) {
    while (g_isMonitoring) {
        HWND targetHwnd = FindWindowW(NULL, g_currentTask.title);
        if (targetHwnd != NULL && IsWindowVisible(targetHwnd)) {
            if (g_currentTask.delaySeconds > 0) {
                for (int i = 0; i < g_currentTask.delaySeconds * 10; i++) {
                    if (!g_isMonitoring) return 0;
                    Sleep(100);
                }
            }

            if (g_currentTask.useForce) {
                DWORD pid;
                GetWindowThreadProcessId(targetHwnd, &pid);
                HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
                if (hProc) { TerminateProcess(hProc, 0); CloseHandle(hProc); }
            } else {
                PostMessageW(targetHwnd, WM_CLOSE, 0, 0);
            }
            
            
            // 重要：使用 SendMessageW 同步更新，确保在函数返回前 UI 已处理完字符串
            wchar_t logMsg[512];
            swprintf(logMsg, 512, L"[执行成功] 已关闭: %ls", g_currentTask.title);
            SendMessageW(hWndMain, WM_UPDATE_STATUS, 0, (LPARAM)logMsg);
            Sleep(2000);
        }
        Sleep(1000);
    }
    return 0;
}
