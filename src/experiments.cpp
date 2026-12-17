#include "experiments.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <filesystem>

void buildIndexFromStore(const ArticleStore& store,RecoIndex& idx)
{
    const vector<Article>& a=store.articles();
    idx.docs.clear(); idx.titles.clear(); idx.labels.clear();
    for(size_t i=0;i<a.size();i++)
    {
        idx.docs.push_back(a[i].doc);
        idx.titles.push_back(a[i].title);
        idx.labels.push_back(a[i].label);
    }
    buildRecoIndex(idx,store.dfTable());
}

// ---------------- 小工具 ----------------
static double medianOf(vector<double> v)
{
    if(v.empty()) return 0;
    sort(v.begin(),v.end());
    return v[v.size()/2];
}

static double meanOf(const vector<double>& v)
{
    if(v.empty()) return 0;
    double s=0;
    for(size_t i=0;i<v.size();i++) s+=v[i];
    return s/v.size();
}

static double stdOf(const vector<double>& v)
{
    if(v.size()<2) return 0;
    double m=meanOf(v),s=0;
    for(size_t i=0;i<v.size();i++) s+=(v[i]-m)*(v[i]-m);
    return sqrt(s/(v.size()-1));       // 样本标准差
}

static double percentile(vector<double> v,double p)
{
    if(v.empty()) return 0;
    sort(v.begin(),v.end());
    size_t k=(size_t)floor(p*(v.size()-1)+0.5);
    return v[k];
}

static string jsonEscape(const string& s)
{
    string o;
    for(size_t i=0;i<s.size();i++)
    {
        unsigned char c=(unsigned char)s[i];
        if(c=='"'||c=='\\') { o+='\\'; o+=(char)c; }
        else if(c<0x20) { o+=' '; }
        else o+=(char)c;
    }
    return o;
}

static string fmt(double v,int p=4)
{
    stringstream ss;
    ss<<fixed<<setprecision(p)<<v;
    return ss.str();
}

// 类别标签是 Reuters 人工标注的主题，和本程序的算法无关，可以作为"代理"相关性标签：
// 与当前文章同一主题 = 相关。注意这只是主题相关，不等于读者真实的兴趣。
static bool hasLabels(const RecoIndex& idx)
{
    for(size_t i=0;i<idx.labels.size();i++)
        if(idx.labels[i].empty()||idx.labels[i]=="-") return false;
    return !idx.labels.empty();
}

struct Metrics{
    double precision=0,recall=0,ndcg=0;   // 基于类别标签（代理指标）
    double relTfidf=0,relTf=0;            // 平均相关性（分别用 TF-IDF 余弦、TF 余弦衡量）
    double ild=0;                         // 列表内多样性（TF-IDF 余弦距离）
    int coverage=0;                       // 列表里出现了几个不同类别
    int size=0;
};

static Metrics evaluate(const RecoIndex& idx,int q,const vector<RecItem>& items,int K,bool labels)
{
    Metrics m;
    m.size=(int)items.size();
    for(size_t i=0;i<items.size();i++)
    {
        m.relTfidf+=cosineWeight(idx.tfidf[q],idx.tfidf[items[i].id]);
        m.relTf+=cosineWeight(idx.tf[q],idx.tf[items[i].id]);
    }
    if(!items.empty()) { m.relTfidf/=items.size(); m.relTf/=items.size(); }
    m.ild=intraListDiversity(idx,items);
    vector<string> seen;
    for(size_t i=0;i<items.size();i++)
        if(find(seen.begin(),seen.end(),idx.labels[items[i].id])==seen.end()) seen.push_back(idx.labels[items[i].id]);
    m.coverage=(int)seen.size();
    if(labels)
    {
        int R=0;      // 库里与 q 同类的其他非空文章数
        for(size_t d=0;d<idx.docs.size();d++)
            if((int)d!=q&&idx.docs[d].total>0&&idx.labels[d]==idx.labels[q]) R++;
        int hits=0;
        double dcg=0,idcg=0;
        for(size_t i=0;i<items.size();i++)
        {
            if(idx.labels[items[i].id]==idx.labels[q])
            {
                hits++;
                dcg+=1.0/log2(i+2.0);
            }
        }
        for(int i=0;i<min(K,R);i++) idcg+=1.0/log2(i+2.0);
        m.precision=(double)hits/K;
        m.recall=R>0?(double)hits/R:0;
        m.ndcg=idcg>0?dcg/idcg:0;
    }
    return m;
}

