#ifndef SIMILARITY_H
#define SIMILARITY_H

// 模块：相似度（Similarity）——双指针余弦相似度、DF、IDF、TF-IDF
#include "retrieval.h"
#include "hash_table.h"

// 带权重的单词。原始词频相似度时 weight=次数；TF-IDF 相似度时 weight=TF×IDF。
struct WordWeight{
    string str;
    double weight=0;
};

// 双指针余弦相似度：A、B 必须按单词字母序排好。O(n+m)；空向量/零向量返回 0
double cosineWeight(const vector<WordWeight>& A,const vector<WordWeight>& B);
// 原始词频向量（weight=次数）
vector<WordWeight> countsToWeights(const vector<StringCount>& v);
// 原始词频余弦（第 8 步接口）
double cosineMerge(const vector<StringCount>& A,const vector<StringCount>& B);
// DF 表：每篇文档的每个不同单词插入一次
void buildDF(const vector<Document>& docs,HashTable& df);
// 平滑 IDF = ln((N+1)/(DF+1)) + 1
double idf(int N,int dfValue);
// TF-IDF 向量（字母序），TF = 次数/总词数
vector<WordWeight> toTfIdf(const Document& doc,const HashTable& df,int N);
// TF 向量（不乘 IDF，IDF 消融实验的 Baseline）
vector<WordWeight> toTf(const Document& doc);
// 原始词频 vs TF-IDF 对照表（12 篇小文档库）
void printSimilarityTable(const vector<Document>& docs,const HashTable& df);

#endif
