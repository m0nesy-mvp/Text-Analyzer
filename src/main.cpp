#include<iostream>
#include<fstream>
#include<string>
#include<cctype>
#include <windows.h>
#include <vector>
#include <iomanip>
#include<cmath>
#include <chrono>
#include <random>
#include <algorithm>
#include <filesystem>
#include <sstream>
#include <cstdio>
using namespace std;

struct StringCount{
    string str; //单词
    int num=0;    //次数
};
class BiSortTree
{
    private:
    struct BiNode{
        StringCount data;
        BiNode *lchild=nullptr;
        BiNode *rchild=nullptr;
    };
    public:
    BiSortTree()
    {
        root=nullptr;
    }
    ~BiSortTree()
    {
        Release(root);
    }
    void InsertBST(const string& x)
    {
        root=InsertBST(root,x);
    }
    BiSortTree(const BiSortTree&) = delete;
    BiSortTree& operator=(const BiSortTree&) = delete;
    int SearchBST(const string& k)const
    {
        return SearchBST(root,k);
    }
    int sizeBST()const
    {
        return sizeBST(root);
    }
    int heightBST()const
    {
        return heightBST(root);
    }
    void printInOrder()const
    {
        printInOrder(root);
    }
    private:
    BiNode *InsertBST(BiNode*bt,const string& x);
    int SearchBST(const BiNode*bt,const string& k)const;
    void Release(BiNode*bt);
    int heightBST(const BiNode*bt)const;
    int sizeBST(const BiNode*bt)const;
    void printInOrder(const BiNode* bt)const;
    BiNode*root;
  
};
BiSortTree::BiNode* BiSortTree::InsertBST(BiNode *bt,const string&x)
{
    if(bt==nullptr)
    {
        BiNode* s=new BiNode;
        s->data.str=x;
        s->data.num=1;
        bt=s;
        return bt;
    }
    else if(bt->data.str>x)
    {
        bt->lchild=InsertBST(bt->lchild,x);
    }
    else if(bt->data.str<x)
    {
        bt->rchild=InsertBST(bt->rchild,x);
    }
    else
    {
        bt->data.num++;
    }
    return bt;
}

void BiSortTree::Release(BiNode* bt)
{
    if(bt==nullptr)
    {
        return;
    }
    else{
    Release(bt->lchild);
    Release(bt->rchild);
    delete bt;
    }
}

void BiSortTree::printInOrder(const BiNode* bt)const
{
    if(bt==nullptr)
    {
        return;
    }
    else{
        printInOrder(bt->lchild);
        cout<<bt->data.str<<" "<<bt->data.num<<endl;
        printInOrder(bt->rchild);
    }
}

int BiSortTree::SearchBST(const BiNode*bt,const string& k)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else
    {
    if(bt->data.str>k)
    {
       return SearchBST(bt->lchild,k);
    }
    else if(bt->data.str<k)
    {
       return SearchBST(bt->rchild,k);
    }   
    else
    return bt->data.num;
    }
}

int BiSortTree::heightBST(const BiNode*bt)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else{
        int lh=heightBST(bt->lchild);
        int rh=heightBST(bt->rchild);
        return (lh>rh)?(lh+1):(rh+1);
    }
}

int BiSortTree::sizeBST(const BiNode*bt)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else{
        int lz=sizeBST(bt->lchild);
        int rz=sizeBST(bt->rchild);
        return lz+rz+1;
    }
}