// 一种"推荐方法"：给定查询，返回推荐列表
struct Method{
    string experiment;
    string name;
    double lambda;        // 不适用时为 -1
    int kind;             // 0=TF Top-K, 1=TF-IDF Top-K, 2=Top-L+MMR
};

static vector<RecItem> runMethod(const RecoIndex& idx,const Method& m,int q,const ExperimentConfig& cfg,MMRStats* st)
{
    if(m.kind==0) return recommendTopK(idx,q,cfg.K,Weighting::TF);
    if(m.kind==1) return recommendTopK(idx,q,cfg.K,Weighting::TFIDF);
    return recommendMMR(idx,q,cfg.K,cfg.L,m.lambda,st);
}

// 计时：同一查询重复 repeat 次取中位数（微秒）。向量在建索引时已算好，计时只含第 3~6 步。
static double timeMethod(const RecoIndex& idx,const Method& m,int q,const ExperimentConfig& cfg,size_t& sink)
{
    vector<double> t;
    for(int r=0;r<cfg.repeat;r++)
    {
        auto t0=chrono::steady_clock::now();
        vector<RecItem> res=runMethod(idx,m,q,cfg,nullptr);
        auto t1=chrono::steady_clock::now();
        sink+=res.size();              // 用掉结果，防止被编译器优化掉
        t.push_back(chrono::duration<double,micro>(t1-t0).count());
    }
    return medianOf(t);
}

