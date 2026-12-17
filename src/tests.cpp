#include "tests.h"
#include "bst.h"
#include "avl.h"
#include "hash_table.h"
#include "merge_sort.h"
#include "benchmark.h"
#include "similarity.h"
#include "min_heap.h"
#include "recommendation.h"
#include "persistence.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <random>
#include <cmath>
#include <cstdio>
#include <algorithm>

void runPersistenceTests();
void runMMRTests();

// ===================================================================
//  集成测试：逐项检查，打印 PASS/FAIL，最后汇总（运行：analyzer.exe test）
// ===================================================================
static int passCnt=0,failCnt=0;
static void check(bool ok,const string& name)
{
    if(ok)
    {
        passCnt++;
        cout<<"[PASS] "<<name<<endl;
    }
    else
    {
        failCnt++;
        cout<<"[FAIL] "<<name<<endl;
    }
}

static bool approxEq(double a,double b)
{
    return fabs(a-b)<1e-4;
}


static double rawCos(const string& a,const string& b)
{
    vector<StringCount> A,B;
    countWords(splitWords(a),A);
    countWords(splitWords(b),B);
    return cosineWeight(countsToWeights(A),countsToWeights(B));
}

int runTests()
{
    cout<<"===== 集成测试 ====="<<endl;

    // ---------- 原有功能回归 ----------
    vector<string> t1,t2,srt;
    check(readWords("data/test1.txt",t1)&&t1.size()==10,"分词：test1 共 10 个单词");
    readWords("data/test2.txt",t2);
    readWords("data/sorted.txt",srt);
    {
        BiSortTree b; AVLTree a;
        for(size_t i=0;i<srt.size();i++){ b.InsertBST(srt[i]); a.InsertAVL(srt[i]); }
        check(b.heightBST()==8&&a.heightAVL()==4,"树高：sorted.txt BST=8，AVL=4");
    }
    {
        BiSortTree b; AVLTree a;
        for(size_t i=0;i<t1.size();i++){ b.InsertBST(t1[i]); a.InsertAVL(t1[i]); }
        check(b.heightBST()==7&&a.heightAVL()==3,"树高：test1 BST=7，AVL=3");
        check(a.SearchAVL("the")==3&&a.SearchAVL("cat")==2&&b.SearchBST("dog")==0,"AVL/BST 查找：the=3 cat=2 dog=0");
        vector<StringCount> v; a.collectInOrder(v);
        mergeSort(v,0,(int)v.size()-1);
        check(v[0].str=="the"&&v[1].str=="cat"&&v[2].str=="happy","归并排序 Top N：the, cat, happy（同频按字母序）");
    }
    {
        vector<StringCount> A,B;
        countWords(t1,A); countWords(t2,B);
        check(approxEq(cosineMerge(A,B),0.6667),"原始余弦：test1 vs test2 = 0.6667");
    }
    check(approxEq(rawCos("a a b","a b b"),0.8),"原始余弦：\"a a b\" vs \"a b b\" = 0.8");
    check(approxEq(rawCos("the cat","the dog"),0.5),"原始余弦：\"the cat\" vs \"the dog\" = 0.5");
    check(approxEq(rawCos("a b c","c b a"),1.0),"原始余弦：语序不同 = 1");
    check(approxEq(rawCos("The CAT","the cat"),1.0),"原始余弦：大小写不同 = 1");
    check(approxEq(rawCos("apple","banana"),0.0),"原始余弦：无公共词 = 0");
    check(approxEq(rawCos("a","a b"),0.7071),"原始余弦：\"a\" vs \"a b\" = 0.7071（模长包含剩余词）");
    check(rawCos("","a b")==0,"原始余弦：空文本 = 0，不出现 nan");

    // ---------- 模块 1：哈希表 ----------
    {
        HashTable h;
        for(size_t i=0;i<t1.size();i++) h.InsertHash(t1[i]);
        check(h.SearchHash("the")==3&&h.SearchHash("cat")==2&&h.SearchHash("dog")==0&&h.sizeHash()==7,
              "哈希表 test1：the=3 cat=2 dog=0，不同单词 7");
    }
    {
        HashTable h(7);
        for(size_t i=0;i<t1.size();i++) h.InsertHash(t1[i]);
        check(h.SearchHash("the")==3&&h.SearchHash("happy")==1&&h.sizeHash()==7&&approxEq(h.loadFactor(),1.0),
              "哈希表 capacity=7（制造冲突）结果仍正确，装填因子 1.0");
        check(h.collisions()==h.sizeHash()-h.nonEmptyBuckets(),"冲突数 = 不同单词数 - 非空桶数");
    }
    {
        HashTable h(1);
        for(size_t i=0;i<t1.size();i++) h.InsertHash(t1[i]);
        check(h.maxChainLength()==7&&h.nonEmptyBuckets()==1&&h.SearchHash("mat")==1,"哈希表 capacity=1：全部挂在一条链上也正确");
    }
    {
        bool allOk=true;
        int caps[3]={1,7,10007};
        vector<vector<string>> sets={t1,t2,srt};
        vector<Document> docs;
        loadCorpus("data/corpus",docs);
        for(size_t d=0;d<docs.size();d++)
        {
            vector<string> w; readWords(docs[d].name,w); sets.push_back(w);
        }
        vector<string> big;
        for(int i=0;i<3000;i++) big.push_back(makeWord((i*7919)%1000,5));
        sets.push_back(big);
        for(size_t s=0;s<sets.size();s++)
            for(int c=0;c<3;c++)
                if(!checkConsistency(sets[s],caps[c])) allOk=false;
        check(allOk,"三结构一致：test1/test2/sorted/文档库全部文件/3000 词随机数据 × 桶数 1/7/10007");
    }

    // ---------- 模块 2：TF-IDF ----------
    {
        vector<Document> docs={makeDoc("d1","a a b"),makeDoc("d2","b c")};
        HashTable df;
        buildDF(docs,df);
        check(df.SearchHash("a")==1&&df.SearchHash("b")==2&&df.SearchHash("c")==1,"DF：a=1 b=2 c=1");
        vector<WordWeight> w=toTfIdf(docs[0],df,2);
        // TF(a)=2/3, IDF(a)=ln(3/2)+1=1.405465 -> 0.936977；TF(b)=1/3, IDF(b)=ln(3/3)+1=1 -> 0.333333
        check(w.size()==2&&w[0].str=="a"&&approxEq(w[0].weight,0.936977)&&approxEq(w[1].weight,0.333333),
              "TF-IDF 手算：a=0.936977，b=0.333333");
        check(approxEq(idf(2,2),1.0),"所有文档都含的词 IDF=1（平滑后不为 0）");
        check(approxEq(idf(2,0),log(3.0)+1),"文档库没有的词 DF=0 不会除 0");
    }
    {
        vector<Document> docs;
        check(loadCorpus("data/corpus",docs)&&docs.size()>=10,"读取文档库 data/corpus");
        HashTable df; buildDF(docs,df);
        int N=(int)docs.size();
        Document cat1,catCopy,common,dog,unique,empty;
        loadDocument("data/corpus/cat1.txt",cat1);
        loadDocument("data/corpus/cat1_copy.txt",catCopy);
        loadDocument("data/corpus/common.txt",common);
        loadDocument("data/corpus/dog.txt",dog);
        loadDocument("data/corpus/unique.txt",unique);
        loadDocument("data/corpus/empty.txt",empty);
        check(approxEq(cosineWeight(toTfIdf(cat1,df,N),toTfIdf(catCopy,df,N)),1.0)&&
              approxEq(cosineWeight(countsToWeights(cat1.counts),countsToWeights(catCopy.counts)),1.0),
              "相同文本：原始与 TF-IDF 都 = 1");
        check(approxEq(cosineWeight(toTfIdf(cat1,df,N),toTfIdf(unique,df,N)),0.0)&&
              approxEq(cosineWeight(countsToWeights(cat1.counts),countsToWeights(unique.counts)),0.0),
              "完全不同文本：原始与 TF-IDF 都 = 0");
        double raw=cosineWeight(countsToWeights(common.counts),countsToWeights(dog.counts));
        double ti=cosineWeight(toTfIdf(common,df,N),toTfIdf(dog,df,N));
        check(ti<raw,"常见词影响：只含常见词的 common 与 dog，TF-IDF 相似度低于原始词频");
        check(cosineWeight(toTfIdf(empty,df,N),toTfIdf(dog,df,N))==0,"空文档 TF-IDF 相似度 = 0，不出现 nan");
    }

    // ---------- 模块 3：最小堆 + Top K ----------
    {
        MinHeap h;
        mt19937 rng(7);
        vector<double> vals;
        for(int i=0;i<200;i++)
        {
            DocScore x; x.score=(rng()%1000)/1000.0; x.name="d"+to_string(i);
            vals.push_back(x.score); h.Push(x);
        }
        bool ok=(h.size()==200);
        double prev=-1;
        while(!h.empty())
        {
            if(h.Top().score<prev) ok=false;
            prev=h.Top().score;
            h.Pop();
        }
        check(ok,"最小堆：200 个随机数 Push 后依次 Pop 为非降序");
    }
    {
        vector<Document> docs;
        loadCorpus("data/corpus",docs);
        HashTable df; buildDF(docs,df);
        int N=(int)docs.size();
        Document q; loadDocument("data/corpus/dog.txt",q);
        // 暴力对照：全部算出来，选择排序取前 K，和最小堆的结果逐个比较
        vector<DocScore> all;
        int emptyCnt=0;
        for(size_t d=0;d<docs.size();d++)
        {
            if(sameFile(docs[d].name,q.name)) continue;
            if(docs[d].total==0){ emptyCnt++; continue; }
            DocScore s; s.name=docs[d].name; s.score=cosineWeight(toTfIdf(q,df,N),toTfIdf(docs[d],df,N));
            all.push_back(s);
        }
        for(size_t i=0;i<all.size();i++)
            for(size_t j=i+1;j<all.size();j++)
                if(worse(all[i],all[j])) swap(all[i],all[j]);
        bool same=true;
        for(int K=1;K<=(int)all.size();K++)
        {
            int sk;
            vector<DocScore> r=topK(q,docs,df,N,K,sk);
            if((int)r.size()!=K){ same=false; break; }
            for(int i=0;i<K;i++) if(r[i].name!=all[i].name) same=false;
            for(int i=0;i+1<K;i++) if(r[i].score<r[i+1].score) same=false;
        }
        check(same,"Top K：K=1..全部，结果与暴力排序完全一致且降序");
        int sk;
        vector<DocScore> r=topK(q,docs,df,N,100,sk);
        check((int)r.size()==(int)all.size(),"Top K：K 超过文档数时返回全部候选");
        bool noSelf=true;
        for(size_t i=0;i<r.size();i++) if(r[i].name==q.name) noSelf=false;
        check(noSelf,"Top K：结果不包含查询文档自身");
        check(sk==emptyCnt&&sk>=1,"Top K：空文档被跳过");
        check(topK(q,docs,df,N,0,sk).empty(),"Top K：K=0 返回空结果");
        Document e; loadDocument("data/corpus/empty.txt",e);
        check(topK(e,docs,df,N,3,sk).empty(),"Top K：查询文档为空返回空结果");
        // 相同相似度：cat1 和 cat1_copy 内容一样，对任何查询得分都相同，名字小的排前面
        int p1=-1,p2=-1;
        for(size_t i=0;i<r.size();i++)
        {
            if(r[i].name=="data/corpus/cat1.txt") p1=(int)i;
            if(r[i].name=="data/corpus/cat1_copy.txt") p2=(int)i;
        }
        check(p1>=0&&p2==p1+1&&r[p1].score==r[p2].score,"Top K：相似度相同按文件名排序，结果确定");

        // 路径写法不同但是同一个文件：仍然不能推荐自己；内容相同但不是同一个文件的仍保留
        string aliases[2]={"./data/corpus/dog.txt","data/corpus/../corpus/dog.txt"};
        for(int k=0;k<2;k++)
        {
            Document qa; loadDocument(aliases[k],qa);
            vector<DocScore> ra=topK(qa,docs,df,N,100,sk);
            bool ok=((int)ra.size()==(int)all.size());
            for(size_t i=0;i<ra.size();i++) if(ra[i].name=="data/corpus/dog.txt") ok=false;
            check(ok,"Top K：查询路径写成 "+aliases[k]+" 也不会推荐自己");
        }
        Document qc; loadDocument("data/corpus/cat1.txt",qc);
        vector<DocScore> rc=topK(qc,docs,df,N,1,sk);
        check(rc.size()==1&&rc[0].name=="data/corpus/cat1_copy.txt"&&approxEq(rc[0].score,1.0),
              "Top K：内容相同但不是同一个文件（cat1_copy）仍会被推荐，相似度 1");
    }

    // ---------- 测试报告发现的问题（回归测试）----------
    {
        // 0x1A（Windows 文本模式下的"文件结束"字符）后面的单词也要读到
        string path="data/test_ctrl_tmp.txt";
        {
            ofstream out(path,ios::binary);
            out<<"before"<<(char)0x1A<<"after";
        }
        vector<string> w;
        readWords(path,w);
        remove(path.c_str());
        check(w.size()==2&&w[0]=="before"&&w[1]=="after","分词：遇到 0x1A 不会提前结束，before/after 都读到");
    }
    {
        // cosineMerge 只返回结果，不往屏幕打印
        vector<StringCount> A,B;
        countWords(splitWords("a b"),B);
        stringstream buf;
        streambuf* old=cout.rdbuf(buf.rdbuf());   // 暂时把 cout 的输出改到 buf 里
        double r=cosineMerge(A,B);
        cout.rdbuf(old);                           // 恢复
        check(r==0&&buf.str().empty(),"cosineMerge：空文档返回 0，且函数内部不打印");
    }


    // ---------- 数据持久化 + MMR（本次新增）----------
    runPersistenceTests();
    runMMRTests();

    cout<<endl<<"通过 "<<passCnt<<" 项，失败 "<<failCnt<<" 项"<<endl;
    return failCnt==0?0:1;
}



