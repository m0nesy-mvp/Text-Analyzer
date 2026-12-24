// 程序入口
// 编译：双击 build.bat
// 运行模式：
//   analyzer.exe                      数字菜单（词频、BST/AVL/哈希、相似度、检索、推荐）
//   analyzer.exe lib <子命令>         管理文章库：build / list / add / remove / update
//   analyzer.exe recommend <id> [K] [L] [λ]   给 id 号文章做推荐
#ifdef _WIN32
#include <windows.h>
#endif
#include "bst.h"
#include "avl.h"
#include "hash_table.h"
#include "merge_sort.h"
#include "similarity.h"
#include "recommendation.h"
#include "persistence.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdlib>
#include <cctype>

const string LIBRARY_PATH="data/reuters/library.txt";     // 程序自动生成，可以删
const string LIBRARY_SOURCE="data/reuters";

// 有存好的文章库就读，没有就从 data/reuters 建一份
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
    fillRedundancy(idx,base,lambda);
    MMRStats st;
    vector<RecItem> mmr=recommendMMR(idx,q,K,L,lambda,&st);
    if((int)mmr.size()<K) cout<<"（可推荐的文章只有 "<<mmr.size()<<" 篇）"<<endl;
    printList(idx,q,"Baseline：TF-IDF + 余弦 Top-"+to_string(K)+"（冗余度为与前面各篇的最大相似度，仅供对比）",base,lambda,false);
    printList(idx,q,"MMR：Top-"+to_string(L)+" 候选 + MMR 重排序",mmr,lambda,true);
    cout<<"MMR 阶段相似度计算 "<<st.simCalls<<" 次"<<endl;
    return 0;
}

// ---------- 菜单 ----------

// 提示并读一行；直接按回车就用默认值
static string askText(const string& tip,const string& def)
{
    cout<<tip<<"（直接回车 = "<<def<<"）：";
    string line;
    getline(cin,line);
    while(!line.empty()&&isspace((unsigned char)line.back())) line.pop_back();
    return line.empty()?def:line;
}

static int askNumber(const string& tip,int def)
{
    return atoi(askText(tip,to_string(def)).c_str());   // 输入的不是数字时得到 0
}

// 读一个文件并统计词频，失败时说明原因
static bool openDocument(const string& path,Document& doc)
{
    if(!loadDocument(path,doc))
    {
        cout<<"打不开文件 "<<path<<endl;
        return false;
    }
    if(doc.total==0)
    {
        cout<<"文件 "<<path<<" 里没有单词"<<endl;
        return false;
    }
    return true;
}

// 先显示原文，方便和结果对照；太长时只显示前 500 个字符
static void printText(const string& path)
{
    ifstream in(path,ios::binary);
    string text;
    char c;
    while(text.size()<500&&in.get(c))
    {
        if(c!='\r') text+=c;
    }
    while(!text.empty()&&isspace((unsigned char)text.back())) text.pop_back();
    cout<<"---- 原文 "<<path<<" ----"<<endl;
    cout<<text<<(in.get(c)&&text.size()>=500?"……":"")<<endl<<endl;
}

// 1. 分词 + 词频 + 高频词
static void menuWordCount()
{
    Document doc;
    if(!openDocument(askText("文本文件","data/samples/test1.txt"),doc)) return;
    printText(doc.name);
    cout<<"---- 全部词频（字母序）----"<<endl;
    for(size_t i=0;i<doc.counts.size();i++)
    {
        cout<<left<<setw(15)<<doc.counts[i].str<<doc.counts[i].num<<endl;
    }
    cout<<"总词数："<<doc.total<<"  不同单词数："<<doc.counts.size()<<endl<<endl;

    int n=askNumber("显示前几个高频词",5);
    if(n<=0){ cout<<"必须是正整数"<<endl; return; }
    vector<StringCount> sorted=doc.counts;
    mergeSort(sorted,0,(int)sorted.size()-1);
    if(n>(int)sorted.size()) n=(int)sorted.size();
    cout<<"---- 高频词 Top "<<n<<" ----"<<endl;
    for(int i=0;i<n;i++)
    {
        cout<<right<<setw(3)<<i+1<<". "<<left<<setw(15)<<sorted[i].str<<sorted[i].num<<endl;
    }
}

