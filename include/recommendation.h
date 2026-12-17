#ifndef RECOMMENDATION_H
#define RECOMMENDATION_H

// 模块：推荐（Recommendation）——Top-K 检索、Top-L 候选筛选、MMR 多样性重排序
// 推荐流程（CBF，基于内容的推荐）：
//   1. 输入当前阅读文章 q 和文章库
//   2. TF-IDF 向量（buildRecoIndex 预先算好，缓存在 RecoIndex 里）
//   3. 双指针余弦相似度 cosineWeight 算 q 与每篇文章的相关性
//   4. 最小堆筛出相关性最高的 Top-L 篇候选（retrieveTop）
//   5. MMR 贪心重排序（mmrRerank）
//   6. 输出 Top-K（保留 MMR 的选择顺序，不再排序）
#include "similarity.h"
#include "min_heap.h"

// 原有的 Top K 检索（12 篇小文档库、交互模式使用，逻辑未改）
vector<DocScore> topK(const Document& query,const vector<Document>& docs,const HashTable& df,int N,int K,int& skipped);

// 推荐用的"索引"：文章 + 预先算好的向量。
// 向量只在建索引时算一次，之后每次推荐、每轮 MMR 都直接用，不重复计算 TF-IDF。
struct RecoIndex{
    vector<Document> docs;                 // docs[i].name 用作同分时的排序依据（唯一）
    vector<string> titles;                 // 标题（显示用，可为空）
    vector<string> labels;                 // 类别标签（实验用，可为空）
    vector<vector<WordWeight>> tfidf;      // TF-IDF 向量（字母序）
    vector<vector<WordWeight>> tf;         // TF 向量（IDF 消融实验的 Baseline）
};

enum class Weighting{TF,TFIDF};

// 根据 idx.docs 和 DF 表算出所有向量；titles/labels 不够长时补空串
void buildRecoIndex(RecoIndex& idx,const HashTable& df);

// 第 3~4 步：q 与其余每篇文章算余弦相似度，用容量为 L 的最小堆留下最相关的 L 篇。
// 排除：q 自己、空文章（零向量）。返回按相关性降序（同分按名字升序）。
// L<=0、q 越界或 q 为空文章时返回空。
vector<DocScore> retrieveTop(const RecoIndex& idx,int q,int L,Weighting w=Weighting::TFIDF);

// 一条推荐结果
struct RecItem{
    int id=-1;            // 文章下标
    string name;
    double relevance=0;   // 与当前文章的余弦相似度（Relevance）
    double maxRed=0;      // 被选中那一轮，与已选集合的最大余弦相似度（Maximum Redundancy），第 1 篇为 0
    double mmr=0;         // 被选中那一轮的 MMR 得分 = λ·Relevance − (1−λ)·maxRed
    double penalty=0;     // 冗余惩罚 = (1−λ)·maxRed
};

struct MMRStats{
    long long simCalls=0; // MMR 阶段做了多少次余弦相似度计算（候选之间）
    int rounds=0;         // 选了几轮
};

// 第 5 步：MMR 贪心重排序。
//   cands：retrieveTop 的结果（相关性已算好，直接缓存使用，不重新计算）
//   第 1 轮：选相关性最高的（同分按名字）；之后每轮对剩余候选算 MMR 得分，选最高的（同分按名字）。
//   maxRed[i] 缓存"候选 i 与已选集合的最大相似度"：每选中一篇 s，只需算 sim(i,s) 并取 max，
//   所以每对 (候选, 已选) 只算一次，总共约 K·L 次相似度计算。
//   选满 K 篇或候选用完为止；返回顺序就是贪心选择顺序。
vector<RecItem> mmrRerank(const RecoIndex& idx,const vector<DocScore>& cands,int K,double lambda,MMRStats* st=nullptr);

// 普通 Top-K 推荐（Baseline）：retrieveTop(K)，mmr=relevance，maxRed/penalty 为 0
vector<RecItem> recommendTopK(const RecoIndex& idx,int q,int K,Weighting w=Weighting::TFIDF);

// MMR 推荐：retrieveTop(L) + mmrRerank(K)。L<K 时按 L=K 处理；λ 截断到 [0,1]
vector<RecItem> recommendMMR(const RecoIndex& idx,int q,int K,int L,double lambda,MMRStats* st=nullptr);

// 只用于显示：按推荐列表顺序补算每篇与前面各篇的最大相似度、惩罚和 MMR 得分（Baseline 列表也能看出冗余）
void fillRedundancy(const RecoIndex& idx,vector<RecItem>& items,double lambda);

// ---- 评价指标 ----
// Average Relevance：推荐列表与当前文章的平均余弦相似度（空列表返回 0）
double averageRelevance(const vector<RecItem>& items);
// ILD：列表内所有不同文章对的平均余弦距离 (1−cos)，用 TF-IDF 向量；少于 2 篇时返回 0
double intraListDiversity(const RecoIndex& idx,const vector<RecItem>& items);
// 推荐理由：两篇文章共同出现、权重乘积最大的 n 个词（双指针找公共词）
vector<string> sharedKeywords(const vector<WordWeight>& a,const vector<WordWeight>& b,int n);

#endif
