#!/usr/bin/env python3
"""
One-click setup script for Just a Chess Game on Windows.
Downloads SFML and sets up the build environment automatically.
"""

import os
import sys
import urllib.request
import zipfile
import shutil

SFML_URL = "https://www.sfml-dev.org/files/SFML-2.6.1-windows-vc17-64-bit.zip"
SFML_ZIP = "SFML-2.6.1-windows-vc17-64-bit.zip"
SFML_DIR = "SFML-2.6.1"

def download_file(url, path, chunk_size=8192):
    print(f"Downloading {url} ...")
    req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
    with urllib.request.urlopen(req, timeout=120) as response:
        total = int(response.headers.get("Content-Length", 0))
        downloaded = 0
        with open(path, "wb") as f:
            while True:
                chunk = response.read(chunk_size)
                if not chunk:
                    break
                f.write(chunk)
                downloaded += len(chunk)
                if total > 0:
                    pct = downloaded * 100 // total
                    print(f"\r  Progress: {pct}% ({downloaded//1024}KB / {total//1024}KB)", end="")
    print("\nDownload complete.")

def setup():
    project_dir = os.path.dirname(os.path.abspath(__file__))
    os.chdir(project_dir)

    # 1. Download SFML if not present
    if not os.path.exists(SFML_DIR):
        if not os.path.exists(SFML_ZIP):
            try:
                download_file(SFML_URL, SFML_ZIP)
            except Exception as e:
                print(f"Download failed: {e}")
                print("Please manually download SFML from:")
                print(f"  {SFML_URL}")
                print("Extract it into this folder and rename it to 'SFML-2.6.1'")
                sys.exit(1)

        print("Extracting SFML...")
        with zipfile.ZipFile(SFML_ZIP, "r") as z:
            z.extractall(".")
        os.remove(SFML_ZIP)
        print("SFML ready.")
    else:
        print("SFML already present.")

    # 2. Find Visual Studio cl.exe
    vs_paths = [
        r"C:\Program Files\Microsoft Visual Studio\2022\Community",
        r"C:\Program Files\Microsoft Visual Studio\2022\Professional",
        r"C:\Program Files\Microsoft Visual Studio\2022\Enterprise",
    ]
    vs_root = None
    for p in vs_paths:
        if os.path.exists(p):
            vs_root = p
            break

    if not vs_root:
        print("ERROR: Visual Studio 2022 not found.")
        print("Please install Visual Studio 2022 with C++ Desktop Development workload.")
        sys.exit(1)

    print(f"Found VS: {vs_root}")

    # 3. Write build.bat
    build_bat = r"""@echo off
setlocal

REM Auto-generated build script
set "VSDIR={vs_root}"
set "SFMLDIR=SFML-2.6.1"

REM Setup MSVC environment
if exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" (
    call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat"
) else (
    echo ERROR: Could not find vcvars64.bat
    echo Make sure Visual Studio 2022 with C++ workload is installed.
    exit /b 1
)

set "SOURCES=src\main.cpp src\Board.cpp src\MoveValidator.cpp src\UCIEngine.cpp src\BoardRenderer.cpp src\Game.cpp src\NeuralNet.cpp src\MCTSEngine.cpp src\TorchEvaluator.cpp"
set "OUT=chess.exe"
set "INC=/I%SFMLDIR%\include /Isrc"
set "LIB=/LIBPATH:%SFMLDIR%\lib sfml-graphics.lib sfml-window.lib sfml-system.lib"
set "FLAGS=/std:c++17 /EHsc /O2 /MD"

echo Compiling...
cl %FLAGS% %INC% %SOURCES% /Fe:%OUT% /link %LIB%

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
""".format(vs_root=vs_root)

    with open("build.bat", "w") as f:
        f.write(build_bat)
    print("Created build.bat")

    # 4. Write run.bat (just runs without rebuilding)
    run_bat = r"""@echo off
xcopy /Y /Q "SFML-2.6.1\bin\*.dll" . >nul 2>&1
chess.exe
"""
    with open("run.bat", "w") as f:
        f.write(run_bat)
    print("Created run.bat")

    print("\n========================================")
    print("Setup complete!")
    print("========================================")
    print("To build and run:  double-click build.bat")
    print("To run only:       double-click run.bat")
    print("\nNOTE: If Stockfish is not installed, the AI")
    print("will fall back to random legal moves.")
    print("Download Stockfish from: https://stockfishchess.org/download/")
    print("========================================")

if __name__ == "__main__":
    setup()