class AVLTree
{
    private:
    struct BiNode{
        StringCount data;
        BiNode *lchild=nullptr;
        BiNode *rchild=nullptr;
        int height=1;
    };
    public:
    AVLTree()
    {
        root=nullptr;
    }
    ~AVLTree()
    {
        Release(root);
    }
    void InsertAVL(const string& x)
    {
        root=InsertAVL(root,x);
    }
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    int SearchAVL(const string& k)const
    {
        return SearchAVL(root,k);
    }
    int sizeAVL()const
    {
        return sizeAVL(root);
    }
    int heightAVL()const
    {
        return heightAVL(root);
    }
    void printInOrder()const
    {
        printInOrder(root);
    }
    void collectInOrder(vector<StringCount>& out)const
    {
        collectInOrder(root,out);
    }
    private:
    BiNode *InsertAVL(BiNode*bt,const string& x);
    int SearchAVL(const BiNode*bt,const string& k)const;
    void Release(BiNode*bt);
    int heightAVL(const BiNode*bt)const;
    int sizeAVL(const BiNode*bt)const;
    void printInOrder(const BiNode* bt)const;
    void collectInOrder(const BiNode* bt,vector<StringCount>& out)const;
    BiNode* adjustAVL(BiNode* bt);
    int getHeight(const BiNode* p)const;
    int getBF(BiNode* bt);
    BiNode* rotateRight(BiNode* bt);
    BiNode* rotateLeft(BiNode* bt);
    BiNode*root;
  
};
AVLTree::BiNode* AVLTree::InsertAVL(BiNode *bt,const string&x)
{
    if(bt==nullptr)
    {
        BiNode* s=new BiNode;
        s->data.str=x;
        s->data.num=1;
        bt=s;
        return bt;
    }
    else if(bt->data.str>x)
    {
        bt->lchild=InsertAVL(bt->lchild,x);
    }
    else if(bt->data.str<x)
    {
        bt->rchild=InsertAVL(bt->rchild,x);
    }
    else
    {
        bt->data.num++;
    }   
    return adjustAVL(bt);
}

int AVLTree::getHeight(const BiNode* p)const
{
    if(p==nullptr)
    {
        return 0;
    }
    return p->height;
}

AVLTree::BiNode* AVLTree::adjustAVL(BiNode* bt)
{
    int lheight=getHeight(bt->lchild);
    int rheight=getHeight(bt->rchild);
    bt->height=lheight>rheight?lheight+1:rheight+1;
    if(getBF(bt)>1)
    {
        if(getBF(bt->lchild)>=0)
        {
           return rotateRight(bt);
        }
        else if(getBF(bt->lchild)<0)
        {
            bt->lchild=rotateLeft(bt->lchild);
            return rotateRight(bt);
        }
    }
    else if(getBF(bt)<-1)
    {
        if(getBF(bt->rchild)>0)
        {
            bt->rchild=rotateRight(bt->rchild);
            return rotateLeft(bt);
        }
        else if(getBF(bt->rchild)<=0)
        {
            return rotateLeft(bt);
        }
    }
    return bt;
}

AVLTree::BiNode* AVLTree::rotateRight(BiNode* bt)
{
     BiNode* temp=bt->lchild;
           bt->lchild=temp->rchild;
           temp->rchild=bt;
           int lheight=getHeight(bt->lchild);
           int rheight=getHeight(bt->rchild);
           bt->height=lheight>rheight?lheight+1:rheight+1;
           int tlheight=getHeight(temp->lchild);
           int trheight=getHeight(temp->rchild);
           temp->height=tlheight>trheight?tlheight+1:trheight+1;
           return temp;
}

AVLTree::BiNode* AVLTree::rotateLeft(BiNode* bt)
{
    BiNode* temp=bt->rchild;
    bt->rchild=temp->lchild;
    temp->lchild=bt;
    int lheight=getHeight(bt->lchild);
    int rheight=getHeight(bt->rchild);
    bt->height=lheight>rheight?lheight+1:rheight+1;
    int tlheight=getHeight(temp->lchild);
    int trheight=getHeight(temp->rchild);
    temp->height=tlheight>trheight?tlheight+1:trheight+1;
    return temp;

}
int AVLTree::getBF(BiNode* bt)
{
    return getHeight(bt->lchild)-getHeight(bt->rchild);
}


