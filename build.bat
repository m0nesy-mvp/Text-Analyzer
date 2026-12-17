@echo off
rem 编译脚本（Windows，WinLibs/MinGW g++）。在仓库根目录双击或在终端运行 build.bat
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src\main.cpp src\text_processing.cpp src\bst.cpp src\avl.cpp src\hash_table.cpp src\merge_sort.cpp src\min_heap.cpp src\retrieval.cpp src\similarity.cpp src\recommendation.cpp src\persistence.cpp src\benchmark.cpp src\experiments.cpp src\tests.cpp -o analyzer.exe
if %errorlevel%==0 (echo 编译成功：analyzer.exe) else (echo 编译失败)
