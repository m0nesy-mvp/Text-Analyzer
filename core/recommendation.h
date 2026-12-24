#ifndef RECOMMENDATION_H
#define RECOMMENDATION_H

// 推荐：先用最小堆选出 L 篇候选，再用 MMR 从中选 K 篇
#include "similarity.h"
#include "min_heap.h"
#include "persistence.h"

// Top K 检索（小文档库用）
vector<DocScore> topK(const Document& query,const vector<Document>& docs,const HashTable& df,int N,int K,int& skipped);

// 文章和提前算好的向量，推荐时不用重复计算
struct RecoIndex{
    vector<Document> docs;
    vector<string> titles;
    vector<string> labels;
    vector<vector<WordWeight>> tfidf;
    vector<vector<WordWeight>> tf;         // 对照实验用
};

enum class Weighting{TF,TFIDF};

void buildRecoIndex(RecoIndex& idx,const HashTable& df);

// 选出与 q 最相关的 L 篇
vector<DocScore> retrieveTop(const RecoIndex& idx,int q,int L,Weighting w=Weighting::TFIDF);

// 一条推荐结果
struct RecItem{
    int id=-1;            // 文章下标
    string name;
    double relevance=0;   // 与当前文章的相似度
    double maxRed=0;      // 与已选文章的最大相似度
    double mmr=0;         // λ·relevance − (1−λ)·maxRed
    double penalty=0;     // (1−λ)·maxRed
};

struct MMRStats{
    long long simCalls=0; // 相似度计算次数
    int rounds=0;
};

// MMR：每轮选一篇和当前文章相关、又和已选文章不重复的
// maxRed 缓存最大相似度，每轮只需和新选中的一篇比
vector<RecItem> mmrRerank(const RecoIndex& idx,const vector<DocScore>& cands,int K,double lambda,MMRStats* st=nullptr);

// 普通 Top-K，用来对照
vector<RecItem> recommendTopK(const RecoIndex& idx,int q,int K,Weighting w=Weighting::TFIDF);

// MMR 推荐
vector<RecItem> recommendMMR(const RecoIndex& idx,int q,int K,int L,double lambda,MMRStats* st=nullptr);

// 给普通 Top-K 列表补算冗余度，只用于显示
void fillRedundancy(const RecoIndex& idx,vector<RecItem>& items,double lambda);

// 评价指标
// 平均相关性
double averageRelevance(const vector<RecItem>& items);
// 多样性 ILD：列表里两两之间 (1 − 相似度) 的平均值
double intraListDiversity(const RecoIndex& idx,const vector<RecItem>& items);
// 推荐理由：两篇文章共有的高权重词
vector<string> sharedKeywords(const vector<WordWeight>& a,const vector<WordWeight>& b,int n);

void buildIndexFromStore(const ArticleStore& store,RecoIndex& idx);

#endif
