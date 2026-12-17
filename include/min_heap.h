#ifndef MIN_HEAP_H
#define MIN_HEAP_H

// 数据结构：最小堆（Data Structures），用于 Top-K / Top-L 筛选
#include <string>
#include <vector>
using namespace std;

struct DocScore{
    string name;
    double score=0;
    int id=-1;        // 文档在数组中的下标（推荐模块用；原 topK 不用，保持 -1）
};

// a 是否比 b "差"：分数更低算差；分数相同时，名字字典序更大的算差（统一的同分规则）
bool worse(const DocScore& a,const DocScore& b);
// 最小堆：用 vector 存一棵完全二叉树，下标 i 的孩子是 2i+1、2i+2，父亲是 (i-1)/2。
// 堆序：每个父节点都不比孩子"好"，所以堆顶 heap[0] 是当前最差的那篇。
class MinHeap
{
    public:
    bool empty()const
    {
        return heap.empty();
    }
    int size()const
    {
        return (int)heap.size();
    }
    const DocScore& Top()const   // 调用前保证非空
    {
        return heap[0];
    }
    void Push(const DocScore& x);   // O(log K)
    void Pop();                     // O(log K)，调用前保证非空
    private:
    void siftUp(int i);
    void siftDown(int i);
    vector<DocScore> heap;
};

#endif
