#ifndef HASH_TABLE_H
#define HASH_TABLE_H

// 哈希表（链地址法）：每个桶是一条单链表，桶号相同的单词挂在同一条链上
#include "text_processing.h"

// 装填因子 = 不同单词数 / 桶数，也就是平均链长
class HashTable
{
    private:
    struct HashNode{
        StringCount data;
        HashNode *next=nullptr;
    };
    public:
    explicit HashTable(int cap=10007);   // 桶数取质数，分布更均匀
    ~HashTable();
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    void InsertHash(const string& x);       // 有就次数 +1，没有就新建
    int SearchHash(const string& k)const;   // 没有返回 0
    bool DecreaseHash(const string& x);     // 次数 -1，减到 0 就删除
    int sizeHash()const
    {
        return count;
    }
    int capacity()const
    {
        return (int)table.size();
    }
    double loadFactor()const
    {
        return (double)count/table.size();
    }
    int nonEmptyBuckets()const;
    int maxChainLength()const;
    int collisions()const         // 每个桶的第一个单词不算冲突
    {
        return count-nonEmptyBuckets();
    }
    private:
    unsigned long hashCode(const string& s)const;
    vector<HashNode*> table;
    int count;   // 不同单词数
};


#endif