void AVLTree::Release(BiNode* bt)
{
    if(bt==nullptr)
    {
        return;
    }
    else{
    Release(bt->lchild);
    Release(bt->rchild);
    delete bt;
    }
}

void AVLTree::collectInOrder(const BiNode* bt,vector<StringCount>& out)const
{
     if(bt==nullptr)
    {
        return;
    }
    collectInOrder(bt->lchild,out);
    out.push_back(bt->data);
    collectInOrder(bt->rchild,out);
}
bool before(const StringCount& a, const StringCount& b)
{
    return a.num>b.num;
}
void merge(vector<StringCount>& v, int l, int mid, int r)
{
    vector<StringCount> tmp;
    int i=l;
    int j=mid+1;
    while(i<=mid&&j<=r)
    {
        if(before(v[j],v[i]))
        {
            tmp.push_back(v[j]);
            j++;
        }
        else{
            tmp.push_back(v[i]);
            i++;
        }
    }

    while(i<=mid)
    {
        tmp.push_back(v[i]);
        i++;
    }

    while(j<=r)
    {
        tmp.push_back(v[j]);
        j++;
    }

    for(size_t k=0;k<tmp.size();k++)
    {
        v[l+k]=tmp[k];
    }
}
void mergeSort(vector<StringCount>& v, int l, int r)
{
        if(l>=r)
        {
            return;
        }
        int mid=(l+r)/2;
        mergeSort(v,l,mid);
        mergeSort(v,mid+1,r);
        merge(v,l,mid,r);
}
void AVLTree::printInOrder(const BiNode* bt)const
{
    if(bt==nullptr)
    {
        return;
    }
    else{
        printInOrder(bt->lchild);
        cout<<bt->data.str<<" "<<bt->data.num<<endl;
        printInOrder(bt->rchild);
    }
}

int AVLTree::SearchAVL(const BiNode*bt,const string& k)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else
    {
    if(bt->data.str>k)
    {
       return SearchAVL(bt->lchild,k);
    }
    else if(bt->data.str<k)
    {
       return SearchAVL(bt->rchild,k);
    }   
    else
    return bt->data.num;
    }
}

int AVLTree::heightAVL(const BiNode*bt)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else{
        int lh=heightAVL(bt->lchild);
        int rh=heightAVL(bt->rchild);
        return (lh>rh)?(lh+1):(rh+1);
    }
}

int AVLTree::sizeAVL(const BiNode*bt)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else{
        int lz=sizeAVL(bt->lchild);
        int rz=sizeAVL(bt->rchild);
        return lz+rz+1;
    }
}

// ===================================================================
//  公共工具：分词
// ===================================================================

// 读文件并分词，规则和 main 里原来的 get 循环完全一样：
// 连续的英文字母组成一个单词，统一转小写，其它字符都当分隔符。
// 单词按出现顺序放进 out。打不开文件返回 false。
// 用二进制方式打开（ios::binary）：Windows 的文本模式会把 0x1A(Ctrl+Z) 当成文件结束，
// 后面的内容就读不到了；二进制方式按原始字节读，0x1A 只是一个普通的非字母分隔符。
bool readWords(const string& path, vector<string>& out)
{
    ifstream in(path,ios::binary);
    if(!in.is_open())
    {
        return false;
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
            out.push_back(w);
            w.clear();
        }
    }
    if(!w.empty())   // 文件末尾没有分隔符时，最后一个单词也要收进来
    {
        out.push_back(w);
    }
    return true;
}

