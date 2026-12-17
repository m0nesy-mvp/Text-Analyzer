#include "similarity.h"
#include <iostream>
#include <iomanip>
#include <cmath>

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

// TF 向量：只用 TF = 次数/总词数，不乘 IDF。
// 余弦相似度对整体缩放不敏感，所以它和"原始词频余弦"结果相同；单独写出来是为了让 IDF 消融实验的两组只差"乘不乘 IDF"这一处。
vector<WordWeight> toTf(const Document& doc)
{
    vector<WordWeight> w(doc.counts.size());
    for(size_t i=0;i<doc.counts.size();i++)
    {
        w[i].str=doc.counts[i].str;
        w[i].weight=(double)doc.counts[i].num/doc.total;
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