// ===================================================================
//  持久化测试
// ===================================================================
// 两个 DF 表是否完全相同：对库里出现过的每个词比较 DF，再比较不同词数
static bool sameDF(const ArticleStore& s,const HashTable& fresh)
{
    if(s.dfTable().sizeHash()!=fresh.sizeHash()) return false;
    const vector<Article>& a=s.articles();
    for(size_t i=0;i<a.size();i++)
        for(size_t j=0;j<a[i].doc.counts.size();j++)
            if(s.dfTable().SearchHash(a[i].doc.counts[j].str)!=fresh.SearchHash(a[i].doc.counts[j].str)) return false;
    return true;
}

static bool dfMatchesRebuild(const ArticleStore& s)
{
    vector<Document> docs;
    for(size_t i=0;i<s.articles().size();i++) docs.push_back(s.articles()[i].doc);
    HashTable fresh;
    buildDF(docs,fresh);
    return sameDF(s,fresh);
}

static bool sameStore(const ArticleStore& a,const ArticleStore& b)
{
    if(a.size()!=b.size()) return false;
    for(int i=0;i<a.size();i++)
    {
        const Article& x=a.articles()[i];
        const Article& y=b.articles()[i];
        if(x.id!=y.id||x.title!=y.title||x.label!=y.label||x.source!=y.source||x.doc.name!=y.doc.name
           ||x.doc.total!=y.doc.total||x.doc.counts.size()!=y.doc.counts.size()) return false;
        for(size_t j=0;j<x.doc.counts.size();j++)
            if(x.doc.counts[j].str!=y.doc.counts[j].str||x.doc.counts[j].num!=y.doc.counts[j].num) return false;
    }
    return true;
}

