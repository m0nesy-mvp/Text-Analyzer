#include "recommendation.h"

// ===================================================================
//  原有 Top K 检索（逻辑与拓展模块 3 完全相同，只是搬到这个文件）
// ===================================================================
// Top K 检索：对文档库里除查询自身以外的每篇非空文档，算 TF-IDF 余弦相似度（全量扫描，M 篇就算 M 次），
// 用容量为 K 的最小堆只保留最好的 K 篇：堆没满直接放；堆满了且新文档比堆顶好，就弹出堆顶再放入。
// 最后把堆里元素依次弹出（从差到好），倒过来就是从高到低。
// skipped 返回被跳过的空文档数。
vector<DocScore> topK(const Document& query,const vector<Document>& docs,const HashTable& df,int N,int K,int& skipped)
{
    vector<DocScore> result;
    skipped=0;
    if(K<=0||query.total==0)
    {
        return result;
    }
    vector<WordWeight> q=toTfIdf(query,df,N);
    MinHeap heap;
    for(size_t d=0;d<docs.size();d++)
    {
        if(sameFile(docs[d].name,query.name))   // 不把查询文档自己推荐出来（按文件身份比较）
        {
            continue;
        }
        if(docs[d].total==0)           // 空文档没有任何单词，不作为候选
        {
            skipped++;
            continue;
        }
        DocScore cand;
        cand.name=docs[d].name;
        cand.score=cosineWeight(q,toTfIdf(docs[d],df,N));
        if(heap.size()<K)
        {
            heap.Push(cand);
        }
        else if(worse(heap.Top(),cand))
        {
            heap.Pop();
            heap.Push(cand);
        }
    }
    while(!heap.empty())
    {
        result.push_back(heap.Top());
        heap.Pop();
    }
    // 弹出顺序是从差到好，反转成从好到差
    for(size_t i=0,j=result.size();i+1<j;i++,j--)
    {
        swap(result[i],result[j-1]);
    }
    return result;
}

// ===================================================================
//  推荐：索引、Top-L 候选、MMR
// ===================================================================

void buildRecoIndex(RecoIndex& idx,const HashTable& df)
{
    int N=(int)idx.docs.size();
    idx.titles.resize(N);
    idx.labels.resize(N);
    idx.tfidf.assign(N,vector<WordWeight>());
    idx.tf.assign(N,vector<WordWeight>());
    for(int i=0;i<N;i++)
    {
        if(idx.docs[i].total==0)
        {
            continue;               // 空文章：向量为空（零向量）
        }
        idx.tfidf[i]=toTfIdf(idx.docs[i],df,N);
        idx.tf[i]=toTf(idx.docs[i]);
    }
}

// 和原 topK 一样的"容量为 L 的最小堆"写法，只是向量直接取索引里缓存好的
vector<DocScore> retrieveTop(const RecoIndex& idx,int q,int L,Weighting w)
{
    vector<DocScore> result;
    int N=(int)idx.docs.size();
    if(L<=0||q<0||q>=N||idx.docs[q].total==0)
    {
        return result;
    }
    const vector<vector<WordWeight>>& vec=(w==Weighting::TFIDF)?idx.tfidf:idx.tf;
    MinHeap heap;
    for(int d=0;d<N;d++)
    {
        if(d==q||idx.docs[d].total==0)        // 排除当前文章自身、空文章
        {
            continue;
        }
        DocScore cand;
        cand.name=idx.docs[d].name;
        cand.id=d;
        cand.score=cosineWeight(vec[q],vec[d]);
        if(heap.size()<L)
        {
            heap.Push(cand);
        }
        else if(worse(heap.Top(),cand))
        {
            heap.Pop();
            heap.Push(cand);
        }
    }
    while(!heap.empty())
    {
        result.push_back(heap.Top());
        heap.Pop();
    }
    for(size_t i=0,j=result.size();i+1<j;i++,j--)   // 从差到好 -> 从好到差
    {
        swap(result[i],result[j-1]);
    }
    return result;
}