// ===================================================================
//  模块 1：哈希表（链地址法）
// ===================================================================
// 结构：table 是"桶"数组，每个桶是一条单链表的头指针。
// 插入/查找：先用哈希函数算出桶号，再在这个桶的链表里逐个比较字符串。
// 冲突：不同单词算出同一个桶号时，都挂在同一条链表上（链地址法）。
// 装填因子 α = 不同单词数 / 桶数，也就是平均链长；期望查找时间 O(1+α)。
class HashTable
{
    private:
    struct HashNode{
        StringCount data;
        HashNode *next=nullptr;
    };
    public:
    explicit HashTable(int cap=10007);   // 桶数默认取质数 10007，取质数取模后分布更均匀
    ~HashTable();
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    void InsertHash(const string& x);       // 有就 num++，没有就新建节点，num=1
    int SearchHash(const string& k)const;   // 返回频次，没有返回 0（和 SearchBST/SearchAVL 一致）
    int sizeHash()const
    {
        return count;
    }
    int capacity()const
    {
        return (int)table.size();
    }
    double loadFactor()const
    {
        return (double)count/table.size();
    }
    int nonEmptyBuckets()const;   // 至少挂了一个节点的桶数
    int maxChainLength()const;    // 最长的一条链有几个节点
    int collisions()const         // 冲突数 = 不同单词数 - 非空桶数（每个桶第一个词不算冲突）
    {
        return count-nonEmptyBuckets();
    }
    private:
    unsigned long hashCode(const string& s)const;
    vector<HashNode*> table;
    int count;   // 不同单词数
};

HashTable::HashTable(int cap)
{
    if(cap<1)
    {
        cap=1;
    }
    table.assign(cap,nullptr);   // cap 个桶，全部是空链表
    count=0;
}

HashTable::~HashTable()
{
    // 逐个桶释放链表：先记下 next，再 delete 当前节点
    for(size_t i=0;i<table.size();i++)
    {
        HashNode* p=table[i];
        while(p!=nullptr)
        {
            HashNode* nxt=p->next;
            delete p;
            p=nxt;
        }
        table[i]=nullptr;
    }
}

// djb2 哈希函数：h = h*33 + c。unsigned long 溢出会自动回绕（无符号溢出是有定义的），不算错。
// 最后对桶数取模，得到 0 ~ cap-1 的桶号。
unsigned long HashTable::hashCode(const string& s)const
{
    unsigned long h=5381;
    for(size_t i=0;i<s.size();i++)
    {
        h=h*33+(unsigned char)s[i];
    }
    return h%table.size();
}

void HashTable::InsertHash(const string& x)
{
    unsigned long idx=hashCode(x);
    HashNode* p=table[idx];
    while(p!=nullptr)          // 先在这条链里找
    {
        if(p->data.str==x)
        {
            p->data.num++;     // 找到：频次 +1
            return;
        }
        p=p->next;
    }
    HashNode* s=new HashNode;  // 没找到：新节点插到链表头，O(1)
    s->data.str=x;
    s->data.num=1;
    s->next=table[idx];
    table[idx]=s;
    count++;
}

int HashTable::SearchHash(const string& k)const
{
    unsigned long idx=hashCode(k);
    HashNode* p=table[idx];
    while(p!=nullptr)
    {
        if(p->data.str==k)
        {
            return p->data.num;
        }
        p=p->next;
    }
    return 0;
}

int HashTable::nonEmptyBuckets()const
{
    int cnt=0;
    for(size_t i=0;i<table.size();i++)
    {
        if(table[i]!=nullptr)
        {
            cnt++;
        }
    }
    return cnt;
}

int HashTable::maxChainLength()const
{
    int best=0;
    for(size_t i=0;i<table.size();i++)
    {
        int len=0;
        for(HashNode* p=table[i];p!=nullptr;p=p->next)
        {
            len++;
        }
        if(len>best)
        {
            best=len;
        }
    }
    return best;
}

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

// ===================================================================
//  模块 2：余弦相似度（双指针）与 TF-IDF
// ===================================================================

// 带权重的单词。原始词频相似度时 weight=次数；TF-IDF 相似度时 weight=TF×IDF。
struct WordWeight{
    string str;
    double weight=0;
};

