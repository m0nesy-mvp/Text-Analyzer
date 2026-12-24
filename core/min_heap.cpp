#include "min_heap.h"
#include <utility>

// a 是否比 b 差：分数低的差；分数相同时名字大的差
bool worse(const DocScore& a,const DocScore& b)
{
    if(a.score!=b.score)
    {
        return a.score<b.score;
    }
    return a.name>b.name;
}

// 放到末尾，再向上调整
void MinHeap::Push(const DocScore& x)
{
    heap.push_back(x);
    siftUp((int)heap.size()-1);
}

// 用最后一个元素覆盖堆顶，再向下调整
void MinHeap::Pop()
{
    heap[0]=heap.back();
    heap.pop_back();
    if(!heap.empty())
    {
        siftDown(0);
    }
}

// 比父亲更差就往上换
void MinHeap::siftUp(int i)
{
    while(i>0)
    {
        int parent=(i-1)/2;
        if(worse(heap[i],heap[parent]))
        {
            swap(heap[i],heap[parent]);
            i=parent;
        }
        else
        {
            break;
        }
    }
}

// 和更差的孩子交换，一直往下
void MinHeap::siftDown(int i)
{
    int n=(int)heap.size();
    while(true)
    {
        int l=2*i+1;
        int r=2*i+2;
        int smallest=i;
        if(l<n&&worse(heap[l],heap[smallest]))
        {
            smallest=l;
        }
        if(r<n&&worse(heap[r],heap[smallest]))
        {
            smallest=r;
        }
        if(smallest==i)
        {
            break;
        }
        swap(heap[i],heap[smallest]);
        i=smallest;
    }
}