vector<RecItem> mmrRerank(const RecoIndex& idx,const vector<DocScore>& cands,int K,double lambda,MMRStats* st)
{
    vector<RecItem> out;
    if(lambda<0) lambda=0;
    if(lambda>1) lambda=1;
    // 去掉重复候选（同一篇文章出现两次）和非法下标，保持原顺序
    vector<DocScore> c;
    vector<bool> seen(idx.docs.size(),false);
    for(size_t i=0;i<cands.size();i++)
    {
        int id=cands[i].id;
        if(id<0||id>=(int)idx.docs.size()||seen[id]||idx.tfidf[id].empty())
        {
            continue;
        }
        seen[id]=true;
        c.push_back(cands[i]);
    }
    int n=(int)c.size();
    if(K>n) K=n;                    // 候选不足 K 篇：有几篇选几篇
    if(K<=0) return out;

    vector<bool> used(n,false);
    vector<double> maxRed(n,0.0);   // 缓存：候选 i 与"已选集合"的最大相似度
    for(int round=0;round<K;round++)
    {
        int best=-1;
        double bestScore=0;
        for(int i=0;i<n;i++)
        {
            if(used[i]) continue;
            // 第 1 轮按相关性选（已选集合为空，λ=0 时所有 MMR 得分都是 0，按相关性才有意义）；
            // 之后按 MMR 得分选。同分时名字小的优先——和 worse() 的同分规则一致。
            double s=(round==0)?c[i].score:lambda*c[i].score-(1-lambda)*maxRed[i];
            if(best<0||s>bestScore||(s==bestScore&&c[i].name<c[best].name))
            {
                best=i;
                bestScore=s;
            }
        }
        used[best]=true;
        RecItem it;
        it.id=c[best].id;
        it.name=c[best].name;
        it.relevance=c[best].score;
        it.maxRed=maxRed[best];
        it.penalty=(1-lambda)*maxRed[best];
        it.mmr=lambda*it.relevance-it.penalty;
        out.push_back(it);
        if(st) st->rounds++;
        if(round==K-1) break;       // 最后一轮选完就不用再更新缓存
        // 更新缓存：只需算剩余候选与"刚选中的这一篇"的相似度
        const vector<WordWeight>& sv=idx.tfidf[c[best].id];
        for(int i=0;i<n;i++)
        {
            if(used[i]) continue;
            double sim=cosineWeight(idx.tfidf[c[i].id],sv);
            if(st) st->simCalls++;
            if(sim>maxRed[i]) maxRed[i]=sim;
        }
    }
    return out;
}

vector<RecItem> recommendTopK(const RecoIndex& idx,int q,int K,Weighting w)
{
    vector<DocScore> top=retrieveTop(idx,q,K,w);
    vector<RecItem> out(top.size());
    for(size_t i=0;i<top.size();i++)
    {
        out[i].id=top[i].id;
        out[i].name=top[i].name;
        out[i].relevance=top[i].score;
        out[i].mmr=top[i].score;
    }
    return out;
}

vector<RecItem> recommendMMR(const RecoIndex& idx,int q,int K,int L,double lambda,MMRStats* st)
{
    if(K<=0) return vector<RecItem>();
    if(L<K) L=K;                    // 保证 L >= K
    vector<DocScore> cands=retrieveTop(idx,q,L,Weighting::TFIDF);
    return mmrRerank(idx,cands,K,lambda,st);
}

void fillRedundancy(const RecoIndex& idx,vector<RecItem>& items,double lambda)
{
    for(size_t i=0;i<items.size();i++)
    {
        double m=0;
        for(size_t j=0;j<i;j++)
        {
            double s=cosineWeight(idx.tfidf[items[i].id],idx.tfidf[items[j].id]);
            if(s>m) m=s;
        }
        items[i].maxRed=m;
        items[i].penalty=(1-lambda)*m;
        items[i].mmr=lambda*items[i].relevance-items[i].penalty;
    }
}

double averageRelevance(const vector<RecItem>& items)
{
    if(items.empty()) return 0;
    double s=0;
    for(size_t i=0;i<items.size();i++) s+=items[i].relevance;
    return s/items.size();
}

double intraListDiversity(const RecoIndex& idx,const vector<RecItem>& items)
{
    int n=(int)items.size();
    if(n<2) return 0;
    double s=0;
    int pairs=0;
    for(int i=0;i<n;i++)
    {
        for(int j=i+1;j<n;j++)
        {
            s+=1-cosineWeight(idx.tfidf[items[i].id],idx.tfidf[items[j].id]);
            pairs++;
        }
    }
    return s/pairs;
}

vector<string> sharedKeywords(const vector<WordWeight>& a,const vector<WordWeight>& b,int n)
{
    vector<WordWeight> common;          // weight 存两边权重的乘积（它对点积的贡献）
    size_t i=0,j=0;
    while(i<a.size()&&j<b.size())
    {
        if(a[i].str==b[j].str)
        {
            WordWeight w;
            w.str=a[i].str;
            w.weight=a[i].weight*b[j].weight;
            common.push_back(w);
            i++; j++;
        }
        else if(a[i].str<b[j].str) i++;
        else j++;
    }
    vector<string> out;
    // 只取前 n 个：做 n 轮"选最大"（n 很小，O(n·m) 足够）
    vector<bool> taken(common.size(),false);
    for(int k=0;k<n;k++)
    {
        int best=-1;
        for(size_t t=0;t<common.size();t++)
        {
            if(taken[t]) continue;
            if(best<0||common[t].weight>common[best].weight) best=(int)t;
        }
        if(best<0) break;
        taken[best]=true;
        out.push_back(common[best].str);
    }
    return out;
}
