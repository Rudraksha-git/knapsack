@echo off
echo Compiling Knapsack Demonstrator...
gcc -o knapsack.exe main.c -I.\SDL2\include -L.\SDL2\lib -lmingw32 -lSDL2main -lSDL2 -mwindows
if %ERRORLEVEL% equ 0 (
    echo Compilation successful!
    echo Run knapsack.exe to start the demonstrator.
) else (
    echo Compilation failed.
)
