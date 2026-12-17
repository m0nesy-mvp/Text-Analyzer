// 模块：用户交互（Interface）——命令行入口
// 编译（在仓库根目录）：
//   g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/*.cpp -o analyzer.exe
// 运行模式：
//   analyzer.exe                     原有交互演示（词频、BST/AVL/哈希、TF-IDF、Top K）
//   analyzer.exe test                集成测试
//   analyzer.exe bench               BST/AVL/哈希表 性能实验
//   analyzer.exe lib <子命令>        文章库（持久化）：build / list / add / remove / update
//   analyzer.exe recommend <id> [K] [L] [λ]   给 id 号文章做推荐：普通 Top-K 与 MMR 左右对比
//   analyzer.exe experiment [重复次数]        推荐实验 1~3 + 导出前端数据
#ifdef _WIN32
#include <windows.h>
#endif
#include "bst.h"
#include "avl.h"
#include "hash_table.h"
#include "merge_sort.h"
#include "benchmark.h"
#include "similarity.h"
#include "recommendation.h"
#include "persistence.h"
#include "experiments.h"
#include "tests.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdlib>

const string LIBRARY_PATH="data/library.txt";     // 文章库文件
const string LIBRARY_SOURCE="data/reuters";       // 文章库文件不存在时，从这里建库

// 读文章库：文件存在就读；不存在就从 data/reuters 建库并保存。
// 文件损坏时不覆盖它，提示用户用 "lib build" 重建（重建时旧文件会改名为 .bak 保留）。
static bool openLibrary(ArticleStore& store)
{
    string err;
    if(store.load(LIBRARY_PATH,err))
    {
        return true;
    }
    ifstream test(LIBRARY_PATH);
    if(test.is_open())
    {
        cerr<<"文章库 "<<LIBRARY_PATH<<" 无法读取："<<err<<endl;
        cerr<<"可运行 analyzer.exe lib build 重新建库（旧文件会保留为 .bak）"<<endl;
        return false;
    }
    cout<<"未找到 "<<LIBRARY_PATH<<"，从 "<<LIBRARY_SOURCE<<" 建库……"<<endl;
    if(!store.buildFromDir(LIBRARY_SOURCE,err)||!store.save(LIBRARY_PATH,err))
    {
        cerr<<"建库失败："<<err<<endl;
        return false;
    }
    cout<<"已建库并保存，共 "<<store.size()<<" 篇"<<endl;
    return true;
}

static int libCommand(int argc,char* argv[])
{
    string sub=argc>2?argv[2]:"";
    ArticleStore store;
    string err;
    if(sub=="build")
    {
        string dir=argc>3?argv[3]:LIBRARY_SOURCE;
        if(!store.buildFromDir(dir,err)||!store.save(LIBRARY_PATH,err))
        {
            cerr<<"建库失败："<<err<<endl;
            return 1;
        }
        cout<<"已从 "<<dir<<" 建库：共 "<<store.size()<<" 篇，不同单词 "<<store.dfTable().sizeHash()<<" 个，保存到 "<<LIBRARY_PATH<<endl;
        return 0;
    }
    if(!openLibrary(store)) return 1;
    if(sub=="list"||sub=="")
    {
        cout<<"文章库 "<<LIBRARY_PATH<<"：共 "<<store.size()<<" 篇，不同单词 "<<store.dfTable().sizeHash()<<" 个"<<endl;
        for(int i=0;i<store.size();i++)
        {
            const Article& a=store.articles()[i];
            cout<<right<<setw(5)<<a.id<<"  "<<left<<setw(10)<<a.label<<setw(6)<<a.doc.total<<a.title<<endl;
        }
        return 0;
    }
    if(sub=="add"&&argc>3)
    {
        string label=argc>4?argv[4]:"-";
        string title;
        for(int i=5;i<argc;i++) title+=(i>5?" ":"")+string(argv[i]);
        int id=store.addArticle(argv[3],label,title,err);
        if(id<0){ cerr<<"新增失败："<<err<<endl; return 1; }
        if(!store.save(LIBRARY_PATH,err)){ cerr<<"保存失败："<<err<<endl; return 1; }
        cout<<"已新增文章 id="<<id<<"，库中共 "<<store.size()<<" 篇（DF 已更新并保存）"<<endl;
        return 0;
    }
    if(sub=="remove"&&argc>3)
    {
        int id=atoi(argv[3]);
        if(!store.removeArticle(id)){ cerr<<"没有 id="<<id<<" 的文章"<<endl; return 1; }
        if(!store.save(LIBRARY_PATH,err)){ cerr<<"保存失败："<<err<<endl; return 1; }
        cout<<"已删除文章 id="<<id<<"，库中共 "<<store.size()<<" 篇"<<endl;
        return 0;
    }
    if(sub=="update"&&argc>4)
    {
        int id=atoi(argv[3]);
        if(!store.updateArticle(id,argv[4],err)){ cerr<<"修改失败："<<err<<endl; return 1; }
        if(!store.save(LIBRARY_PATH,err)){ cerr<<"保存失败："<<err<<endl; return 1; }
        cout<<"已用 "<<argv[4]<<" 更新文章 id="<<id<<endl;
        return 0;
    }
    cerr<<"用法：analyzer.exe lib build [目录] | list | add <文件> [标签] [标题] | remove <id> | update <id> <文件>"<<endl;
    return 1;
}