// 余弦相似度核心（原来 cosineMerge 的双指针算法，改成对 double 权重计算，供两种算法共用）。
// 前提：A、B 都按单词字母序排好（AVL 中序遍历的结果天然有序）。
// 双指针：两边单词相同 -> 权重相乘加进点积，两个指针都前进；不同 -> 字母序小的那边前进。
// 时间 O(n+m)。任一向量为空或模长为 0 时返回 0，避免除 0 得到 nan。
double cosineWeight(const vector<WordWeight>& A,const vector<WordWeight>& B)
{
    size_t i=0,j=0;
    double sumA=0,sumB=0;
    double dot=0;
    while(i<A.size()&&j<B.size())
    {
        if(A[i].str==B[j].str)
        {
            dot+=A[i].weight*B[j].weight;
            i++;
            j++;
        }
        else if(A[i].str<B[j].str)
        {
            i++;
        }
        else
            j++;
    }
    for(i=0;i<A.size();i++)       // 模长要用全部单词，不能只算公共部分
    {
        sumA+=A[i].weight*A[i].weight;
    }
    for(j=0;j<B.size();j++)
    {
        sumB+=B[j].weight*B[j].weight;
    }
    if(sumA==0||sumB==0)
    {
        return 0;
    }
    return dot/(sqrt(sumA)*sqrt(sumB));
}

// 原始词频向量：weight 直接取出现次数
vector<WordWeight> countsToWeights(const vector<StringCount>& v)
{
    vector<WordWeight> w(v.size());
    for(size_t i=0;i<v.size();i++)
    {
        w[i].str=v[i].str;
        w[i].weight=v[i].num;
    }
    return w;
}

// 原始词频余弦相似度（第 8 步的函数，接口不变，内部改为调用共用的 cosineWeight）。
// 计算函数只负责算，不往屏幕打印；"有文件为空"的提示由调用它的 main 输出。
double cosineMerge(const vector<StringCount>& A,const vector<StringCount>& B)
{
    if(A.size()==0||B.size()==0)
    {
        return 0;
    }
    return cosineWeight(countsToWeights(A),countsToWeights(B));
}

// 文档：名字（路径）、字母序的(单词,频次)表、总词数
struct Document{
    string name;
    vector<StringCount> counts;
    int total=0;
};

// 一批单词 -> 字母序词频表：复用 AVLTree 统计，再中序收集
void countWords(const vector<string>& words,vector<StringCount>& out)
{
    AVLTree t;
    for(size_t i=0;i<words.size();i++)
    {
        t.InsertAVL(words[i]);
    }
    t.collectInOrder(out);
}

bool loadDocument(const string& path,Document& doc)
{
    vector<string> words;
    if(!readWords(path,words))
    {
        return false;
    }
    doc.name=path;
    doc.counts.clear();
    countWords(words,doc.counts);
    doc.total=(int)words.size();
    return true;
}

// 读文档库：data/corpus/index.txt 每行一个文件名，按这个顺序读入
bool loadCorpus(const string& dir,vector<Document>& docs)
{
    ifstream idx(dir+"/index.txt");
    if(!idx.is_open())
    {
        return false;
    }
    string name;
    while(idx>>name)
    {
        Document d;
        if(!loadDocument(dir+"/"+name,d))
        {
            cerr<<"打不开文件 "<<dir+"/"+name<<endl;
            return false;
        }
        docs.push_back(d);
    }
    return true;
}

// DF 表：复用哈希表。每篇文档的词频表里每个单词只出现一次，
// 所以对每篇文档把它的每个"不同单词"插入一次，哈希表里的 num 就是"有多少篇文档含这个词"。
void buildDF(const vector<Document>& docs,HashTable& df)
{
    for(size_t d=0;d<docs.size();d++)
    {
        for(size_t i=0;i<docs[d].counts.size();i++)
        {
            df.InsertHash(docs[d].counts[i].str);
        }
    }
}

// 平滑 IDF：ln((N+1)/(DF+1)) + 1
// +1 平滑：查询里出现文档库没有的词时 DF=0 也不会除 0；末尾 +1：所有文档都有的词 IDF=1 而不是 0。
double idf(int N,int dfValue)
{
    return log((N+1.0)/(dfValue+1.0))+1.0;
}

