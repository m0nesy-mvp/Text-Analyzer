#ifndef SIMILARITY_H
#define SIMILARITY_H

// 相似度：TF-IDF 权重 + 双指针余弦
#include "retrieval.h"
#include "hash_table.h"

// 带权重的单词
struct WordWeight{
    string str;
    double weight=0;
};

// 两个向量必须按字母序排好
double cosineWeight(const vector<WordWeight>& A,const vector<WordWeight>& B);
// 直接用次数作权重
vector<WordWeight> countsToWeights(const vector<StringCount>& v);
// 原始词频的余弦相似度
double cosineMerge(const vector<StringCount>& A,const vector<StringCount>& B);
// DF 表：每个单词出现在几篇文档里
void buildDF(const vector<Document>& docs,HashTable& df);
double idf(int N,int dfValue);
// TF-IDF 向量
vector<WordWeight> toTfIdf(const Document& doc,const HashTable& df,int N);
// 只用 TF 的向量，对照实验用
vector<WordWeight> toTf(const Document& doc);
// 打印两种相似度的对照表
void printSimilarityTable(const vector<Document>& docs,const HashTable& df);

#endif
