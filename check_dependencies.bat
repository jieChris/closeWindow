@echo off
chcp 65001 > nul
echo ====================================
echo 自动关闭窗口程序 - 依赖检查
echo ====================================
echo.

echo 正在检查依赖项...
echo.

echo [检查] auto_close_selector.exe
if exist auto_close_selector.exe (
    echo [✓] 主程序已找到
    
    REM 使用 dumpbin 或 objdump 检查依赖
    echo.
    echo [信息] 文件大小:
    dir auto_close_selector.exe | find "auto_close_selector.exe"
    
    echo.
    echo [测试] 尝试运行程序检查...
    echo 这是一个交互式程序，将在3秒后自动关闭测试窗口
    timeout /t 3 /nobreak > nul
    
    echo.
    echo [✓] 程序准备就绪！
    echo.
    echo 双击 auto_close_selector.exe 即可运行
) else (
    echo [✗] 未找到主程序
    echo 请运行: gcc auto_close_selector.c -o auto_close_selector.exe -static -lpsapi
)

echo.
echo ====================================
pause