static string readAll(const string& path)
{
    ifstream in(path,ios::binary);
    stringstream ss; ss<<in.rdbuf();
    return ss.str();
}

static void writeAll(const string& path,const string& s)
{
    ofstream out(path,ios::binary);
    out<<s;
}

void runPersistenceTests()
{
    {
        HashTable h(7);
        h.InsertHash("a"); h.InsertHash("a"); h.InsertHash("b"); h.InsertHash("c");
        bool ok=h.DecreaseHash("a")&&h.SearchHash("a")==1&&h.sizeHash()==3;
        ok=ok&&h.DecreaseHash("a")&&h.SearchHash("a")==0&&h.sizeHash()==2;
        ok=ok&&!h.DecreaseHash("a")&&!h.DecreaseHash("zzz")&&h.SearchHash("b")==1&&h.SearchHash("c")==1;
        check(ok,"哈希表 DecreaseHash：减到 0 删除节点，不存在返回 false，其他词不受影响");
    }
    const string lib="data/test_library_tmp.txt";
    ArticleStore s;
    string err;
    bool built=s.buildFromDir("data/reuters",err);
    check(built&&s.size()==400,"持久化：从 data/reuters 建库，共 400 篇");
    check(dfMatchesRebuild(s),"持久化：建库时增量维护的 DF 与重新 buildDF 完全一致");
    check(s.save(lib,err),"持久化：保存文章库");
    {
        ArticleStore r;
        bool ok=r.load(lib,err);
        check(ok&&sameStore(s,r)&&dfMatchesRebuild(r),"持久化：重新读入后文章、词频表、DF 与保存前完全一致（模拟程序重启）");
        // 读回后推荐结果也一样
        RecoIndex a,b;
        for(int i=0;i<s.size();i++){ a.docs.push_back(s.articles()[i].doc); b.docs.push_back(r.articles()[i].doc); }
        buildRecoIndex(a,s.dfTable()); buildRecoIndex(b,r.dfTable());
        bool same=true;
        for(int q=0;q<s.size();q+=37)
        {
            vector<RecItem> x=recommendMMR(a,q,10,50,0.7), y=recommendMMR(b,q,10,50,0.7);
            if(x.size()!=y.size()) same=false;
            for(size_t i=0;same&&i<x.size();i++) if(x[i].id!=y[i].id||x[i].mmr!=y[i].mmr) same=false;
        }
        check(same,"持久化：读回的库算出的 MMR 推荐与原库完全相同");
        int nid=r.addArticle("data/corpus/dog.txt","pets","Dog test",err);
        check(nid==s.articles().back().id+1,"持久化：重启后新增文章的 id 接着原来的编号（next_id 被保存）");
    }
    {
        ArticleStore t;
        t.load(lib,err);
        int id=t.addArticle("data/corpus/dog.txt","pets","Dog test",err);
        bool ok=(id>0&&t.size()==401&&dfMatchesRebuild(t)&&t.dfTable().SearchHash("barks")>=1);
        check(ok,"新增文章：DF 增量更新后与重建一致");
        check(t.addArticle("data/corpus/dog.txt","pets","again",err)<0,"新增文章：同一来源重复添加被拒绝");
        check(t.updateArticle(id,"data/corpus/cooking.txt",err)&&dfMatchesRebuild(t)
              &&t.articles()[t.indexOf(id)].doc.name=="data/corpus/dog.txt","修改文章：换成新内容后 DF 正确、文章身份不变");
        int before=t.dfTable().sizeHash();
        check(t.removeArticle(id)&&t.size()==400&&dfMatchesRebuild(t)&&t.dfTable().sizeHash()<=before,"删除文章：DF 中该文章的词被减掉，与重建一致");
        check(!t.removeArticle(id)&&!t.updateArticle(99999,"data/test1.txt",err),"删除/修改不存在的 id 返回失败");
        // 增删改后保存再读，仍一致
        t.addArticle("data/test1.txt","-","test1",err);
        t.save(lib,err);
        ArticleStore u;
        check(u.load(lib,err)&&sameStore(t,u)&&dfMatchesRebuild(u),"增删改后保存、重新读入，内容与 DF 一致");
    }
    {
        ArticleStore v;
        v.addArticle("data/test1.txt","-","keep",err);
        bool ok=!v.load("data/no_such_library.txt",err)&&v.size()==1;
        check(ok,"读入：文件缺失时返回失败，内存中原有的库不变");
        string good=readAll(lib);
        size_t p=good.find("\nW ");
        string bad=good; bad[p+3]=(bad[p+3]=='z'?'y':'z');            // 改掉一个字母
        writeAll(lib,bad);
        check(!v.load(lib,err)&&v.size()==1,"读入：内容被改动 -> 校验值不符，拒绝读入");
        writeAll(lib,good.substr(0,good.size()/2));                     // 截断
        check(!v.load(lib,err),"读入：文件被截断 -> 拒绝读入");
        writeAll(lib,"hello\nCHECKSUM 0\n");
        check(!v.load(lib,err),"读入：不是文章库格式 -> 拒绝读入");
        writeAll(lib,good);
        check(v.load(lib,err)&&v.size()==401,"读入：恢复正确文件后可以正常读入");
    }
    remove(lib.c_str());
    remove((lib+".bak").c_str());
}

