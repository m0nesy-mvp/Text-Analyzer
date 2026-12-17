#include "min_heap.h"
#include <utility>

// a 是否比 b "差"：相似度更低算差；相似度相同时，名字字典序更大的算差。
// 这样相似度相同的文档也有确定的先后顺序（名字小的排前面），结果可复现。
bool worse(const DocScore& a,const DocScore& b)
{
    if(a.score!=b.score)
    {
        return a.score<b.score;
    }
    return a.name>b.name;
}

// 插入：先放到末尾，再向上调整
void MinHeap::Push(const DocScore& x)
{
    heap.push_back(x);
    siftUp((int)heap.size()-1);
}

// 删除堆顶：用最后一个元素覆盖堆顶，删掉末尾，再从堆顶向下调整
void MinHeap::Pop()
{
    heap[0]=heap.back();
    heap.pop_back();
    if(!heap.empty())
    {
        siftDown(0);
    }
}

// 向上调整：只要比父亲更差，就和父亲交换，直到到根或不再比父亲差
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

// 向下调整：在自己和两个孩子里找最差的，如果最差的是孩子就交换并继续往下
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
