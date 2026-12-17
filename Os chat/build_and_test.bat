@echo off
setlocal
set "PATH=C:\msys64\ucrt64\bin;C:\msys64\usr\bin;%PATH%"

echo ========================================================
echo   Building OS Chat System (Qt 6 + C++17 + MSYS2)
echo ========================================================
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1

cmake --build build
if errorlevel 1 exit /b 1

copy /Y "build\OSChatGUI.exe" "dist\OSChatGUI.exe" >nul
copy /Y "build\OSChatTests.exe" "dist\OSChatTests.exe" >nul

echo.
echo ========================================================
echo   Running Member 5 Integration ^& Contract Tests
echo ========================================================
ctest --test-dir build --output-on-failure -V
if errorlevel 1 exit /b 1

echo.
echo Build and tests succeeded! Launching OSChatGUI...
start "" "%~dp0dist\OSChatGUI.exe"
endlocal