// 2. 同一个文件分别放进 BST、AVL、哈希表
static void menuStructures()
{
    vector<string> words;
    string path=askText("文本文件","data/samples/sorted.txt");
    if(!readWords(path,words)){ cout<<"打不开文件 "<<path<<endl; return; }
    if(words.empty()){ cout<<"文件里没有单词"<<endl; return; }
    printText(path);
    BiSortTree bst;
    AVLTree avl;
    HashTable table;
    for(size_t i=0;i<words.size();i++)
    {
        bst.InsertBST(words[i]);
        avl.InsertAVL(words[i]);
        table.InsertHash(words[i]);
    }
    cout<<"BST    不同单词数:"<<bst.sizeBST()<<"  树高:"<<bst.heightBST()<<endl;
    cout<<"AVL    不同单词数:"<<avl.sizeAVL()<<"  树高:"<<avl.heightAVL()<<endl;
    cout<<"哈希表 不同单词数:"<<table.sizeHash()<<"  桶数:"<<table.capacity()
        <<"  最长链:"<<table.maxChainLength()<<"  冲突数:"<<table.collisions()<<endl;
    cout<<"三种结构统计结果一致: "<<(checkConsistency(words,10007)?"是":"否")<<endl<<endl;

    vector<string> key=splitWords(askText("要查找的单词",words[0]));   // 顺便转小写
    if(key.size()!=1){ cout<<"请输入一个英文单词"<<endl; return; }
    cout<<"\""<<key[0]<<"\" 出现次数  BST:"<<bst.SearchBST(key[0])
        <<"  AVL:"<<avl.SearchAVL(key[0])<<"  哈希表:"<<table.SearchHash(key[0])<<endl;
}

// 3. 两个文本的相似度
static void menuSimilarity()
{
    Document A,B;
    if(!openDocument(askText("第一个文件","data/samples/test1.txt"),A)) return;
    if(!openDocument(askText("第二个文件","data/samples/test2.txt"),B)) return;
    printText(A.name);
    printText(B.name);
    cout<<"余弦相似度: "<<fixed<<setprecision(4)<<cosineMerge(A.counts,B.counts)
        <<"（1 表示词频比例完全相同，0 表示没有公共词）"<<endl;
}

// 4. 在 data/corpus 里找最相似的 K 篇
static void menuSearch()
{
    vector<Document> docs;
    if(!loadCorpus("data/corpus",docs))
    {
        cout<<"打不开文档库 data/corpus"<<endl;
        return;
    }
    HashTable df;
    buildDF(docs,df);
    int N=(int)docs.size();
    cout<<"---- 文档库 data/corpus ----"<<endl;
    for(int i=0;i<N;i++)
    {
        cout<<right<<setw(3)<<i+1<<". "<<left<<setw(32)<<docs[i].name<<docs[i].total<<" 词"<<endl;
    }

    // 输入编号就用库里的那一篇，否则当作文件路径
    string s=askText("查询文档的编号，或文件路径","8");
    int no=atoi(s.c_str());
    if(no>=1&&no<=N&&s==to_string(no)) s=docs[no-1].name;
    Document query;
    if(!openDocument(s,query)) return;
    cout<<"查询文档："<<query.name<<endl;
    int K=askNumber("找最相似的几篇",3);
    if(K<=0){ cout<<"必须是正整数"<<endl; return; }
    int skipped=0;
    vector<DocScore> res=topK(query,docs,df,N,K,skipped);
    cout<<"---- 最相似的 "<<res.size()<<" 篇（TF-IDF + 余弦 + 最小堆）----"<<endl;
    for(size_t i=0;i<res.size();i++)
    {
        cout<<right<<setw(3)<<i+1<<". "<<left<<setw(32)<<res[i].name
            <<fixed<<setprecision(4)<<res[i].score<<endl;
    }
}

// 5. 文章推荐：先选主题，再选文章
static void printSimple(const RecoIndex& idx,const string& title,const vector<RecItem>& r)
{
    cout<<endl<<"---- "<<title<<" ----"<<endl;
    cout<<"     相关性  重复度  标题"<<endl;
    for(size_t i=0;i<r.size();i++)
    {
        cout<<right<<setw(3)<<i+1<<". "<<fixed<<setprecision(4)<<r[i].relevance<<"  "<<r[i].maxRed
            <<"  ["<<idx.labels[r[i].id]<<"] "<<idx.titles[r[i].id]<<endl;
    }
}

