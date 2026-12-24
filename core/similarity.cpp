#include "similarity.h"
#include <iostream>
#include <iomanip>
#include <cmath>

// 双指针余弦：单词相同就累加乘积，不同就让字母序小的那边前进
// 空向量返回 0，避免除以 0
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
    for(i=0;i<A.size();i++)       // 模长要算全部单词，不只是公共单词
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

double cosineMerge(const vector<StringCount>& A,const vector<StringCount>& B)
{
    if(A.size()==0||B.size()==0)
    {
        return 0;
    }
    return cosineWeight(countsToWeights(A),countsToWeights(B));
}


// DF：每个单词出现在几篇文档里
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

// IDF = ln((N+1)/(DF+1)) + 1
// 分母 +1 防止除以 0，末尾 +1 让常见词权重不为 0
double idf(int N,int dfValue)
{
    return log((N+1.0)/(dfValue+1.0))+1.0;
}

// TF = 次数 / 总词数，权重 = TF × IDF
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

// 只用 TF，对照实验用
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

// 两种相似度的对照表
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
            continue;
        }
        double raw=cosineWeight(countsToWeights(docs[a].counts),countsToWeights(docs[b].counts));
        double ti=cosineWeight(toTfIdf(docs[a],df,N),toTfIdf(docs[b],df,N));
        cout<<left<<setw(28)<<pairs[k][0]+" - "+pairs[k][1]<<right<<setw(10)<<raw<<setw(10)<<ti<<"  "<<pairs[k][2]<<endl;
    }
}