// ===================================================================
//  MMR 测试
// ===================================================================
// 不用缓存的"教科书版" MMR：每轮对每个剩余候选，重新算它与所有已选文章的最大相似度
static vector<int> mmrBrute(const RecoIndex& idx,const vector<DocScore>& c,int K,double lambda)
{
    vector<int> sel;
    vector<bool> used(c.size(),false);
    K=min(K,(int)c.size());
    for(int round=0;round<K;round++)
    {
        int best=-1; double bs=0;
        for(size_t i=0;i<c.size();i++)
        {
            if(used[i]) continue;
            double red=0;
            for(size_t j=0;j<sel.size();j++) red=max(red,cosineWeight(idx.tfidf[c[i].id],idx.tfidf[c[sel[j]].id]));
            double s=(round==0)?c[i].score:lambda*c[i].score-(1-lambda)*red;
            if(best<0||s>bs||(s==bs&&c[i].name<c[best].name)){ best=(int)i; bs=s; }
        }
        used[best]=true;
        sel.push_back(best);
    }
    vector<int> ids;
    for(size_t i=0;i<sel.size();i++) ids.push_back(c[sel[i]].id);
    return ids;
}

static RecoIndex makeIndex(const vector<Document>& docs)
{
    RecoIndex idx;
    idx.docs=docs;
    HashTable df;
    buildDF(docs,df);
    buildRecoIndex(idx,df);
    return idx;
}

