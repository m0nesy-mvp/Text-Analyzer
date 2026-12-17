#ifndef EXPERIMENTS_H
#define EXPERIMENTS_H

// 模块：推荐算法实验（Experiments）
//   实验 1：IDF 权重消融   TF+余弦 Top-K  vs  TF-IDF+余弦 Top-K
//   实验 2：MMR 多样性对比 TF-IDF Top-K   vs  TF-IDF Top-L + MMR(λ=0.7)
//   实验 3：λ 敏感性       λ = 0, 0.2, 0.4, 0.6, 0.7, 0.8, 1.0
// 每篇文章轮流作为"当前阅读文章"（多查询）；没有随机操作，结果完全确定。
// 输出：results/reco_per_query.csv、results/reco_summary.csv、results/reco_summary.json
//       web/data/recommend_data.js（前端推荐页读取的真实计算结果）
#include "recommendation.h"
#include "persistence.h"

struct ExperimentConfig{
    int K=10;
    int L=50;
    double lambda=0.7;
    int repeat=21;          // 每个查询、每种方法计时重复次数，取中位数
    string outDir="results";
    string webDataPath="web/data/recommend_data.js";
};

// 从文章库建推荐索引（文章名、标题、标签、向量）
void buildIndexFromStore(const ArticleStore& store,RecoIndex& idx);

// 跑三个实验并写出结果文件；返回 0 表示成功
int runRecommendationExperiments(const RecoIndex& idx,const ExperimentConfig& cfg);

// 导出前端数据（每篇文章作为查询：Baseline Top-K、各 λ 的 MMR 结果、指标、耗时）
bool exportWebData(const RecoIndex& idx,const ExperimentConfig& cfg,const string& sourceNote);

#endif
