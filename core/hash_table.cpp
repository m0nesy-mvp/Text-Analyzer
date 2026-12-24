#include "hash_table.h"

HashTable::HashTable(int cap)
{
    if(cap<1)
    {
        cap=1;
    }
    table.assign(cap,nullptr);
    count=0;
}

HashTable::~HashTable()
{
    // 逐个桶释放链表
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

// djb2 哈希：h = h*33 + c，最后对桶数取模得到桶号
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
            p->data.num++;
            return;
        }
        p=p->next;
    }
    HashNode* s=new HashNode;  // 没找到：新结点插到链表头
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

// 次数减 1，减到 0 就删除结点
// prev 记住前一个结点，才能把当前结点从链表里摘下来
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