static void printList(const RecoIndex& idx,int q,const string& title,const vector<RecItem>& r,double lambda,bool isMMR)
{
    cout<<"---- "<<title<<" ----"<<endl;
    cout<<" #  相关性  MMR得分  冗余度  惩罚    标题  [共同关键词]"<<endl;
    for(size_t i=0;i<r.size();i++)
    {
        vector<string> kw=sharedKeywords(idx.tfidf[q],idx.tfidf[r[i].id],3);
        string k;
        for(size_t j=0;j<kw.size();j++) k+=(j?" ":"")+kw[j];
        cout<<right<<setw(2)<<i+1<<fixed<<setprecision(4)<<setw(8)<<r[i].relevance<<setw(9)<<r[i].mmr
            <<setw(8)<<r[i].maxRed<<setw(8)<<r[i].penalty<<"  ["<<idx.labels[r[i].id]<<"] "<<idx.titles[r[i].id]
            <<"  ["<<k<<"]"<<endl;
    }
    cout<<"Average Relevance="<<averageRelevance(r)<<"  ILD="<<intraListDiversity(idx,r);
    if(isMMR) cout<<"  (λ="<<setprecision(2)<<lambda<<")";
    cout<<endl;
}

static int recommendCommand(int argc,char* argv[])
{
    if(argc<3)
    {
        cerr<<"用法：analyzer.exe recommend <文章id> [K=10] [L=50] [λ=0.7]"<<endl;
        return 1;
    }
    int id=atoi(argv[2]);
    int K=argc>3?atoi(argv[3]):10;
    int L=argc>4?atoi(argv[4]):50;
    double lambda=argc>5?atof(argv[5]):0.7;
    if(K<=0){ cerr<<"K 必须是正整数"<<endl; return 1; }
    if(L<K){ cout<<"（L="<<L<<" 小于 K，按 L=K="<<K<<" 处理）"<<endl; L=K; }
    if(lambda<0||lambda>1){ cerr<<"λ 必须在 [0,1] 内"<<endl; return 1; }
    ArticleStore store;
    if(!openLibrary(store)) return 1;
    int q=store.indexOf(id);
    if(q<0){ cerr<<"没有 id="<<id<<" 的文章（用 lib list 查看）"<<endl; return 1; }
    RecoIndex idx;
    buildIndexFromStore(store,idx);
    if(idx.docs[q].total==0){ cout<<"当前文章为空，无法推荐"<<endl; return 0; }
    cout<<"当前文章：["<<idx.labels[q]<<"] "<<idx.titles[q]<<"（库中共 "<<idx.docs.size()<<" 篇）"<<endl;
    vector<RecItem> base=recommendTopK(idx,q,K);
    fillRedundancy(idx,base,lambda);      // 只为显示：普通 Top-K 列表内部的冗余
    MMRStats st;
    vector<RecItem> mmr=recommendMMR(idx,q,K,L,lambda,&st);
    if((int)mmr.size()<K) cout<<"（可推荐的文章只有 "<<mmr.size()<<" 篇）"<<endl;
    printList(idx,q,"Baseline：TF-IDF + 余弦 Top-"+to_string(K)+"（冗余度为与前面各篇的最大相似度，仅供对比）",base,lambda,false);
    printList(idx,q,"MMR：Top-"+to_string(L)+" 候选 + MMR 重排序",mmr,lambda,true);
    cout<<"MMR 阶段相似度计算 "<<st.simCalls<<" 次"<<endl;
    return 0;
}