void runMMRTests()
{
    // 小例子：d1、d2 内容完全一样（高度冗余），d3 只和查询部分相关
    vector<Document> small={makeDoc("q","apple banana"),makeDoc("d1","apple banana cherry"),
                            makeDoc("d2","apple banana cherry"),makeDoc("d3","apple durian")};
    RecoIndex si=makeIndex(small);
    {
        vector<RecItem> b=recommendTopK(si,0,2);
        vector<RecItem> m=recommendMMR(si,0,2,3,0.5);
        check(b.size()==2&&b[0].name=="d1"&&b[1].name=="d2","MMR 小例子：普通 Top-2 选中两篇重复文章 d1、d2");
        check(m.size()==2&&m[0].name=="d1"&&m[1].name=="d3","MMR 小例子：λ=0.5 第 2 篇避开重复的 d2，改选 d3");
        bool f=approxEq(m[1].maxRed,cosineWeight(si.tfidf[m[1].id],si.tfidf[m[0].id]))
              &&approxEq(m[1].penalty,0.5*m[1].maxRed)&&approxEq(m[1].mmr,0.5*m[1].relevance-0.5*m[1].maxRed)
              &&m[0].maxRed==0&&m[0].penalty==0;
        check(f,"MMR 小例子：记录的冗余度、惩罚、MMR 得分符合公式，第 1 篇冗余为 0");
        vector<RecItem> m1=recommendMMR(si,0,2,3,1.0);
        check(m1.size()==2&&m1[0].name=="d1"&&m1[1].name=="d2","MMR 小例子：λ=1 时与普通 Top-K 相同");
    }
    {
        vector<Document> docs;
        loadCorpus("data/corpus",docs);
        RecoIndex ci=makeIndex(docs);
        HashTable df; buildDF(docs,df);
        int N=(int)docs.size();
        bool same=true;
        for(int q=0;q<N;q++)
        {
            if(docs[q].total==0) continue;
            int sk;
            vector<DocScore> old=topK(docs[q],docs,df,N,100,sk);
            vector<DocScore> now=retrieveTop(ci,q,100);
            if(old.size()!=now.size()) { same=false; break; }
            for(size_t i=0;i<old.size();i++) if(old[i].name!=now[i].name||old[i].score!=now[i].score) same=false;
        }
        check(same,"Top-L 候选：retrieveTop 与原 topK 在 12 篇文档库上结果完全一致");
        int dog=-1,empty=-1;
        for(int i=0;i<N;i++){ if(docs[i].name=="data/corpus/dog.txt") dog=i; if(docs[i].total==0) empty=i; }
        vector<RecItem> r=recommendMMR(ci,dog,10,50,0.7);
        check((int)r.size()==N-2,"候选不足：L=50、K=10 但只有 "+to_string(N-2)+" 篇可推荐，安全返回全部");
        bool clean=true;
        vector<int> seen;
        for(size_t i=0;i<r.size();i++)
        {
            if(r[i].id==dog||r[i].id==empty) clean=false;
            if(find(seen.begin(),seen.end(),r[i].id)!=seen.end()) clean=false;
            seen.push_back(r[i].id);
        }
        check(clean,"MMR：结果不含当前文章自身、不含空文章、没有重复");
        check(recommendMMR(ci,empty,10,50,0.7).empty()&&recommendTopK(ci,empty,10).empty(),"MMR：当前文章为空（零向量）返回空结果");
        check(recommendMMR(ci,dog,0,50,0.7).empty()&&recommendMMR(ci,-1,10,50,0.7).empty(),"MMR：K=0 或文章下标非法返回空结果");
        check(recommendMMR(ci,dog,5,3,0.7).size()==5,"MMR：L<K 时按 L=K 处理，仍返回 K 篇");
        check(mmrRerank(ci,vector<DocScore>(),5,0.7).empty(),"MMR：空候选集合返回空结果");
        vector<DocScore> c=retrieveTop(ci,dog,4);
        vector<DocScore> dup=c; dup.push_back(c[0]); dup.push_back(c[1]);
        vector<RecItem> d=mmrRerank(ci,dup,10,0.5);
        check(d.size()==4,"MMR：候选里有重复文章时去重（4 篇候选重复 2 次，结果仍 4 篇）");
    }
    {
        ArticleStore s; string err;
        s.buildFromDir("data/reuters",err);
        RecoIndex ri;
        for(int i=0;i<s.size();i++) ri.docs.push_back(s.articles()[i].doc);
        buildRecoIndex(ri,s.dfTable());
        int N=(int)ri.docs.size();
        bool eq1=true,brute=true,first=true,lam0=true,calls=true;
        double lams[7]={0,0.2,0.4,0.6,0.7,0.8,1.0};
        for(int q=0;q<N;q++)
        {
            vector<RecItem> b=recommendTopK(ri,q,10);
            vector<RecItem> m=recommendMMR(ri,q,10,50,1.0);
            if(b.size()!=m.size()) eq1=false;
            for(size_t i=0;eq1&&i<b.size();i++) if(b[i].id!=m[i].id) eq1=false;
            if(q%20!=0) continue;
            vector<DocScore> cands=retrieveTop(ri,q,50);
            for(int l=0;l<7;l++)
            {
                MMRStats st;
                vector<RecItem> r=mmrRerank(ri,cands,10,lams[l],&st);
                vector<int> ref=mmrBrute(ri,cands,10,lams[l]);
                if(r.size()!=ref.size()) brute=false;
                for(size_t i=0;brute&&i<r.size();i++) if(r[i].id!=ref[i]) brute=false;
                if(r.empty()||r[0].id!=cands[0].id) first=false;
                long long n=(long long)cands.size(),expect=0;
                for(int k=1;k<(int)r.size();k++) expect+=n-k;     // 第 k 轮后剩 n-k 篇，各算一次
                if(st.simCalls!=expect) calls=false;
                if(lams[l]==0)
                {
                    // λ=0：第 2 篇起，每次选的都是剩余候选里冗余度最小的
                    for(size_t i=1;i<r.size();i++)
                    {
                        for(size_t j=0;j<cands.size();j++)
                        {
                            bool usedBefore=false;
                            for(size_t t=0;t<i;t++) if(r[t].id==cands[j].id) usedBefore=true;
                            if(usedBefore) continue;
                            double red=0;
                            for(size_t t=0;t<i;t++) red=max(red,cosineWeight(ri.tfidf[cands[j].id],ri.tfidf[r[t].id]));
                            if(red<r[i].maxRed-1e-12) lam0=false;
                        }
                    }
                }
            }
        }
        check(eq1,"MMR：λ=1 时 400 个查询的结果全部与 TF-IDF Top-K 完全相同（顺序也相同）");
        check(brute,"MMR：带缓存的实现与不带缓存的暴力实现，7 个 λ × 20 个查询结果完全一致");
        check(first,"MMR：任何 λ 下第 1 篇都是相关性最高的候选");
        check(lam0,"MMR：λ=0 时第 2 篇起只看冗余度，每次选冗余度最小的");
        check(calls,"MMR：缓存最大冗余度后，相似度计算次数 = Σ(L-k)，不超过 K·L");
        // ILD 手算：两篇完全相同 -> 0；只有 1 篇 -> 0
        vector<RecItem> two(2);
        two[0].id=0; two[1].id=0;
        vector<RecItem> one(1);
        one[0].id=0;
        check(approxEq(intraListDiversity(ri,two),0)&&intraListDiversity(ri,one)==0&&averageRelevance(vector<RecItem>())==0,
              "指标：相同文章 ILD=0，少于 2 篇 ILD=0，空列表平均相关性=0");
    }
}
