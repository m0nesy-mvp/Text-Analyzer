@echo off
rem Build analyzer.exe from core\*.cpp
cd /d %~dp0
g++ -std=c++17 -O2 -Wall -Wextra core\main.cpp core\text_processing.cpp core\bst.cpp core\avl.cpp core\hash_table.cpp core\merge_sort.cpp core\min_heap.cpp core\retrieval.cpp core\similarity.cpp core\recommendation.cpp core\persistence.cpp -o analyzer.exe
if %errorlevel%==0 (echo Build OK: analyzer.exe) else (echo Build FAILED)
pause