static int experimentCommand(int argc,char* argv[])
{
    ArticleStore store;
    if(!openLibrary(store)) return 1;
    RecoIndex idx;
    buildIndexFromStore(store,idx);
    ExperimentConfig cfg;
    if(argc>2) cfg.repeat=max(1,atoi(argv[2]));
    if(runRecommendationExperiments(idx,cfg)!=0) return 1;
    string note="Reuters-21578 (ApteMod) 400 篇子集，10 个主题各 40 篇；由 analyzer.exe experiment 计算";
    return exportWebData(idx,cfg,note)?0:1;
}

int main(int argc,char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); //防止中文输出乱码
#endif
    string mode=argc>1?argv[1]:"";
    if(mode=="bench")
    {
        runBenchmark();
        return 0;
    }
    if(mode=="test")
    {
        return runTests();
    }
    if(mode=="lib")
    {
        return libCommand(argc,argv);
    }
    if(mode=="recommend")
    {
        return recommendCommand(argc,argv);
    }
    if(mode=="experiment")
    {
        return experimentCommand(argc,argv);
    }
    // ===== 以下为原有交互演示，未改动 =====
    BiSortTree tree;
    AVLTree tree2;
    HashTable table;   // 模块1：和 tree/tree2 统计同一个文件

    AVLTree A;
    AVLTree B;
    // 第一个文件：展示 BST 和 AVL 的区别（词频、Top N 也用它）
    ifstream in("data/sorted.txt",ios::binary);   // 二进制读，原因见 readWords
    if(!in.is_open()){
        cerr<<"打不开文件"<<endl;
        return 1;
    }

    char c;
    string w;
    while(in.get(c))
    {
        if(isalpha((unsigned char)c))
        {
            char low=tolower((unsigned char)c);
            w+=low;
        }
        else if(!w.empty())
        {
            tree.InsertBST(w);
            tree2.InsertAVL(w);
            table.InsertHash(w);
            w.clear();
        }


    }
    if(!w.empty())
    {
        tree.InsertBST(w);
        tree2.InsertAVL(w);
        table.InsertHash(w);
        w.clear();
    }

    // 第二个文件：同样的分词方法，单词只插进 A
    ifstream inA("data/test1.txt",ios::binary);
    if(!inA.is_open()){
        cerr<<"打不开文件"<<endl;
        return 1;
    }
    while(inA.get(c))
    {
        if(isalpha((unsigned char)c))
        {
            char low=tolower((unsigned char)c);
            w+=low;
        }
        else if(!w.empty())
        {
            A.InsertAVL(w);
            w.clear();
        }
    }
    if(!w.empty())
    {
        A.InsertAVL(w);
        w.clear();
    }

    // 第三个文件：同样的分词方法，单词只插进 B
    ifstream in2("data/test2.txt",ios::binary);
    if(!in2.is_open()){
        cerr<<"打不开文件"<<endl;
        return 1;
    }
    while(in2.get(c))
    {
        if(isalpha((unsigned char)c))
        {
            char low=tolower((unsigned char)c);
            w+=low;
        }
        else if(!w.empty())
        {
            B.InsertAVL(w);
            w.clear();
        }
    }
    if(!w.empty())
    {
        B.InsertAVL(w);
        w.clear();
    }


    vector<StringCount> wordA;
    A.collectInOrder(wordA);
    vector<StringCount> wordB;
    B.collectInOrder(wordB);
    if(wordA.empty()||wordB.empty())
    {
        cout<<"有文件为空"<<endl;
    }
    cout<<"A和B的相似度是: "<<fixed << setprecision(4)<<cosineMerge(wordA,wordB)<<endl;

    vector<StringCount> words;
    tree2.collectInOrder(words);
    vector<StringCount>sorted=words;
    mergeSort(sorted,0,(int)sorted.size()-1);

    
    int total=0;
    cout<<"===== 全部词频（字母序）====="<<endl;
    for(size_t k=0;k<words.size();k++)
    {
        cout<<left<<setw(15)<<words[k].str<<words[k].num<<endl;
        total+=words[k].num;
    }
    cout<<"总词数："<<total<<"  不同单词数："<<tree2.sizeAVL()<<endl<<endl;

    
    int n=0;
    cout<<"请输入 N:";
    cin>>n;
    if(n<=0)
    {
        cout<<"N 必须是正整数"<<endl;
    }
    else
    {
        if(n>(int)sorted.size())
        {
            n=(int)sorted.size();  
        }
        cout<<"===== 高频词 Top "<<n<<" ====="<<endl;
        for(int k=0;k<n;k++)
        {
            cout<<right<<setw(3)<<k+1<<". "<<left<<setw(15)<<sorted[k].str<<sorted[k].num<<endl;
        }
    }
    cout<<endl;
    cout<<"不同BST单词数:"<<tree.sizeBST()<<endl;
    cout<<"不同AVL单词数:"<<tree2.sizeAVL()<<endl;
    cout<<"AVL树高:"<<tree2.heightAVL()<<endl;
    cout<<"BST树高:"<<tree.heightBST()<<endl;
    
    string a;
    cout<<"请输入要查找的对象："<<endl;
    cin>>a;
    cout<<"AVL查找: "<<tree2.SearchAVL(a)<<endl;
    cout<<"BST查找: "<<tree.SearchBST(a)<<endl;
    cout<<"Hash查找: "<<table.SearchHash(a)<<endl;

    // ===== 模块1：哈希表统计信息 + 三种结构一致性 =====
    cout<<endl<<"===== 哈希表（链地址法）====="<<endl;
    cout<<"不同Hash单词数:"<<table.sizeHash()<<"  桶数:"<<table.capacity()
        <<"  装填因子:"<<setprecision(4)<<table.loadFactor()
        <<"  非空桶:"<<table.nonEmptyBuckets()<<"  最长链:"<<table.maxChainLength()
        <<"  冲突数:"<<table.collisions()<<endl;
    vector<string> sortedWords;
    readWords("data/sorted.txt",sortedWords);
    cout<<"BST/AVL/Hash 统计结果一致: "<<(checkConsistency(sortedWords,10007)?"是":"否")<<endl;
    cout<<"（性能对比实验请运行: analyzer.exe bench）"<<endl<<endl;

    // ===== 模块2：原始词频 vs TF-IDF =====
    vector<Document> docs;
    if(!loadCorpus("data/corpus",docs))
    {
        cerr<<"打不开文档库 data/corpus/index.txt"<<endl;
        return 1;
    }
    HashTable df;
    buildDF(docs,df);
    int N=(int)docs.size();
    printSimilarityTable(docs,df);

    // ===== 模块3：Top K 相似文档检索 =====
    cout<<endl<<"===== Top K 相似文档检索（文档库共 "<<N<<" 篇）====="<<endl;
    string qpath;
    cout<<"请输入查询文档路径（如 data/corpus/dog.txt）：";
    cin>>qpath;
    Document query;
    if(!loadDocument(qpath,query))
    {
        cerr<<"打不开文件 "<<qpath<<endl;
        return 1;
    }
    int K=0;
    cout<<"请输入 K：";
    cin>>K;
    if(K<=0)
    {
        cout<<"K 必须是正整数"<<endl;
    }
    else if(query.total==0)
    {
        cout<<"查询文档为空，无法检索"<<endl;
    }
    else
    {
        int skipped=0;
        vector<DocScore> res=topK(query,docs,df,N,K,skipped);
        if(skipped>0)
        {
            cout<<"（跳过空文档 "<<skipped<<" 篇）"<<endl;
        }
        if(K>(int)res.size())
        {
            cout<<"（K 大于可比较的文档数，输出全部 "<<res.size()<<" 篇）"<<endl;
        }
        for(size_t i=0;i<res.size();i++)
        {
            cout<<right<<setw(3)<<i+1<<". "<<left<<setw(32)<<res[i].name
                <<fixed<<setprecision(4)<<res[i].score<<endl;
        }
    }
    return 0;
}
