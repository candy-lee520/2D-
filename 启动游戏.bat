@echo off
setlocal
cd /d "%~dp0"

rem ============================================================
rem  《终焉之境》启动脚本 (EndingLands)
rem  用法: 双击本文件即可开始游戏
rem  说明: 用批处理启动可以绕开资源管理器对 exe 的拦截提示;
rem        并且会先切到 exe 所在目录, 让 archive.dat 与 cutscene 被正确读到
rem ============================================================

set EXE=
if exist "build\endlands.exe" set EXE=build\endlands.exe
if not defined EXE if exist "run\endlands.exe"        set EXE=run\endlands.exe
if not defined EXE if exist "Release\endlands.exe"    set EXE=Release\endlands.exe
if not defined EXE if exist "Debug\endlands.exe"      set EXE=Debug\endlands.exe
if not defined EXE if exist "endlands.exe"            set EXE=endlands.exe

if not defined EXE goto needbuild

if "%~1"=="" echo 正在启动《终焉之境》...
goto runit

:needbuild
echo.
echo   没有找到 endlands.exe , 请先编译一次:
echo     双击 编译.bat                  (用 g++ , 小熊猫 Dev-C++ 自带)
echo     或双击 EndingLands.sln 用 VS2010 按 F7
echo.
pause
exit /b 1

:runit
rem 切到 exe 所在目录再启动: 资源文件是按"当前目录"去找的
for %%F in ("%EXE%") do (
    pushd "%%~dpF"
    start "" "%%~nxF" %*
    popd
)
exit /b 0