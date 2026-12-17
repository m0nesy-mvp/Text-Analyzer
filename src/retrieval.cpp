#include "retrieval.h"
#include "avl.h"
#include <iostream>
#include <fstream>
#include <filesystem>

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

Document makeDoc(const string& name,const string& text)
{
    Document d;
    d.name=name;
    vector<string> w=splitWords(text);
    countWords(w,d.counts);
    d.total=(int)w.size();
    return d;
}
