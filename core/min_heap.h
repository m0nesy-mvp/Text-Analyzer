#ifndef MIN_HEAP_H
#define MIN_HEAP_H

// 最小堆：堆顶是当前最差的一篇，用来筛出最好的 K 篇
#include <string>
#include <vector>
using namespace std;

struct DocScore{
    string name;
    double score=0;
    int id=-1;
};

// 分数低的差；分数相同时名字大的差
bool worse(const DocScore& a,const DocScore& b);
// 用 vector 存完全二叉树：i 的孩子是 2i+1、2i+2，父亲是 (i-1)/2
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
    const DocScore& Top()const
    {
        return heap[0];
    }
    void Push(const DocScore& x);
    void Pop();
    private:
    void siftUp(int i);
    void siftDown(int i);
    vector<DocScore> heap;
};

#endif
