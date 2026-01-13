#include <stdio.h>
#include <windows.h>
#include <psapi.h>
#include <string.h>
#include <stdlib.h>

/*
 * 自动关闭窗口程序 - 交互式版本
 * 功能：从运行中的程序列表选择目标，自动监控并关闭
 * 编译: gcc auto_close_selector.c -o auto_close_selector.exe -static
 */

#define MAX_WINDOWS 100
#define CLOSE_DELAY 5000        // 关闭延迟（毫秒）
#define CHECK_INTERVAL 1000     // 检查间隔（毫秒）

// 函数声明
int TerminateProcessById(DWORD processId);

// 窗口信息结构体
typedef struct {
    HWND hwnd;
    char title[256];
    char className[256];
    DWORD processId;
    char processName[MAX_PATH];
} WindowInfo;

// 全局变量：存储枚举到的窗口
WindowInfo g_windows[MAX_WINDOWS];
int g_windowCount = 0;

// 获取进程名称
void GetProcessName(DWORD processId, char* processName, size_t size) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (hProcess) {
        char fullPath[MAX_PATH];
        if (GetModuleFileNameExA(hProcess, NULL, fullPath, MAX_PATH)) {
            // 只保留文件名部分
            char* fileName = strrchr(fullPath, '\\');
            if (fileName) {
                strncpy(processName, fileName + 1, size);
            } else {
                strncpy(processName, fullPath, size);
            }
        } else {
            strncpy(processName, "未知进程", size);
        }
        CloseHandle(hProcess);
    } else {
        strncpy(processName, "无权限获取", size);
    }
}

// 枚举窗口回调函数
BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
    if (g_windowCount >= MAX_WINDOWS) {
        return FALSE;
    }
    
    // 只处理可见窗口
    if (!IsWindowVisible(hwnd)) {
        return TRUE;
    }
    
    char title[256];
    int titleLength = GetWindowTextA(hwnd, title, sizeof(title));
    
    // 只保存有标题的窗口
    if (titleLength > 0) {
        WindowInfo* info = &g_windows[g_windowCount];
        info->hwnd = hwnd;
        strncpy(info->title, title, sizeof(info->title) - 1);
        GetClassNameA(hwnd, info->className, sizeof(info->className));
        GetWindowThreadProcessId(hwnd, &info->processId);
        GetProcessName(info->processId, info->processName, sizeof(info->processName));
        
        g_windowCount++;
    }
    
    return TRUE;
}

// 刷新窗口列表
void RefreshWindowList() {
    g_windowCount = 0;
    EnumWindows(EnumWindowsProc, 0);
}

// 显示窗口列表
void DisplayWindowList() {
    system("cls");
    printf("╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                        自动关闭窗口程序 - 交互式版本                        ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n\n");
    
    printf("当前正在运行的窗口列表：\n");
    printf("--------------------------------------------------------------------------------\n");
    printf("序号  窗口标题                          进程名称              进程ID\n");
    printf("--------------------------------------------------------------------------------\n");
    
    for (int i = 0; i < g_windowCount; i++) {
        // 截断过长的标题
        char displayTitle[40];
        if (strlen(g_windows[i].title) > 35) {
            strncpy(displayTitle, g_windows[i].title, 32);
            displayTitle[32] = '\0';
            strcat(displayTitle, "...");
        } else {
            strcpy(displayTitle, g_windows[i].title);
        }
        
        printf("%-6d%-36s%-22s%-10lu\n", 
               i + 1, 
               displayTitle,
               g_windows[i].processName,
               g_windows[i].processId);
    }
    
    printf("--------------------------------------------------------------------------------\n");
    printf("总计: %d 个窗口\n\n", g_windowCount);
}

// 关闭指定窗口
int CloseWindowByTitle(const char* windowTitle, int force, int delaySeconds) {
    HWND hwnd = FindWindowA(NULL, windowTitle);
    
    if (hwnd != NULL && IsWindowVisible(hwnd)) {
        printf("[检测到] 找到目标窗口: %s\n", windowTitle);
        if (delaySeconds > 0) {
            printf("[等待中] 将在 %d 秒后关闭...\n", delaySeconds);
            Sleep(delaySeconds * 1000);
        } else {
            printf("[执行中] 立即关闭窗口...\n");
        }
        
        if (force) {
            DWORD processId;
            GetWindowThreadProcessId(hwnd, &processId);
            return TerminateProcessById(processId);
        } else {
            // 发送关闭消息
            if (PostMessage(hwnd, WM_CLOSE, 0, 0)) {
                printf("[成功] 已关闭窗口\n\n");
                return 1;
            } else {
                printf("[失败] 无法关闭窗口，可能需要管理员权限\n\n");
            }
        }
    }
    
    return 0;
}

// 强制终止进程
int TerminateProcessById(DWORD processId) {
    HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, processId);
    if (hProcess) {
        if (TerminateProcess(hProcess, 0)) {
            CloseHandle(hProcess);
            printf("[成功] 已强制终止进程 (PID: %lu)\n\n", processId);
            return 1;
        }
        CloseHandle(hProcess);
    }
    printf("[失败] 无法终止进程，可能需要管理员权限\n\n");
    return 0;
}

