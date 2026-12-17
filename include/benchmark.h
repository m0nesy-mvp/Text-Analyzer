#ifndef BENCHMARK_H
#define BENCHMARK_H

// 实验：BST / AVL / 哈希表 性能对比（Experiments，原有实验，逻辑未改）
#include <string>
#include <vector>
using namespace std;

// 同一批单词插入三种结构，检查统计结果完全一致
bool checkConsistency(const vector<string>& words,int cap);
// 编号 -> 固定长度纯字母单词（测试也用）
string makeWord(int id,int len);
// 运行完整的性能实验（analyzer.exe bench）
void runBenchmark();

#endif