static void menuRecommend()
{
    ArticleStore store;
    if(!openLibrary(store)) return;
    const vector<Article>& arts=store.articles();
    vector<string> topics;
    for(size_t i=0;i<arts.size();i++)
    {
        bool found=false;
        for(size_t j=0;j<topics.size();j++) if(topics[j]==arts[i].label) found=true;
        if(!found) topics.push_back(arts[i].label);
    }
    cout<<"文章库共 "<<arts.size()<<" 篇，主题："<<endl;
    for(size_t j=0;j<topics.size();j++) cout<<right<<setw(3)<<j+1<<". "<<topics[j]<<endl;
    int t=askNumber("选择主题",(int)topics.size());
    if(t<1||t>(int)topics.size()){ cout<<"没有这个主题"<<endl; return; }

    int first=-1;
    cout<<endl<<"编号  标题"<<endl;
    for(size_t i=0;i<arts.size();i++)
    {
        if(arts[i].label!=topics[t-1]) continue;
        if(first<0) first=arts[i].id;
        cout<<right<<setw(4)<<arts[i].id<<"  "<<arts[i].title<<endl;
    }
    // 演示用的默认文章：383 号 Murgold（gold 主题）
    int demo=store.indexOf(383);
    if(demo>=0&&arts[demo].label==topics[t-1]) first=383;
    int q=store.indexOf(askNumber("当前阅读的文章编号",first));
    if(q<0){ cout<<"没有这个编号的文章"<<endl; return; }
    int K=askNumber("推荐几篇",5);
    if(K<=0){ cout<<"必须是正整数"<<endl; return; }

    RecoIndex idx;
    buildIndexFromStore(store,idx);
    int L=K>50?K:50;
    vector<RecItem> base=recommendTopK(idx,q,K);
    fillRedundancy(idx,base,0.7);
    vector<RecItem> mmr=recommendMMR(idx,q,K,L,0.7);
    cout<<endl<<"当前文章：["<<idx.labels[q]<<"] "<<idx.titles[q]<<endl;
    printSimple(idx,"普通推荐：只看相关性",base);
    printSimple(idx,"MMR 推荐：相关，而且彼此不重复",mmr);
    cout<<endl<<"多样性："<<intraListDiversity(idx,base)<<" -> "<<intraListDiversity(idx,mmr)
        <<"    平均相关性："<<averageRelevance(base)<<" -> "<<averageRelevance(mmr)<<endl;
}

static int menu()
{
    while(true)
    {
        cout<<endl;
        cout<<"========== 文本分析系统 =========="<<endl;
        cout<<"  1. 分词与词频统计（高频词 Top N）"<<endl;
        cout<<"  2. 单词表对比：BST / AVL / 哈希表"<<endl;
        cout<<"  3. 比较两个文本的相似度"<<endl;
        cout<<"  4. 查找最相似的文档（TF-IDF）"<<endl;
        cout<<"  5. 文章推荐（Top-K 与 MMR）"<<endl;
        cout<<"  0. 退出"<<endl;
        cout<<"=================================="<<endl;
        cout<<"请输入数字：";
        string s;
        if(!getline(cin,s)) return 0;
        while(!s.empty()&&isspace((unsigned char)s.back())) s.pop_back();
        cout<<endl;
        if(s=="1") menuWordCount();
        else if(s=="2") menuStructures();
        else if(s=="3") menuSimilarity();
        else if(s=="4") menuSearch();
        else if(s=="5") menuRecommend();
        else if(s=="0") return 0;
        else { cout<<"没有这个选项，请输入 0~5"<<endl; continue; }
        cout<<endl<<"按回车返回菜单……";
        if(!getline(cin,s)) return 0;
    }
}

int main(int argc,char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); //防止中文输出乱码
#endif
    string mode=argc>1?argv[1]:"";
    if(mode=="lib")
    {
        return libCommand(argc,argv);
    }
    if(mode=="recommend")
    {
        return recommendCommand(argc,argv);
    }
    return menu();
}
