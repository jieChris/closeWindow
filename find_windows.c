#include <stdio.h>
#include <windows.h>

/*
 * 窗口查找工具 - 列出所有可见窗口的标题
 * 用于帮助确定要监控的窗口标题
 * 编译: gcc find_windows.c -o find_windows.exe
 */

// 回调函数：遍历所有窗口
BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
    char windowTitle[256];
    char className[256];
    
    // 只处理可见窗口
    if (!IsWindowVisible(hwnd)) {
        return TRUE;
    }
    
    // 获取窗口标题
    int titleLength = GetWindowTextA(hwnd, windowTitle, sizeof(windowTitle));
    
    // 获取窗口类名
    GetClassNameA(hwnd, className, sizeof(className));
    
    // 只显示有标题的窗口
    if (titleLength > 0) {
        printf("标题: %s\n", windowTitle);
        printf("类名: %s\n", className);
        printf("句柄: 0x%p\n", hwnd);
        printf("----------------------------------------\n");
    }
    
    return TRUE; // 继续枚举
}

int main() {
    printf("========================================\n");
    printf("  Windows 窗口查找工具\n");
    printf("========================================\n");
    printf("正在枚举所有可见窗口...\n\n");
    
    // 枚举所有顶层窗口
    EnumWindows(EnumWindowsProc, 0);
    
    printf("\n========================================\n");
    printf("枚举完成！\n");
    printf("提示：将上面的\"标题\"复制到 close_window.c 中使用\n");
    printf("========================================\n");
    
    return 0;
}
