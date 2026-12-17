#include "benchmark.h"
#include "bst.h"
#include "avl.h"
#include "hash_table.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <chrono>
#include <random>
#include <algorithm>

// 一致性校验：同一批单词分别插入 BST、AVL、哈希表，比较三者的统计结果。
// 做法：拿 AVL 中序得到的(单词,频次)表，逐个去 BST 和哈希表里查频次，必须相等；
// 再加上三者"不同单词数"相等，就能说明三张表完全一样（键集合相同、每个键频次相同）。
bool checkConsistency(const vector<string>& words,int cap)
{
    BiSortTree bst;
    AVLTree avl;
    HashTable ht(cap);
    for(size_t i=0;i<words.size();i++)
    {
        bst.InsertBST(words[i]);
        avl.InsertAVL(words[i]);
        ht.InsertHash(words[i]);
    }
    if(bst.sizeBST()!=avl.sizeAVL()||ht.sizeHash()!=avl.sizeAVL())
    {
        return false;
    }
    vector<StringCount> list;
    avl.collectInOrder(list);
    for(size_t i=0;i<list.size();i++)
    {
        if(bst.SearchBST(list[i].str)!=list[i].num||ht.SearchHash(list[i].str)!=list[i].num)
        {
            return false;
        }
    }
    return true;
}

// ===================================================================
//  性能实验：BST / AVL / 哈希表
// ===================================================================
// 公平性：
//  1. 三种结构用同一个文本文件、同一个 readWords 分词，分词结果放进 vector<string>；
//     读文件和分词在计时之外完成。
//  2. 只计"插入全部单词"(构建时间)和"把每个单词查一遍"(查找时间)。
//  3. 每组重复 REPEAT 次，每次都新建一个结构，取中位数；delete 释放内存不计时。
//  4. 查找结果累加成 checksum 并输出：防止 -O2 把查找整段优化掉，也顺便校验三种结构查到的频次一样。

const int REPEAT=5;

// 把编号 id 变成固定 len 位的纯字母单词（26 进制，a 表示 0）：0->aaaaa, 1->aaaab, 26->aaaba ...
// 编号越大字母序越靠后，所以按编号顺序输出就是"有序输入"。
string makeWord(int id,int len)
{
    string s(len,'a');
    for(int i=len-1;i>=0;i--)
    {
        s[i]=(char)('a'+id%26);
        id/=26;
    }
    return s;
}

// 生成实验文本：d 个不同单词，每个出现 rep 次。
// sorted=true：按字母序排列（a a b b c c ...）；sorted=false：用固定种子 42 打乱（每次运行都一样，可复现）。
bool writeBenchFile(const string& path,int d,int rep,bool sorted)
{
    vector<string> words;
    for(int i=0;i<d;i++)
    {
        for(int r=0;r<rep;r++)
        {
            words.push_back(makeWord(i,5));
        }
    }
    if(!sorted)
    {
        mt19937 rng(42);
        for(int i=(int)words.size()-1;i>0;i--)   // Fisher-Yates 洗牌
        {
            int j=(int)(rng()%(unsigned)(i+1));
            swap(words[i],words[j]);
        }
    }
    ofstream out(path);
    if(!out.is_open())
    {
        return false;
    }
    for(size_t i=0;i<words.size();i++)
    {
        out<<words[i]<<(i%15==14?'\n':' ');
    }
    return true;
}

double msBetween(chrono::steady_clock::time_point t0,chrono::steady_clock::time_point t1)
{
    return chrono::duration<double,milli>(t1-t0).count();
}

double median(vector<double> v)
{
    sort(v.begin(),v.end());
    return v[v.size()/2];
}

struct BenchResult{
    double buildMs=0;
    double searchMs=0;
    int height=0;          // 树高，哈希表填 0
    long long checksum=0;  // 查找结果之和
};

BenchResult benchBST(const vector<string>& words)
{
    BenchResult res;
    vector<double> b,s;
    for(int r=0;r<REPEAT;r++)
    {
        BiSortTree* t=new BiSortTree;
        auto t0=chrono::steady_clock::now();
        for(size_t i=0;i<words.size();i++) t->InsertBST(words[i]);
        auto t1=chrono::steady_clock::now();
        long long sum=0;
        for(size_t i=0;i<words.size();i++) sum+=t->SearchBST(words[i]);
        auto t2=chrono::steady_clock::now();
        b.push_back(msBetween(t0,t1));
        s.push_back(msBetween(t1,t2));
        res.height=t->heightBST();
        res.checksum=sum;
        delete t;
    }
    res.buildMs=median(b);
    res.searchMs=median(s);
    return res;
}

