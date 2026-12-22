@echo off
setlocal
cd /d "%~dp0"

rem ============================================================
rem  《终焉之境》编译脚本 (g++ / 小熊猫 Dev-C++ 自带编译器)
rem  用法: 双击运行, 或在命令行里执行 编译.bat
rem  产物: build\endlands.exe (同时把 archive.dat 与 cutscene 拷过去)
rem  也可以改用 Visual Studio 2010 打开 EndingLands.sln 按 F7 , 输出目录同样是 build
rem ============================================================

if exist "D:\Dev-Cpp\MinGW64\bin\g++.exe" set PATH=D:\Dev-Cpp\MinGW64\bin;%PATH%
where g++ >nul 2>nul
if errorlevel 1 goto nogpp

if not exist build mkdir build

echo [1/2] 正在编译 22 个源文件...
g++ -std=c++11 -O2 -mwindows -o build\endlands.exe src\*.cpp -lgdi32 -luser32 -lshell32 -lwinmm
if errorlevel 1 goto failed

echo [2/2] 编译成功, 正在复制运行所需资源...
if exist archive.dat copy /y archive.dat build\ >nul
if exist cutscene xcopy /y /i /e "cutscene" "build\cutscene" >nul

echo.
echo 双击 启动游戏.bat 即可开始游戏。
echo.
echo 命令行附加参数(写报告/验收用):
echo    --selftest   档案系统 7 项自检, 输出 selftest.txt
echo    --mech       物理与战斗 41 项自检, 输出 mech.txt
echo    --bot        自动试玩全流程, 输出 bot.txt
echo    --perf       帧率与分段耗时, 输出 perf.txt
echo    --shot       批量截图, 输出 shot_*.bmp
echo.
pause
exit /b 0

:nogpp
echo.
echo   没有找到 g++ 。
echo   请安装小熊猫 Dev-C++ (自带编译器), 或改用
echo   Visual Studio 2010 打开 EndingLands.sln 按 F7 。
echo.
pause
exit /b 1

:failed
echo.
echo   编译失败, 上面就是报错信息。
echo.
pause
exit /b 1