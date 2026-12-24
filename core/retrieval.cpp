#include "retrieval.h"
#include "avl.h"
#include "bst.h"
#include "hash_table.h"
#include <iostream>
#include <fstream>
#include <filesystem>

// 用 AVL 统计，中序收集得到字母序词频表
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

// 同一个文件的路径可能有多种写法，所以比较文件本身，不比较路径
// 文件不存在时只能比较路径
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

// 三种结构各统计一遍，检查结果是否完全一致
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
