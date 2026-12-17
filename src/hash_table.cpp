#include "hash_table.h"

HashTable::HashTable(int cap)
{
    if(cap<1)
    {
        cap=1;
    }
    table.assign(cap,nullptr);   // cap 个桶，全部是空链表
    count=0;
}

HashTable::~HashTable()
{
    // 逐个桶释放链表：先记下 next，再 delete 当前节点
    for(size_t i=0;i<table.size();i++)
    {
        HashNode* p=table[i];
        while(p!=nullptr)
        {
            HashNode* nxt=p->next;
            delete p;
            p=nxt;
        }
        table[i]=nullptr;
    }
}

// djb2 哈希函数：h = h*33 + c。unsigned long 溢出会自动回绕（无符号溢出是有定义的），不算错。
// 最后对桶数取模，得到 0 ~ cap-1 的桶号。
unsigned long HashTable::hashCode(const string& s)const
{
    unsigned long h=5381;
    for(size_t i=0;i<s.size();i++)
    {
        h=h*33+(unsigned char)s[i];
    }
    return h%table.size();
}

void HashTable::InsertHash(const string& x)
{
    unsigned long idx=hashCode(x);
    HashNode* p=table[idx];
    while(p!=nullptr)          // 先在这条链里找
    {
        if(p->data.str==x)
        {
            p->data.num++;     // 找到：频次 +1
            return;
        }
        p=p->next;
    }
    HashNode* s=new HashNode;  // 没找到：新节点插到链表头，O(1)
    s->data.str=x;
    s->data.num=1;
    s->next=table[idx];
    table[idx]=s;
    count++;
}

int HashTable::SearchHash(const string& k)const
{
    unsigned long idx=hashCode(k);
    HashNode* p=table[idx];
    while(p!=nullptr)
    {
        if(p->data.str==k)
        {
            return p->data.num;
        }
        p=p->next;
    }
    return 0;
}

int HashTable::nonEmptyBuckets()const
{
    int cnt=0;
    for(size_t i=0;i<table.size();i++)
    {
        if(table[i]!=nullptr)
        {
            cnt++;
        }
    }
    return cnt;
}

int HashTable::maxChainLength()const
{
    int best=0;
    for(size_t i=0;i<table.size();i++)
    {
        int len=0;
        for(HashNode* p=table[i];p!=nullptr;p=p->next)
        {
            len++;
        }
        if(len>best)
        {
            best=len;
        }
    }
    return best;
}

// 频次减 1（DF 增量更新用：删除一篇文章时，它的每个不同单词 DF-1）。
// 在链表里找到节点；num 减到 0 时把节点从单链表里摘下来并 delete，不同单词数 count-1。
// 用 prev 记住前一个节点，删除时让 prev->next 跳过当前节点；删的是链表头时改 table[idx]。
bool HashTable::DecreaseHash(const string& x)
{
    unsigned long idx=hashCode(x);
    HashNode* prev=nullptr;
    HashNode* p=table[idx];
    while(p!=nullptr)
    {
        if(p->data.str==x)
        {
            p->data.num--;
            if(p->data.num==0)
            {
                if(prev==nullptr)
                {
                    table[idx]=p->next;
                }
                else
                {
                    prev->next=p->next;
                }
                delete p;
                count--;
            }
            return true;
        }
        prev=p;
        p=p->next;
    }
    return false;
}
