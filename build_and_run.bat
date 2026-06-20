@echo off
echo ===================================
echo    NFA to DFA Converter Build
echo ===================================
echo.

echo Checking for GCC compiler...
gcc --version >nul 2>&1
if %errorlevel% neq  (
    echo ERROR: GCC compiler not found!
    echo Please install MinGW-w64 or add it to PATH
    pause
    exit /b 1
)
echo ✓ GCC compiler found

echo Checking for Graphviz...
dot -version >nul 2>&1
if %errorlevel% neq  (
    echo ERROR: Graphviz not found!
    echo Please install Graphviz from https://graphviz.org/download/
    pause
    exit /b 1
)
echo ✓ Graphviz found

echo.
echo Compiling the program...
gcc -o nfa_dfa_converter.exe main.c

if %errorlevel% equ  (
    echo ✓ Compilation successful!
    echo.
    echo Running the program...
    echo ===================================
    nfa_dfa_converter.exe
) else (
    echo ✗ Compilation failed!
)

echo.
pause