int runRecommendationExperiments(const RecoIndex& idx,const ExperimentConfig& cfg)
{
    int N=(int)idx.docs.size();
    bool labels=hasLabels(idx);
    error_code ec;
    filesystem::create_directories(cfg.outDir,ec);

    vector<Method> methods;
    methods.push_back({"exp1_idf","TF+Cos Top-K",-1,0});
    methods.push_back({"exp1_idf","TF-IDF+Cos Top-K",-1,1});
    methods.push_back({"exp2_mmr","TF-IDF Top-K",-1,1});
    methods.push_back({"exp2_mmr","TF-IDF Top-L+MMR",cfg.lambda,2});
    double lams[7]={0,0.2,0.4,0.6,0.7,0.8,1.0};
    for(int i=0;i<7;i++) methods.push_back({"exp3_lambda","MMR lambda="+fmt(lams[i],1),lams[i],2});

    ofstream pq(cfg.outDir+"/reco_per_query.csv",ios::binary);
    if(!pq.is_open())
    {
        cerr<<"无法写入 "<<cfg.outDir<<"/reco_per_query.csv"<<endl;
        return 1;
    }
    pq<<"experiment,method,lambda,query_id,query_name,query_label,list_size,precision_at_k,recall_at_k,ndcg_at_k,"
        "avg_rel_tfidf,avg_rel_tf,ild,label_coverage,latency_us,mmr_sim_calls\n";

    cout<<"===== 推荐实验（文章库 N="<<N<<"，K="<<cfg.K<<"，L="<<cfg.L<<"，每个查询计时重复 "<<cfg.repeat<<" 次取中位数）====="<<endl;
    cout<<"类别标签："<<(labels?"有（同类=相关，作为代理相关性标签）":"无（不计算 Precision/Recall/NDCG）")<<endl;

    // 汇总：每种方法的各指标（按查询收集）
    struct Agg{ vector<double> p,r,n,rt,rf,ild,cov,lat,sim; };
    vector<Agg> agg(methods.size());
    int lambda1Same=0,queries=0;
    size_t sink=0;
    // 1 个预热查询：让缓存、内存分配器进入稳定状态，不计入结果
    for(size_t k=0;k<methods.size();k++) sink+=runMethod(idx,methods[k],0,cfg,nullptr).size();

    for(int q=0;q<N;q++)
    {
        if(idx.docs[q].total==0) continue;   // 空文章不能作为查询
        queries++;
        vector<RecItem> topk=recommendTopK(idx,q,cfg.K,Weighting::TFIDF);
        for(size_t k=0;k<methods.size();k++)
        {
            MMRStats st;
            vector<RecItem> res=runMethod(idx,methods[k],q,cfg,&st);
            if(methods[k].kind==2&&methods[k].lambda==1.0)
            {
                bool same=(res.size()==topk.size());
                for(size_t i=0;same&&i<res.size();i++) if(res[i].id!=topk[i].id) same=false;
                if(same) lambda1Same++;
            }
            Metrics m=evaluate(idx,q,res,cfg.K,labels);
            double lat=timeMethod(idx,methods[k],q,cfg,sink);
            Agg& g=agg[k];
            g.p.push_back(m.precision); g.r.push_back(m.recall); g.n.push_back(m.ndcg);
            g.rt.push_back(m.relTfidf); g.rf.push_back(m.relTf); g.ild.push_back(m.ild);
            g.cov.push_back(m.coverage); g.lat.push_back(lat); g.sim.push_back((double)st.simCalls);
            pq<<methods[k].experiment<<','<<methods[k].name<<','<<(methods[k].lambda<0?string(""):fmt(methods[k].lambda,1))<<','
              <<q<<','<<idx.docs[q].name<<','<<idx.labels[q]<<','<<m.size<<','
              <<(labels?fmt(m.precision):"")<<','<<(labels?fmt(m.recall):"")<<','<<(labels?fmt(m.ndcg):"")<<','
              <<fmt(m.relTfidf)<<','<<fmt(m.relTf)<<','<<fmt(m.ild)<<','<<m.coverage<<','<<fmt(lat,2)<<','<<st.simCalls<<'\n';
        }
    }

    ofstream sm(cfg.outDir+"/reco_summary.csv",ios::binary);
    sm<<"experiment,method,lambda,queries,precision_at_k,recall_at_k,ndcg_at_k,avg_rel_tfidf,avg_rel_tf,ild,ild_std,"
        "label_coverage,latency_us_mean,latency_us_std,latency_us_p50,latency_us_p95,mmr_sim_calls_mean\n";
    ofstream js(cfg.outDir+"/reco_summary.json",ios::binary);
    js<<"{\n  \"corpus_size\": "<<N<<",\n  \"queries\": "<<queries<<",\n  \"K\": "<<cfg.K<<",\n  \"L\": "<<cfg.L
      <<",\n  \"repeat_per_query\": "<<cfg.repeat<<",\n  \"labels_available\": "<<(labels?"true":"false")
      <<",\n  \"lambda1_equals_topk_queries\": "<<lambda1Same
      <<",\n  \"note\": \"precision/recall/ndcg use Reuters topic labels as proxy relevance (same topic = relevant); avg_rel is cosine similarity, not accuracy. latency is per-query median of repeat runs, in microseconds, excluding index building.\""
      <<",\n  \"methods\": [\n";

    cout<<endl<<left<<setw(12)<<"实验"<<setw(20)<<"方法"<<right<<setw(8)<<"P@K"<<setw(8)<<"NDCG"<<setw(9)<<"Rel(TI)"
        <<setw(9)<<"Rel(TF)"<<setw(8)<<"ILD"<<setw(7)<<"类别数"<<setw(11)<<"耗时(us)"<<endl;
    for(size_t k=0;k<methods.size();k++)
    {
        const Agg& g=agg[k];
        sm<<methods[k].experiment<<','<<methods[k].name<<','<<(methods[k].lambda<0?string(""):fmt(methods[k].lambda,1))<<','
          <<queries<<','<<(labels?fmt(meanOf(g.p)):"")<<','<<(labels?fmt(meanOf(g.r)):"")<<','<<(labels?fmt(meanOf(g.n)):"")<<','
          <<fmt(meanOf(g.rt))<<','<<fmt(meanOf(g.rf))<<','<<fmt(meanOf(g.ild))<<','<<fmt(stdOf(g.ild))<<','
          <<fmt(meanOf(g.cov),3)<<','<<fmt(meanOf(g.lat),2)<<','<<fmt(stdOf(g.lat),2)<<','
          <<fmt(percentile(g.lat,0.5),2)<<','<<fmt(percentile(g.lat,0.95),2)<<','<<fmt(meanOf(g.sim),1)<<'\n';
        js<<"    {\"experiment\": \""<<methods[k].experiment<<"\", \"method\": \""<<jsonEscape(methods[k].name)<<"\", \"lambda\": "
          <<(methods[k].lambda<0?string("null"):fmt(methods[k].lambda,1))
          <<", \"precision_at_k\": "<<(labels?fmt(meanOf(g.p)):"null")<<", \"recall_at_k\": "<<(labels?fmt(meanOf(g.r)):"null")
          <<", \"ndcg_at_k\": "<<(labels?fmt(meanOf(g.n)):"null")
          <<", \"avg_rel_tfidf\": "<<fmt(meanOf(g.rt))<<", \"avg_rel_tf\": "<<fmt(meanOf(g.rf))
          <<", \"ild\": "<<fmt(meanOf(g.ild))<<", \"label_coverage\": "<<fmt(meanOf(g.cov),3)
          <<", \"latency_us_mean\": "<<fmt(meanOf(g.lat),2)<<", \"latency_us_std\": "<<fmt(stdOf(g.lat),2)
          <<", \"latency_us_p95\": "<<fmt(percentile(g.lat,0.95),2)<<", \"mmr_sim_calls_mean\": "<<fmt(meanOf(g.sim),1)<<"}"
          <<(k+1<methods.size()?",":"")<<"\n";
        cout<<left<<setw(12)<<methods[k].experiment<<setw(20)<<methods[k].name<<right<<fixed<<setprecision(4)
            <<setw(8)<<(labels?meanOf(g.p):0)<<setw(8)<<(labels?meanOf(g.n):0)<<setw(9)<<meanOf(g.rt)<<setw(9)<<meanOf(g.rf)
            <<setw(8)<<meanOf(g.ild)<<setw(7)<<setprecision(2)<<meanOf(g.cov)<<setw(11)<<meanOf(g.lat)<<endl;
    }
    js<<"  ]\n}\n";
    cout<<endl<<"λ=1 的 MMR 与 TF-IDF Top-K 完全一致的查询："<<lambda1Same<<"/"<<queries<<endl;
    cout<<"结果已写入 "<<cfg.outDir<<"/reco_per_query.csv、reco_summary.csv、reco_summary.json"<<endl;
    if(sink==0) cout<<"";
    return 0;
}