// 词频表 -> TF-IDF 向量。TF = 次数/总词数；权重 = TF × IDF。
// 顺序不变（仍是字母序），所以可以直接交给 cosineWeight 的双指针。
vector<WordWeight> toTfIdf(const Document& doc,const HashTable& df,int N)
{
    vector<WordWeight> w(doc.counts.size());
    for(size_t i=0;i<doc.counts.size();i++)
    {
        double tf=(double)doc.counts[i].num/doc.total;
        w[i].str=doc.counts[i].str;
        w[i].weight=tf*idf(N,df.SearchHash(doc.counts[i].str));
    }
    return w;
}

// 原始词频余弦 vs TF-IDF 余弦 对照表：挑几组有代表性的文档对
// （setw 按字节数对齐，中文占 3 字节，所以表头用手工对齐的字符串）
void printSimilarityTable(const vector<Document>& docs,const HashTable& df)
{
    int N=(int)docs.size();
    string pairs[7][3]={
        {"cat1.txt","cat1_copy.txt","相同文本"},
        {"cat1.txt","cat2.txt","同一主题（猫）"},
        {"dog.txt","dog2.txt","同一主题（狗）"},
        {"avl.txt","bst.txt","相关主题（树）"},
        {"common.txt","dog.txt","只有常见词"},
        {"cat1.txt","cooking.txt","不同主题"},
        {"cat1.txt","unique.txt","没有公共词"}};
    cout<<"===== 原始词频 vs TF-IDF 余弦相似度（文档库 N="<<N<<"）====="<<endl;
    cout<<"文档对                        原始词频    TF-IDF  说明"<<endl;
    cout<<fixed<<setprecision(4);
    for(int k=0;k<7;k++)
    {
        int a=-1,b=-1;
        for(size_t d=0;d<docs.size();d++)
        {
            if(docs[d].name=="data/corpus/"+pairs[k][0]) a=(int)d;
            if(docs[d].name=="data/corpus/"+pairs[k][1]) b=(int)d;
        }
        if(a<0||b<0)
        {
            continue;   // 文档库里没有这两篇就跳过
        }
        double raw=cosineWeight(countsToWeights(docs[a].counts),countsToWeights(docs[b].counts));
        double ti=cosineWeight(toTfIdf(docs[a],df,N),toTfIdf(docs[b],df,N));
        cout<<left<<setw(28)<<pairs[k][0]+" - "+pairs[k][1]<<right<<setw(10)<<raw<<setw(10)<<ti<<"  "<<pairs[k][2]<<endl;
    }
}

// 判断两个路径是不是同一个文件。
// 不能只比字符串："data/corpus/dog.txt" 和 "./data/corpus/dog.txt" 写法不同，却是同一个文件。
// filesystem::equivalent 比较的是文件本身（操作系统里的文件身份），写法不同也能认出来。
// 文件不存在时（比如测试里用字符串临时造的文档）退回到比较字符串。
bool sameFile(const string& a,const string& b)
{
    error_code ec;
    bool same=filesystem::equivalent(a,b,ec);
    if(ec)
    {
        return a==b;
    }
    return same;
}

// ===================================================================
//  模块 3：最小堆 + Top K 检索
// ===================================================================

struct DocScore{
    string name;
    double score=0;
};

// a 是否比 b "差"：相似度更低算差；相似度相同时，名字字典序更大的算差。
// 这样相似度相同的文档也有确定的先后顺序（名字小的排前面），结果可复现。
bool worse(const DocScore& a,const DocScore& b)
{
    if(a.score!=b.score)
    {
        return a.score<b.score;
    }
    return a.name>b.name;
}

