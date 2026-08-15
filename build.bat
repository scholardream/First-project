@echo off
setlocal

REM Auto-generated build script
set "VSDIR=C:\Program Files\Microsoft Visual Studio\2022\Community"
set "VCTOOLS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\14.44.35207"
set "WINSDK=C:\Program Files (x86)\Windows Kits\10"
set "WINSDKVER=10.0.26100.0"
set "SFMLDIR=SFML-2.6.1"

REM Setup paths manually (vcvars64.bat equivalent)
set "PATH=%VCTOOLS%\bin\HostX64\x64;%PATH%"
set "INCLUDE=%VCTOOLS%\include;%WINSDK%\Include\%WINSDKVER%\ucrt;%WINSDK%\Include\%WINSDKVER%\um;%WINSDK%\Include\%WINSDKVER%\shared;%WINSDK%\Include\%WINSDKVER%\winrt;%WINSDK%\Include\%WINSDKVER%\cppwinrt"
set "LIB=%VCTOOLS%\lib\x64;%WINSDK%\Lib\%WINSDKVER%\ucrt\x64;%WINSDK%\Lib\%WINSDKVER%\um\x64"

set "SOURCES=src\main.cpp src\Board.cpp src\MoveValidator.cpp src\UCIEngine.cpp src\BoardRenderer.cpp src\Game.cpp src\NeuralNet.cpp src\MCTSEngine.cpp src\TorchEvaluator.cpp"
set "OUT=chess.exe"
set "INC=/I"%SFMLDIR%\include" /Isrc"
set "LINKOPTS=/LIBPATH:"%SFMLDIR%\lib" sfml-graphics.lib sfml-window.lib sfml-system.lib"
set "FLAGS=/std:c++17 /EHsc /O2 /MD"

echo Compiling...
cl %FLAGS% %INC% %SOURCES% /Fe:%OUT% /link %LINKOPTS%

if %ERRORLEVEL% == 0 (
    echo.
    echo Build successful! Running game...
    xcopy /Y /Q "%SFMLDIR%\bin\*.dll" . >nul 2>&1
    %OUT%
) else (
    echo.
    echo Build failed.
)
endlocal
