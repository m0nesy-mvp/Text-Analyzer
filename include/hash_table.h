#ifndef HASH_TABLE_H
#define HASH_TABLE_H

// 数据结构：链地址法哈希表（Data Structures）
#include "text_processing.h"

// ===================================================================
//  模块 1：哈希表（链地址法）
// ===================================================================
// 结构：table 是"桶"数组，每个桶是一条单链表的头指针。
// 插入/查找：先用哈希函数算出桶号，再在这个桶的链表里逐个比较字符串。
// 冲突：不同单词算出同一个桶号时，都挂在同一条链表上（链地址法）。
// 装填因子 α = 不同单词数 / 桶数，也就是平均链长；期望查找时间 O(1+α)。
class HashTable
{
    private:
    struct HashNode{
        StringCount data;
        HashNode *next=nullptr;
    };
    public:
    explicit HashTable(int cap=10007);   // 桶数默认取质数 10007，取质数取模后分布更均匀
    ~HashTable();
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    void InsertHash(const string& x);       // 有就 num++，没有就新建节点，num=1
    int SearchHash(const string& k)const;   // 返回频次，没有返回 0（和 SearchBST/SearchAVL 一致）
    bool DecreaseHash(const string& x);     // 频次 -1，减到 0 就从链表删掉节点；不存在返回 false（文章库删除/修改文章时更新 DF 用）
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
    int nonEmptyBuckets()const;   // 至少挂了一个节点的桶数
    int maxChainLength()const;    // 最长的一条链有几个节点
    int collisions()const         // 冲突数 = 不同单词数 - 非空桶数（每个桶第一个词不算冲突）
    {
        return count-nonEmptyBuckets();
    }
    private:
    unsigned long hashCode(const string& s)const;
    vector<HashNode*> table;
    int count;   // 不同单词数
};


#endif