BenchResult benchAVL(const vector<string>& words)
{
    BenchResult res;
    vector<double> b,s;
    for(int r=0;r<REPEAT;r++)
    {
        AVLTree* t=new AVLTree;
        auto t0=chrono::steady_clock::now();
        for(size_t i=0;i<words.size();i++) t->InsertAVL(words[i]);
        auto t1=chrono::steady_clock::now();
        long long sum=0;
        for(size_t i=0;i<words.size();i++) sum+=t->SearchAVL(words[i]);
        auto t2=chrono::steady_clock::now();
        b.push_back(msBetween(t0,t1));
        s.push_back(msBetween(t1,t2));
        res.height=t->heightAVL();
        res.checksum=sum;
        delete t;
    }
    res.buildMs=median(b);
    res.searchMs=median(s);
    return res;
}

// 额外把最后一次的哈希表统计信息写进 lf/nonEmpty/maxChain/coll
BenchResult benchHash(const vector<string>& words,int cap,double& lf,int& nonEmpty,int& maxChain,int& coll)
{
    BenchResult res;
    vector<double> b,s;
    for(int r=0;r<REPEAT;r++)
    {
        HashTable* t=new HashTable(cap);
        auto t0=chrono::steady_clock::now();
        for(size_t i=0;i<words.size();i++) t->InsertHash(words[i]);
        auto t1=chrono::steady_clock::now();
        long long sum=0;
        for(size_t i=0;i<words.size();i++) sum+=t->SearchHash(words[i]);
        auto t2=chrono::steady_clock::now();
        b.push_back(msBetween(t0,t1));
        s.push_back(msBetween(t1,t2));
        res.checksum=sum;
        lf=t->loadFactor();
        nonEmpty=t->nonEmptyBuckets();
        maxChain=t->maxChainLength();
        coll=t->collisions();
        delete t;
    }
    res.buildMs=median(b);
    res.searchMs=median(s);
    return res;
}

void runBenchmark()
{
    cout<<"===== 性能实验：BST / AVL / 哈希表 ====="<<endl;
    cout<<"每组重复 "<<REPEAT<<" 次取中位数；计时不含读文件和分词；每个不同单词出现 2 次；哈希表桶数 10007"<<endl;
    cout<<"有序输入只测到 5000 个不同单词：BST 退化成链表后递归深度等于单词数，再大会爆栈（Windows 默认栈 1MB）"<<endl<<endl;

    struct Case{ int d; bool sorted; };
    vector<Case> cases={{1000,true},{2000,true},{5000,true},
                        {1000,false},{2000,false},{5000,false},{10000,false},{50000,false},{100000,false}};

    cout<<"输入  不同词数  总词数  结构      构建(ms)    查找(ms)    树高  结果一致"<<endl;
    cout<<fixed<<setprecision(3);
    for(size_t c=0;c<cases.size();c++)
    {
        string path=string("data/bench_")+(cases[c].sorted?"sorted_":"random_")+to_string(cases[c].d)+".txt";
        if(!writeBenchFile(path,cases[c].d,2,cases[c].sorted))
        {
            cerr<<"无法写入 "<<path<<endl;
            return;
        }
        vector<string> words;
        readWords(path,words);   // 和正式程序同一个分词函数，不计时

        BenchResult rb=benchBST(words);
        BenchResult ra=benchAVL(words);
        double lf; int ne,mc,co;
        BenchResult rh=benchHash(words,10007,lf,ne,mc,co);
        bool same=(rb.checksum==ra.checksum&&ra.checksum==rh.checksum&&checkConsistency(words,10007));

        string type=cases[c].sorted?"有序":"随机";
        BenchResult* rs[3]={&rb,&ra,&rh};
        string names[3]={"BST","AVL","Hash"};
        for(int k=0;k<3;k++)
        {
            cout<<type<<"  "<<left<<setw(10)<<cases[c].d<<setw(8)<<words.size()<<setw(6)<<names[k]
                <<right<<setw(12)<<rs[k]->buildMs<<setw(12)<<rs[k]->searchMs;
            if(k<2) cout<<setw(8)<<rs[k]->height;
            else cout<<setw(8)<<"-";
            cout<<"  "<<(same?"是":"否")<<endl;
        }
        cout<<"  哈希表：装填因子 "<<setprecision(3)<<lf<<"，非空桶 "<<ne<<"，最长链 "<<mc<<"，冲突数 "<<co<<endl;
    }

    // 桶数实验：同一份 100000 个不同单词的随机数据，只改变哈希表桶数，看装填因子对速度的影响
    cout<<endl<<"===== 哈希表桶数实验（随机输入，100000 个不同单词）====="<<endl;
    vector<string> words;
    readWords("data/bench_random_100000.txt",words);
    int caps[4]={1009,10007,100003,200003};
    cout<<"    桶数  装填因子    非空桶  最长链    冲突数    构建(ms)    查找(ms)"<<endl;
    for(int k=0;k<4;k++)
    {
        double lf; int ne,mc,co;
        BenchResult rh=benchHash(words,caps[k],lf,ne,mc,co);
        cout<<setw(8)<<caps[k]<<setw(10)<<lf<<setw(9)<<ne<<setw(8)<<mc<<setw(9)<<co
            <<setw(12)<<rh.buildMs<<setw(12)<<rh.searchMs<<endl;
    }
}