// 最小堆：用 vector 存一棵完全二叉树，下标 i 的孩子是 2i+1、2i+2，父亲是 (i-1)/2。
// 堆序：每个父节点都不比孩子"好"，所以堆顶 heap[0] 是当前最差的那篇。
class MinHeap
{
    public:
    bool empty()const
    {
        return heap.empty();
    }
    int size()const
    {
        return (int)heap.size();
    }
    const DocScore& Top()const   // 调用前保证非空
    {
        return heap[0];
    }
    void Push(const DocScore& x);   // O(log K)
    void Pop();                     // O(log K)，调用前保证非空
    private:
    void siftUp(int i);
    void siftDown(int i);
    vector<DocScore> heap;
};

// 插入：先放到末尾，再向上调整
void MinHeap::Push(const DocScore& x)
{
    heap.push_back(x);
    siftUp((int)heap.size()-1);
}

// 删除堆顶：用最后一个元素覆盖堆顶，删掉末尾，再从堆顶向下调整
void MinHeap::Pop()
{
    heap[0]=heap.back();
    heap.pop_back();
    if(!heap.empty())
    {
        siftDown(0);
    }
}

// 向上调整：只要比父亲更差，就和父亲交换，直到到根或不再比父亲差
void MinHeap::siftUp(int i)
{
    while(i>0)
    {
        int parent=(i-1)/2;
        if(worse(heap[i],heap[parent]))
        {
            swap(heap[i],heap[parent]);
            i=parent;
        }
        else
        {
            break;
        }
    }
}

// 向下调整：在自己和两个孩子里找最差的，如果最差的是孩子就交换并继续往下
void MinHeap::siftDown(int i)
{
    int n=(int)heap.size();
    while(true)
    {
        int l=2*i+1;
        int r=2*i+2;
        int smallest=i;
        if(l<n&&worse(heap[l],heap[smallest]))
        {
            smallest=l;
        }
        if(r<n&&worse(heap[r],heap[smallest]))
        {
            smallest=r;
        }
        if(smallest==i)
        {
            break;
        }
        swap(heap[i],heap[smallest]);
        i=smallest;
    }
}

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
//  集成测试：逐项检查，打印 PASS/FAIL，最后汇总（运行：analyzer.exe test）
// ===================================================================
int passCnt=0,failCnt=0;
void check(bool ok,const string& name)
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

bool approxEq(double a,double b)
{
    return fabs(a-b)<1e-4;
}

// 用字符串直接构造单词表，方便写小测试（分词规则同 readWords）
vector<string> splitWords(const string& text)
{
    vector<string> out;
    string w;
    for(size_t i=0;i<=text.size();i++)
    {
        char c=(i<text.size())?text[i]:' ';
        if(isalpha((unsigned char)c))
        {
            w+=(char)tolower((unsigned char)c);
        }
        else if(!w.empty())
        {
            out.push_back(w);
            w.clear();
        }
    }
    return out;
}

double rawCos(const string& a,const string& b)
{
    vector<StringCount> A,B;
    countWords(splitWords(a),A);
    countWords(splitWords(b),B);
    return cosineWeight(countsToWeights(A),countsToWeights(B));
}

Document makeDoc(const string& name,const string& text)
{
    Document d;
    d.name=name;
    vector<string> w=splitWords(text);
    countWords(w,d.counts);
    d.total=(int)w.size();
    return d;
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

    cout<<endl<<"通过 "<<passCnt<<" 项，失败 "<<failCnt<<" 项"<<endl;
    return failCnt==0?0:1;
}



int main(int argc,char* argv[])
{
    SetConsoleOutputCP(CP_UTF8); //防止中文输出乱码
    // 运行模式：analyzer.exe        正常运行（原有功能 + 三个拓展模块演示）
    //           analyzer.exe bench  只跑性能实验
    //           analyzer.exe test   只跑集成测试
    if(argc>1&&string(argv[1])=="bench")
    {
        runBenchmark();
        return 0;
    }
    if(argc>1&&string(argv[1])=="test")
    {
        return runTests();
    }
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
