@echo off
REM Builds the simulator and the dataset generator on Windows (MinGW g++).
g++ -std=c++17 -Wall -Iinclude src/main.cpp src/Menu.cpp src/ProcessTable.cpp src/GanttChart.cpp src/Scheduler.cpp src/FileManager.cpp src/InputHelper.cpp src/Format.cpp src/Tests.cpp -o scheduler.exe
if errorlevel 1 goto end
g++ -std=c++17 -Wall -Iinclude data/generator.cpp -o data/generator.exe
echo Build finished. Run: scheduler.exe
:end
pause