// 把一条推荐写成 JSON 数组 [下标, 相关性, MMR得分, 最大冗余度, 冗余惩罚]
static string itemJson(const RecItem& it)
{
    return "["+to_string(it.id)+","+fmt(it.relevance)+","+fmt(it.mmr)+","+fmt(it.maxRed)+","+fmt(it.penalty)+"]";
}

bool exportWebData(const RecoIndex& idx,const ExperimentConfig& cfg,const string& sourceNote)
{
    error_code ec;
    filesystem::path p(cfg.webDataPath);
    if(p.has_parent_path()) filesystem::create_directories(p.parent_path(),ec);
    ofstream out(cfg.webDataPath,ios::binary);
    if(!out.is_open())
    {
        cerr<<"无法写入 "<<cfg.webDataPath<<endl;
        return false;
    }
    int N=(int)idx.docs.size();
    const int WEB_REPEAT=5;
    vector<double> lams;
    for(int i=0;i<=10;i++) lams.push_back(i/10.0);

    out<<"// 由 analyzer.exe experiment 自动生成，请勿手工修改。\n";
    out<<"// 内容是 C++ 程序（src/recommendation.cpp）对文章库的真实计算结果，网页只负责显示。\n";
    out<<"window.RECO_DATA={\n";
    out<<"\"source\":\""<<jsonEscape(sourceNote)<<"\",\n";
    out<<"\"K\":"<<cfg.K<<",\"L\":"<<cfg.L<<",\"defaultLambda\":"<<fmt(cfg.lambda,1)<<",\"repeat\":"<<WEB_REPEAT<<",\n";
    out<<"\"lambdas\":[";
    for(size_t i=0;i<lams.size();i++) out<<(i?",":"")<<fmt(lams[i],1);
    out<<"],\n\"item_fields\":[\"id\",\"relevance\",\"mmr\",\"maxRedundancy\",\"penalty\"],\n";
    out<<"\"articles\":[\n";
    for(int i=0;i<N;i++)
    {
        out<<"[\""<<jsonEscape(idx.docs[i].name)<<"\",\""<<jsonEscape(idx.titles[i])<<"\",\""<<jsonEscape(idx.labels[i])<<"\","<<idx.docs[i].total<<"]"
           <<(i+1<N?",":"")<<"\n";
    }
    out<<"],\n\"queries\":{\n";
    bool first=true;
    size_t sink=0;
    for(int q=0;q<N;q++)
    {
        if(idx.docs[q].total==0) continue;
        // Baseline：普通 Top-K，补算每篇与前面各篇的最大相似度（只为显示冗余）
        vector<double> tb;
        vector<RecItem> base;
        for(int r=0;r<WEB_REPEAT;r++)
        {
            auto t0=chrono::steady_clock::now();
            base=recommendTopK(idx,q,cfg.K,Weighting::TFIDF);
            auto t1=chrono::steady_clock::now();
            tb.push_back(chrono::duration<double,micro>(t1-t0).count());
        }
        fillRedundancy(idx,base,1.0);   // λ=1：penalty=0、mmr=relevance，只用 maxRed 显示冗余
        vector<int> shown;
        out<<(first?"":",\n")<<"\""<<q<<"\":{\"base\":{\"items\":[";
        first=false;
        for(size_t i=0;i<base.size();i++){ out<<(i?",":"")<<itemJson(base[i]); shown.push_back(base[i].id); }
        out<<"],\"avgRel\":"<<fmt(averageRelevance(base))<<",\"ild\":"<<fmt(intraListDiversity(idx,base))
           <<",\"latencyUs\":"<<fmt(medianOf(tb),2)<<"},\"mmr\":[";
        for(size_t l=0;l<lams.size();l++)
        {
            vector<double> tm;
            vector<RecItem> res;
            MMRStats st;
            for(int r=0;r<WEB_REPEAT;r++)
            {
                MMRStats s2;
                auto t0=chrono::steady_clock::now();
                res=recommendMMR(idx,q,cfg.K,cfg.L,lams[l],&s2);
                auto t1=chrono::steady_clock::now();
                tm.push_back(chrono::duration<double,micro>(t1-t0).count());
                st=s2;
            }
            sink+=res.size();
            out<<(l?",":"")<<"{\"items\":[";
            for(size_t i=0;i<res.size();i++)
            {
                out<<(i?",":"")<<itemJson(res[i]);
                if(find(shown.begin(),shown.end(),res[i].id)==shown.end()) shown.push_back(res[i].id);
            }
            out<<"],\"avgRel\":"<<fmt(averageRelevance(res))<<",\"ild\":"<<fmt(intraListDiversity(idx,res))
               <<",\"latencyUs\":"<<fmt(medianOf(tm),2)<<",\"simCalls\":"<<st.simCalls<<"}";
        }
        // 推荐理由：当前文章与每篇出现过的推荐文章的共同高权重词
        out<<"],\"kw\":{";
        for(size_t i=0;i<shown.size();i++)
        {
            vector<string> kw=sharedKeywords(idx.tfidf[q],idx.tfidf[shown[i]],3);
            out<<(i?",":"")<<"\""<<shown[i]<<"\":\"";
            for(size_t k=0;k<kw.size();k++) out<<(k?" ":"")<<kw[k];
            out<<"\"";
        }
        out<<"}}";
    }
    out<<"\n}};\n";
    cout<<"前端数据已写入 "<<cfg.webDataPath<<"（"<<N<<" 篇文章 × "<<lams.size()<<" 个 λ）"<<endl;
    if(sink==0) cout<<"";
    return true;
}