// 监控模式
void MonitorMode(int selectedIndex, int force, int delaySeconds) {
    WindowInfo target = g_windows[selectedIndex];
    int closeCount = 0;
    
    system("cls");
    printf("╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                              监控模式已启动                                  ║\n");
    printf("║                      (%s)                      ║\n", force ? "强制终止模式" : "礼貌关闭模式");
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n\n");
    
    printf("监控目标:\n");
    printf("  窗口标题: %s\n", target.title);
    printf("  进程名称: %s\n", target.processName);
    printf("  进程ID:   %lu (当前)\n\n", target.processId);
    
    printf("配置参数:\n");
    printf("  检测间隔: %d 毫秒 (%.1f 秒)\n", CHECK_INTERVAL, CHECK_INTERVAL / 1000.0);
    printf("  关闭延迟: %d 秒\n", delaySeconds);
    printf("  关闭策略: %s\n\n", force ? "强制终止进程 (Kill)" : "发送关闭消息 (Close)");
    
    printf("════════════════════════════════════════════════════════════════════════════════\n");
    printf("程序正在运行... (按 Ctrl+C 退出)\n");
    printf("════════════════════════════════════════════════════════════════════════════════\n\n");
    
    // 持续监控
    while (1) {
        if (CloseWindowByTitle(target.title, force, delaySeconds)) {
            closeCount++;
            printf("[统计] 已关闭窗口 %d 次\n", closeCount);
        }
        
        Sleep(CHECK_INTERVAL);
    }
}

// 单次关闭模式
void SingleCloseMode(int selectedIndex, int useForceTerminate) {
    // ... 代码不变 ...
    WindowInfo target = g_windows[selectedIndex];
    
    system("cls");
    printf("╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                            单次关闭模式                                      ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n\n");
    
    printf("目标信息:\n");
    printf("  窗口标题: %s\n", target.title);
    
    printf("正在关闭...\n\n");
    
    if (useForceTerminate) {
        // 强制终止进程
        TerminateProcessById(target.processId);
    } else {
        // 礼貌关闭窗口 (直接关闭，无延迟)
        HWND hwnd = target.hwnd;
        if (IsWindow(hwnd)) {
            if (PostMessage(hwnd, WM_CLOSE, 0, 0)) {
                printf("[成功] 已发送关闭消息\n");
            } else {
                printf("[失败] 无法关闭窗口\n");
                printf("\n是否尝试强制终止进程? (y/n): ");
                char choice;
                scanf(" %c", &choice);
                if (choice == 'y' || choice == 'Y') {
                    TerminateProcessById(target.processId);
                }
            }
        } else {
            printf("[提示] 窗口已不存在\n");
        }
    }
    
    printf("\n按任意键返回主菜单...");
    getchar();
    getchar();
}

int main() {
    // 设置控制台代码页为UTF-8以支持中文
    system("chcp 65001 > nul");
    
    while (1) {
        // 刷新窗口列表
        RefreshWindowList();
        
        if (g_windowCount == 0) {
            printf("未找到任何可见窗口！\n");
            printf("按任意键重试...");
            getchar();
            continue;
        }
        
        // 显示窗口列表
        DisplayWindowList();
        
        // 用户选择
        printf("请选择操作:\n");
        printf("  [1-%-3d] 选择要操作的窗口序号\n", g_windowCount);
        printf("  [R]     刷新列表\n");
        printf("  [Q]     退出程序\n\n");
        printf("请输入: ");
        
        char input[10];
        if (fgets(input, sizeof(input), stdin) == NULL) {
            continue;
        }
        
        // 去除换行符
        input[strcspn(input, "\n")] = 0;
        
        // 处理命令
        if (strcmp(input, "Q") == 0 || strcmp(input, "q") == 0) {
            printf("\n程序已退出。\n");
            break;
        } else if (strcmp(input, "R") == 0 || strcmp(input, "r") == 0) {
            continue;
        }
        
        // 转换为数字
        int selection = atoi(input);
        if (selection < 1 || selection > g_windowCount) {
            printf("\n错误：无效的序号！\n");
            printf("按任意键继续...");
            getchar();
            continue;
        }
        
        // 选择操作模式
        system("cls");
        printf("╔══════════════════════════════════════════════════════════════════════════════╗\n");
        printf("║                              选择操作模式                                    ║\n");
        printf("╚══════════════════════════════════════════════════════════════════════════════╝\n\n");
        
        WindowInfo* selected = &g_windows[selection - 1];
        printf("已选择: %s (进程: %s)\n\n", selected->title, selected->processName);
        
        printf("请选择操作模式:\n");
        printf("  [1] 单次关闭 (礼貌关闭)\n");
        printf("  [2] 单次关闭 (强制终止进程)\n");
        printf("  [3] 监控模式 (礼貌关闭，检测到后经过延时自动关闭)\n");
        printf("  [4] 监控模式 (强制终止，检测到后经过延时自动关闭)\n");
        printf("  [B] 返回\n\n");
        printf("请输入: ");
        
        char mode[10];
        if (fgets(mode, sizeof(mode), stdin) == NULL) {
            continue;
        }
        
        mode[strcspn(mode, "\n")] = 0;
        
        if (strcmp(mode, "1") == 0 || strcmp(mode, "2") == 0) {
            SingleCloseMode(selection - 1, (strcmp(mode, "2") == 0));
        } else if (strcmp(mode, "3") == 0 || strcmp(mode, "4") == 0) {
            printf("\n请输入关闭延时 (秒, 输入 0 代表立即关闭): ");
            char delayIn[10];
            int delaySec = 5; // 默认5秒
            if (fgets(delayIn, sizeof(delayIn), stdin) != NULL) {
                delayIn[strcspn(delayIn, "\n")] = 0;
                if (strlen(delayIn) > 0) {
                    delaySec = atoi(delayIn);
                    if (delaySec < 0) delaySec = 0;
                }
            }
            MonitorMode(selection - 1, (strcmp(mode, "4") == 0), delaySec);
        } else if (strcmp(mode, "B") == 0 || strcmp(mode, "b") == 0) {
            continue;
        } else {
            printf("\n无效的选择！\n");
            printf("按任意键继续...");
            getchar();
        }
    }
    
    return 0;
}
